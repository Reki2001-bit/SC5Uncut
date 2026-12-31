// Splinter Cell: Conviction mods, single player. Changes memory only.
#include <windows.h>
#include <d3d9.h>
#include <algorithm>
#include "MinHook.h"
#include "raster.h"
#include "core.h"

static HMODULE g_self;
static std::string g_dir;                       // folder of conviction_game.exe

// The log is off for players. To get conviction_uncut.log back, take the two slashes off the next line (or build with -DWRITE_LOG, as the tests do).
//#define WRITE_LOG 1
void logLine(const char *s) {
#ifdef WRITE_LOG
    FILE *f = fopen((g_dir + "conviction_uncut.log").c_str(), "a");
    if (f) { fprintf(f, "%s\n", s); fclose(f); }
#endif
}
#include "shadows.h"
#include "draw.h"

// ------------------------------------------------------------------ memory
// Touching the guard page at the end of another thread's stack ends the game (Wine), so ask about a page before looking at it.
// The answer is kept for a moment, asking every time would be slow.
static bool pageOk(u32 a) {
    struct Known { u32 page, at; bool ok; };
    static __thread Known known[64];
    u32 page = a >> 12, now = GetTickCount();
    Known &k = known[page & 63];
    if (k.page != page || now - k.at > 100) {
        MEMORY_BASIC_INFORMATION m;
        k.ok = VirtualQuery((void *)(uintptr_t)a, &m, sizeof m) == sizeof m && m.State == MEM_COMMIT && !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS));
        k.page = page; k.at = now;
    }
    return k.ok;
}
static bool readable(u32 a, u32 n) { return a >= 0x10000 && pageOk(a) && pageOk(a + n - 1) && !IsBadReadPtr((const void *)(uintptr_t)a, n); }
u32 rd32(u32 a) { u32 v = 0; if (readable(a, 4)) memcpy(&v, (void *)(uintptr_t)a, 4); return v; }
int rd16(u32 a) { short v = 0; if (readable(a, 2)) memcpy(&v, (void *)(uintptr_t)a, 2); return v; }
int rd8(u32 a) { return readable(a, 1) ? *(volatile unsigned char *)(uintptr_t)a : -1; }
bool wr32(u32 a, u32 v) {
    if (a < 0x10000 || !pageOk(a) || !pageOk(a + 3) || IsBadWritePtr((void *)(uintptr_t)a, 4)) return false;
    memcpy((void *)(uintptr_t)a, &v, 4);
    return true;
}
bool wr8(u32 a, int v) {
    if (a < 0x10000 || !pageOk(a) || IsBadWritePtr((void *)(uintptr_t)a, 1)) return false;
    *(volatile unsigned char *)(uintptr_t)a = (unsigned char)v;
    return true;
}
bool patch8(u32 a, int v) {
    DWORD old;
    void *p = (void *)(uintptr_t)a;
    if (!VirtualProtect(p, 1, PAGE_EXECUTE_READWRITE, &old)) return false;
    *(volatile unsigned char *)p = (unsigned char)v;
    VirtualProtect(p, 1, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 1);
    return true;
}
static CRITICAL_SECTION g_scanLock;                // one memory search at a time, they share a buffer
static void pump();                                // keeps keys and text alive while the mod's main thread searches
struct ScanLock { ScanLock() { while (!TryEnterCriticalSection(&g_scanLock)) { pump(); Sleep(2); } } ~ScanLock() { LeaveCriticalSection(&g_scanLock); } };
std::vector<u32> scanMem(const void *bytes, size_t n, bool writableOnly, u32 align) {
    ScanLock hold;
    const size_t CHUNK = 0x40000;
    static unsigned char *buf = (unsigned char *)VirtualAlloc(NULL, CHUNK, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    std::vector<u32> out;
    if (!buf || !n) return out;
    unsigned char pat[64];
    memcpy(pat, bytes, n);
    int here;                                   // to skip our own stack
    MEMORY_BASIC_INFORMATION stack;
    VirtualQuery(&here, &stack, sizeof stack);
    MEMORY_BASIC_INFORMATION m;
    void *stackOf = NULL;                       // other threads' stacks have a guard page below them: nothing of the game's in there
    for (uintptr_t a = 0x10000; VirtualQuery((void *)a, &m, sizeof m) == sizeof m; ) {
        uintptr_t start = (uintptr_t)m.BaseAddress, end = start + m.RegionSize;
        if (end <= a) break;
        a = end;
        if (m.State == MEM_COMMIT && (m.Protect & PAGE_GUARD)) stackOf = m.AllocationBase;
        if (stackOf && m.AllocationBase == stackOf) continue;
        DWORD p = m.Protect & 0xFF;
        bool rw = p == PAGE_READWRITE || p == PAGE_WRITECOPY;
        bool rd = rw || p == PAGE_READONLY || p == PAGE_EXECUTE_READ || p == PAGE_EXECUTE_READWRITE;
        if (m.State != MEM_COMMIT || (m.Protect & (PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE)) || !(writableOnly ? rw : rd)) continue;
        if (m.AllocationBase == (void *)g_self || m.AllocationBase == stack.AllocationBase || start == (uintptr_t)buf) continue;
        for (uintptr_t at = start; at < end; ) {
            pump();
            size_t len = end - at < CHUNK ? end - at : CHUNK;
            SIZE_T got = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), (void *)at, buf, len, &got) || got < n) break;
            for (size_t i = (align - at % align) % align; i + n <= got; i += align)
                if (buf[i] == pat[0] && !memcmp(buf + i, pat, n)) out.push_back((u32)(at + i));
            if (at + len >= end) break;
            at += len - (n - 1);                // overlap so nothing is missed
        }
    }
    return out;
}
void callThis(u32 func, u32 obj) {
    typedef void (__attribute__((thiscall)) *Fn)(void *);
    ((Fn)(uintptr_t)func)((void *)(uintptr_t)obj);
}
u32 ticks() { return GetTickCount(); }

void sendKey(int vk, bool down) {
    INPUT in = {};
    if (vk == VK_XBUTTON1 || vk == VK_XBUTTON2) {
        in.type = INPUT_MOUSE;
        in.mi.dwFlags = down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP;
        in.mi.mouseData = vk == VK_XBUTTON1 ? XBUTTON1 : XBUTTON2;
    } else {
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = (WORD)vk;
        in.ki.wScan = (WORD)MapVirtualKeyA(vk, 0);   // the game reads scan codes
        in.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    }
    SendInput(1, &in, sizeof in);
}

static bool readFile(const std::string &path, std::string &text) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    char b[512]; size_t got;
    while ((got = fread(b, 1, sizeof b, f)) > 0) text.append(b, got);
    fclose(f);
    return true;
}
std::string readIniText() {
    std::string path = g_dir + "conviction_uncut.ini", text;
    bool found = readFile(path, text), missing = false;
    if (!found && readFile(g_dir + "conviction_mods.ini", text)) logLine("settings taken over from conviction_mods.ini");
    std::string old;
    if (readFile(g_dir + "conviction_shadows.ini", old)) text = withShadowIni(text, old);
    std::string full = completeIni(text, missing);
    if (found && !missing && !oldLayout(text)) return text;
    if (found && text.find("[Experimental]") == std::string::npos) if (FILE *o = fopen((g_dir + "conviction_uncut_old.ini").c_str(), "wb")) { fwrite(text.data(), 1, text.size(), o); fclose(o); logLine("settings: new names, the old file is kept as conviction_uncut_old.ini"); }
    FILE *f = fopen(path.c_str(), "wb");          // new file, or one from an older version
    if (f) { fputs(full.c_str(), f); fclose(f); }
    return full;
}

void saveSetting(const char *name, const std::string &value) {
    std::string path = g_dir + "conviction_uncut.ini", text;
    if (!readFile(path, text)) return;
    text = withSetting(text, name, value);
    if (FILE *f = fopen(path.c_str(), "wb")) { fwrite(text.data(), 1, text.size(), f); fclose(f); }
}

// ------------------------------------------------------------------ input
struct PadState { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
typedef DWORD (WINAPI *XGetState_t)(DWORD, PadState *);
static XGetState_t xget = NULL;

static unsigned padBits(const PadState &s) { return s.buttons | (s.lt > 60 ? 0x10000 : 0) | (s.rt > 60 ? 0x20000 : 0); }      // the triggers as two more buttons
static int g_otherPad = -1;                        // player 2's controller in split screen, 0 to 3
static void readInput(Input &in) {
    memset(&in, 0, sizeof in);
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    in.foreground = pid == GetCurrentProcessId();
    for (int k = 1; k < 256; k++) in.key[k] = (GetAsyncKeyState(k) & 0x8000) != 0;
    static std::string fix; static const bool known = [] { for (const char *e : {"cfg", "ini"}) for (const char *d : {"scripts\\", "", "plugins\\"}) if (readFile(g_dir + d + "SplinterCellConviction.FusionFix." + e, fix)) { logLine((std::string("FusionFix settings: .") + e).c_str()); return true; } return false; }(); (void)known;
    static const int splitPad = firstPad(fix), otherPad = secondPad(fix);
    g_otherPad = otherPad; PadState s; int pad = g_split ? splitPad : 0; in.noPad = pad < 0;       // in split screen FusionFix decides whose controller is whose
    if (pad >= 0 && xget && xget(pad, &s) == 0) { in.buttons = padBits(s); in.lx = s.lx; in.ly = s.ly; in.rx = s.rx; in.ry = s.ry; in.lt = s.lt; in.rt = s.rt; }
    if (g_split && otherPad >= 0 && otherPad != pad && xget && xget(otherPad, &s) == 0) { in.buttons2 = padBits(s); in.lx2 = s.lx; in.ly2 = s.ly; }
}

// ------------------------------------------------------------------ body dragging
// The game's own ragdoll switch: 3 = loose, 2 = driven by the animation. STEP runs on the game's thread many times a second.
static const u32 SET_MODE = 0x0084D9FD, STEP = 0x00824480;
typedef void (__attribute__((thiscall)) *SetMode_t)(void *, int);
typedef int (__attribute__((thiscall)) *Step_t)(void *);
static SetMode_t oSetMode; static Step_t oStep;
struct Order { u32 guard, rag; int mode, physics; };
static Order g_orders[8]; static volatile LONG g_orderPut = 0, g_orderDone = 0;
static volatile bool g_switchReady = false;
bool ragdollReady() { return g_switchReady; }
static void __attribute__((thiscall)) hkSetMode(void *rag, int mode) {
    int m = mode & 255;
    bool one = heldRag && (u32)(uintptr_t)rag == heldRag && m != 3, two = heldRag2 && (u32)(uintptr_t)rag == heldRag2 && m != 3;
    if (one) { refusedMode = m; InterlockedIncrement(&refused); }
    if (two) { refusedMode2 = m; InterlockedIncrement(&refused2); }
    if (one || two) return;
    oSetMode(rag, mode);
}
static int __attribute__((thiscall)) hkStep(void *self) {
    int r = oStep(self);
    while (g_orderDone != g_orderPut) {
        Order o = g_orders[g_orderDone & 7];
        if (o.rag && rd32(o.guard) == GUARD_VT && rd32(o.guard + G_RAGDOLL) == o.rag) {
            oSetMode((void *)(uintptr_t)o.rag, o.mode);
            wr8(o.guard + G_PHYSICS, o.physics);
        }
        InterlockedIncrement(&g_orderDone);
    }
    return r;
}
void setRagdoll(u32 guard, int mode, int physics) {
    if (!g_switchReady || g_orderPut - g_orderDone >= 8) return;
    g_orders[g_orderPut & 7] = {guard, rd32(guard + G_RAGDOLL), mode, physics};
    MemoryBarrier();
    InterlockedIncrement(&g_orderPut);
}
static void hookSwitch() {
    static const unsigned char mode[] = {0x8A,0x44,0x24,0x04,0x56,0x8B,0xF1,0x38,0x46,0x2C}, stepCode[] = {0x55,0x8B,0xEC,0x51,0x51,0x53,0x56,0x57,0x68,0x38,0xB1,0x42,0x01,0x8B,0xF1};
    bool same = true;
    for (size_t i = 0; i < sizeof mode; i++) same = same && rd8(SET_MODE + i) == mode[i];
    for (size_t i = 0; i < sizeof stepCode; i++) same = same && rd8(STEP + i) == stepCode[i];
    if (!same) { logLine("ragdoll switch not found (another game version?), only dead bodies can be dragged"); return; }
    MH_STATUS st = MH_Initialize();
    if ((st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED)
        || MH_CreateHook((void *)(uintptr_t)SET_MODE, (void *)hkSetMode, (void **)&oSetMode) != MH_OK
        || MH_CreateHook((void *)(uintptr_t)STEP, (void *)hkStep, (void **)&oStep) != MH_OK
        || MH_EnableHook((void *)(uintptr_t)SET_MODE) != MH_OK || MH_EnableHook((void *)(uintptr_t)STEP) != MH_OK) {
        logLine("could not hook the ragdoll switch, only dead bodies can be dragged"); return;
    }
    g_switchReady = true;
    logLine("body dragging ready");
}
static CRITICAL_SECTION g_bodyLock;
static u32 g_bodySam = 0; static std::vector<u32> g_bodyGuards;   // under g_bodyLock
static bool isSam(u32 o) { u32 m = o && rd32(o) == SAM_VT ? rd32(o + 0x728) : 0; return m > 0x1000000 && rd32(m + 0x40) == o; }

// Searching memory takes a moment, and bodies fall asleep meanwhile, so it has a thread of its own.
static DWORD WINAPI bodySearch(LPVOID) {
    u32 last = 0; bool hooked = false;
    for (;; Sleep(500)) {
        EnterCriticalSection(&g_bodyLock); u32 me = g_bodySam; LeaveCriticalSection(&g_bodyLock);
        bool here = isSam(me); if (u32 f = g_firstSam) if (here && f != me && !dragging && isSam(f)) here = false;      // that was player 2
        if (!here || !last || ticks() - last > 15000) {
            if (!here) {
                me = 0;
                if (isSam(g_firstSam)) me = g_firstSam; else for (u32 o : objects(SAM_VT)) if (isSam(o)) { me = o; break; }
                if (!me) { Sleep(2000); continue; }
            }
            std::vector<u32> list = objects(GUARD_VT);
            EnterCriticalSection(&g_bodyLock); g_bodySam = me; g_bodyGuards.swap(list); LeaveCriticalSection(&g_bodyLock);
            last = ticks();
        }
        if (!hooked) { hooked = true; hookSwitch(); }
    }
}
static DWORD WINAPI bodyRun(LPVOID) {
    long seen = dragPresses, seen2 = dragPresses2;
    for (;; Sleep(4)) {
        EnterCriticalSection(&g_bodyLock); u32 me = g_bodySam; std::vector<u32> all = g_bodyGuards; LeaveCriticalSection(&g_bodyLock);
        bool pressed = dragPresses != seen; seen = dragPresses;
        if (!isSam(me)) { forgetBodies(); letGo2("no player 1 (loading?)"); continue; }
        bodyStep(me, all, pressed);
        u32 two = g_split ? g_secondSam : 0; bool pressed2 = dragPresses2 != seen2; seen2 = dragPresses2;
        if (two && two != me && isSam(two)) bodyStep2(two, pressed2); else letGo2("no player 2");
    }
}

static DWORD g_mainThread = 0;
static void tellSecond(const std::string &text);        // tips.h
static void publish(const std::string &text) {
    EnterCriticalSection(&g_lock);
    snprintf(g_hud.text, sizeof g_hud.text, "%s", text.c_str());
    snprintf(g_hud.note, sizeof g_hud.note, "%s", noticeText().c_str());
    g_hud.mono = cfg.monoButtons;
    LeaveCriticalSection(&g_lock); tellSecond(secondText());
}
static void pump() {
    static DWORD last = 0;
    if (GetCurrentThreadId() != g_mainThread || GetTickCount() - last < 10) return;
    last = GetTickCount();
    Input in;
    readInput(in);
    in.drawing = g_drawing;
    publish(quick(in));
}

#include "tips.h"
#include "lights.h"
#include "carry.h"
#include "inter.h"
#include "pads.h"
#include "split.h"
#include "freecam.h"
#include "sides.h"

__attribute__((used)) static const char STARTED[] = "--- conviction_uncut v1.9.0 started ---";      // stays in the file without the log too, tools/lib.sh reads the version from it
static DWORD WINAPI run(LPVOID) {
    g_mainThread = GetCurrentThreadId();
    logLine(STARTED); camKeys = freeCam; camHelp = fcHelp; camFind = fcReady; sideKeys = swKeys; sideFrame = swBlocks;
    loadConfig(readIniText());
    CreateThread(NULL, 0, carryThread, NULL, 0, NULL);         // waits for the game's first picture by itself
    installHooks();                             // first: the shadow map is made early
    for (const char *dll : {"xinput1_3.dll", "xinput9_1_0.dll", "xinput1_4.dll"}) {
        HMODULE x = LoadLibraryA(dll);
        if (x && (xget = (XGetState_t)(void *)GetProcAddress(x, "XInputGetState"))) break;
    }
    lastTry = ticks();                          // give the game time to start
    if (cfg.bodyDrag) { CreateThread(NULL, 0, bodySearch, NULL, 0, NULL); CreateThread(NULL, 0, bodyRun, NULL, 0, NULL); }
    CreateThread(NULL, 0, tipThread, NULL, 0, NULL);
    CreateThread(NULL, 0, lightThread, NULL, 0, NULL); CreateThread(NULL, 0, swThread, NULL, 0, NULL);
    CreateThread(NULL, 0, interThread, NULL, 0, NULL); CreateThread(NULL, 0, interThread2, NULL, 0, NULL);
    Input in;
    while (true) {
        readInput(in);
        in.drawing = g_drawing;
        publish(step(in)); splitStep();
        Sleep(10);
    }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        g_self = inst;
        char path[MAX_PATH] = "";
        GetModuleFileNameA(NULL, path, MAX_PATH);
        std::string p = path;
        g_dir = p.substr(0, p.find_last_of("\\/") + 1);
        InitializeCriticalSection(&o_lock); InitializeCriticalSection(&swLock); InitializeCriticalSection(&g_lock); InitializeCriticalSection(&g_scanLock); InitializeCriticalSection(&g_bodyLock); InitializeCriticalSection(&g_shadowLock);
        CreateThread(NULL, 0, run, NULL, 0, NULL);
    }
    return TRUE;
}
