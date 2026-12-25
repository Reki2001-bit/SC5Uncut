// Splinter Cell: Conviction mods, single player. Changes memory only.
#include <windows.h>
#include <d3d9.h>
#include "MinHook.h"
#include "raster.h"
#include "core.h"

static HMODULE g_self;
static std::string g_dir;                       // folder of conviction_game.exe

void logLine(const char *s) {
    FILE *f = fopen((g_dir + "conviction_mods.log").c_str(), "a");
    if (f) { fprintf(f, "%s\n", s); fclose(f); }
}
#include "draw.h"

// ------------------------------------------------------------------ memory
static bool readable(u32 a, u32 n) { return a >= 0x10000 && !IsBadReadPtr((const void *)(uintptr_t)a, n); }
u32 rd32(u32 a) { u32 v = 0; if (readable(a, 4)) memcpy(&v, (void *)(uintptr_t)a, 4); return v; }
int rd16(u32 a) { short v = 0; if (readable(a, 2)) memcpy(&v, (void *)(uintptr_t)a, 2); return v; }
int rd8(u32 a) { return readable(a, 1) ? *(volatile unsigned char *)(uintptr_t)a : -1; }
bool wr32(u32 a, u32 v) {
    if (a < 0x10000 || IsBadWritePtr((void *)(uintptr_t)a, 4)) return false;
    memcpy((void *)(uintptr_t)a, &v, 4);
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
std::vector<u32> scanMem(const void *bytes, size_t n, bool writableOnly, u32 align) {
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
    for (uintptr_t a = 0x10000; VirtualQuery((void *)a, &m, sizeof m) == sizeof m; ) {
        uintptr_t start = (uintptr_t)m.BaseAddress, end = start + m.RegionSize;
        if (end <= a) break;
        a = end;
        DWORD p = m.Protect & 0xFF;
        bool rw = p == PAGE_READWRITE || p == PAGE_WRITECOPY;
        bool rd = rw || p == PAGE_READONLY || p == PAGE_EXECUTE_READ || p == PAGE_EXECUTE_READWRITE;
        if (m.State != MEM_COMMIT || (m.Protect & PAGE_GUARD) || !(writableOnly ? rw : rd)) continue;
        if (m.AllocationBase == (void *)g_self || m.AllocationBase == stack.AllocationBase || start == (uintptr_t)buf) continue;
        for (uintptr_t at = start; at < end; ) {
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

std::string readIniText() {
    std::string path = g_dir + "conviction_mods.ini", text;
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) {
        f = fopen(path.c_str(), "wb");
        if (f) { fputs(DEFAULT_INI, f); fclose(f); }
        return DEFAULT_INI;
    }
    char b[512]; size_t got;
    while ((got = fread(b, 1, sizeof b, f)) > 0) text.append(b, got);
    fclose(f);
    return text;
}

// ------------------------------------------------------------------ input
struct PadState { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
typedef DWORD (WINAPI *XGetState_t)(DWORD, PadState *);
static XGetState_t xget = NULL;

static void readInput(Input &in) {
    memset(&in, 0, sizeof in);
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    in.foreground = pid == GetCurrentProcessId();
    for (int k = 1; k < 256; k++) in.key[k] = (GetAsyncKeyState(k) & 0x8000) != 0;
    PadState s;
    if (xget && xget(0, &s) == 0) { in.buttons = s.buttons; in.lx = s.lx; in.ly = s.ly; in.rx = s.rx; in.ry = s.ry; }
}

static DWORD WINAPI run(LPVOID) {
    logLine("--- conviction_mods started ---");
    for (const char *dll : {"xinput1_3.dll", "xinput9_1_0.dll", "xinput1_4.dll"}) {
        HMODULE x = LoadLibraryA(dll);
        if (x && (xget = (XGetState_t)(void *)GetProcAddress(x, "XInputGetState"))) break;
    }
    loadConfig(readIniText());
    installHooks();
    lastTry = ticks();                          // give the game time to start
    Input in;
    while (true) {
        readInput(in);
        in.drawing = g_drawing;
        std::string text = step(in);
        EnterCriticalSection(&g_lock);
        snprintf(g_hud.text, sizeof g_hud.text, "%s", text.c_str());
        g_hud.x = cfg.across; g_hud.y = cfg.height; g_hud.size = cfg.size; g_hud.mono = cfg.monoButtons;
        LeaveCriticalSection(&g_lock);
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
        InitializeCriticalSection(&g_lock);
        CreateThread(NULL, 0, run, NULL, 0, NULL);
    }
    return TRUE;
}
