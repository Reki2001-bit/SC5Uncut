// Mark & Execute for lights, as in the E3 2009 prototype. The game still asks about lights, but answers "cannot be marked".
// Addresses are for the Steam version. If the code there looks different, nothing is hooked.
#include <mmsystem.h>
static const u32 MARKS_VT = 0x010A9A9C, MARK_KIND = 0x0077473F, MARK_KIND_END = 0x007747E9;
static const u32 LIGHT_VTS[] = {0x00F7F004 /* GI_LightFixture_Standard */, 0x00F7E944 /* EGameplayObjectLight */};
static volatile u32 g_marks = 0;                      // the game's mark manager, as seen when it asks about a target
static bool isLight(u32 o) { u32 v = rd32(o); return v == LIGHT_VTS[0] || v == LIGHT_VTS[1]; }

// The game asks this which kind of mark a target is: 0 = guard, 1 = trap, 2 = other things, 7 = cannot be marked. Lights that still work become 1.
typedef int (__attribute__((thiscall)) *Kind_t)(void *, u32);
static Kind_t oKind;
static int __attribute__((thiscall)) hkKind(void *marks, u32 o) {
    g_marks = (u32)(uintptr_t)marks;
    int kind = oKind(marks, o);
    if (cfg.markLights && kind >= 7 && o && isLight(o) && rd8(o + 0x45) == 4) {
        u32 broken = rd32(rd32(o) + 0x2D0);           // the game's own question, as in this function
        if (broken >= 0x401000 && broken < 0xF29000 && !((int (__attribute__((thiscall)) *)(u32))(uintptr_t)broken)(o)) kind = 1;
    }
    return kind;
}
static int hookLights() {
    if (!calls(0x0077484E, MARK_KIND) || !calls(0x007772DC, MARK_KIND) || !same(MARK_KIND, "\x53\x55\x56\x8B\x74\x24\x10\x66\xF7\x46\x68\x00\x40\x57\x6A\x07", 16) || !same(MARK_KIND_END - 3, "\xC2\x04\x00", 3)) return 0;
    MH_STATUS st = MH_Initialize(); if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) return -1;
    void *f = (void *)(uintptr_t)MARK_KIND;
    if (MH_CreateHook(f, (void *)hkKind, (void **)&oKind) != MH_OK || MH_EnableHook(f) != MH_OK) { MH_RemoveHook(f); return -1; }
    return 1;
}

// What Sam can do in each situation comes from actionscheme.ini. Its entries for shooting marked lights are commented out there, those for traps
// are not, and they are the same otherwise. So every trap entry gets a twin for lights, added with the game's own function. The file is not touched.
// Entry, 0x2C bytes: state +0, StateCommand +8 (names), action +0xC, target type +0x10. Lists are {entries, count, room, allocator}.
static const u32 SCHEME_VTS[] = {0x010AB9F4 /* SPNormalAction */, 0x010AB8C4 /* SPHumanShieldAction */, 0x010AB36C /* SPCrouchAction */, 0x010AB6FC /* SPGeoNavAction */, 0x010ABCEC /* SPStopOnGap */};
static const u32 ADD_ENTRY = 0x0077D123, SORT_ENTRIES = 0x0077D149, ENTRY = 0x2C;
static const u32 LOADED = 0x28, BY_ACTION = 0x58, ACTIONS = 0x41;      // the loaded list, and one list per action made from it
static u32 g_lightName = 0, g_trapName = 0; static volatile u32 g_schemes[64]; static volatile bool g_schemesNew = false;
extern "C" { void *oSortEntries; }
extern "C" void __cdecl sawScheme(u32 o) {            // the game is about to sort this object's entries; look at it on the next frame
    int free = -1;
    for (int i = 0; i < 64; i++) { if (g_schemes[i] == o) { free = i; break; } if (!g_schemes[i] && free < 0) free = i; }
    if (free >= 0) { g_schemes[free] = o; g_schemesNew = true; }
}
extern "C" void hkSortEntries();
__asm__(".globl _hkSortEntries\n_hkSortEntries:\n pushal\n pushfl\n cld\n pushl %ecx\n call _sawScheme\n addl $4, %esp\n popfl\n popal\n jmp *_oSortEntries\n");
static bool isScheme(u32 o) { u32 v = rd32(o); for (u32 vt : SCHEME_VTS) if (v == vt) return true; return false; }
static int addLightEntries(u32 list) {
    int added = 0, count = (int)rd32(list + 4); u32 at = rd32(list);
    if (count <= 0 || count > 1000 || !at || !readable(at, count * ENTRY)) return 0;
    std::vector<std::string> fresh;
    for (int i = 0; i < count; i++) {
        u32 e = at + i * ENTRY; if (rd32(e + 8) != g_trapName || rd8(e + 0x10) != 5) continue;
        bool have = false;
        for (int k = 0; k < count && !have; k++) { u32 x = at + k * ENTRY; have = rd32(x + 8) == g_lightName && rd32(x) == rd32(e) && rd32(x + 4) == rd32(e + 4) && rd8(x + 0xC) == rd8(e + 0xC); }
        if (have) continue;
        std::string twin((const char *)(uintptr_t)e, ENTRY); memcpy(&twin[8], &g_lightName, 4); twin[0x10] = 4; fresh.push_back(twin);
    }
    for (std::string &twin : fresh) { ((void (__attribute__((thiscall)) *)(u32, const void *))(uintptr_t)ADD_ENTRY)(list, twin.data()); added++; }
    return added;
}
static void lightEntries() {                          // on the game's own thread
    if (!g_schemesNew || !g_lightName || !g_trapName || !cfg.markLights) return;
    g_schemesNew = false; int active = 0;
    for (int i = 0; i < 64; i++) {
        u32 o = g_schemes[i]; if (!o) continue;
        if (!isScheme(o)) { g_schemes[i] = 0; continue; }
        addLightEntries(o + LOADED);                  // empty in the running game so far, but a new sort would start from it
        for (u32 a = 0; a < ACTIONS; a++) active += addLightEntries(o + BY_ACTION + a * 0x20);
    }
    if (active) { char s[80]; snprintf(s, sizeof s, "marking lights: %d actions added", active); logLine(s); }
}
static int hookEntries() {
    if (!same(ADD_ENTRY, "\x56\x57\x6A\x2C\x6A\x01\x8B\xF1\xE8", 9) || !same(ADD_ENTRY + 13, "\xFF\x74\x24\x0C\x8B\xF8\x8B\xCF\x6B\xC9\x2C\x03\x0E\xE8", 14) || !same(ADD_ENTRY + 31, "\x8B\xC7\x5F\x5E\xC2\x04\x00", 7)
        || !same(SORT_ENTRIES, "\x55\x8B\xEC\x51\x51\x53\x56\x57\x8B\xF1\xE8", 11)) return 0;
    void *f = (void *)(uintptr_t)SORT_ENTRIES;
    if (MH_CreateHook(f, (void *)hkSortEntries, &oSortEntries) != MH_OK || MH_EnableHook(f) != MH_OK) { MH_RemoveHook(f); return -1; }
    return 1;
}
static bool findEntryNames() {
    if (!nameBase) return false;
    u32 light = 0, trap = 0;
    for (u32 i = 1; i < 0x40000 && !(light && trap); i++) if (u32 e = rd32(nameBase + i * 4)) { std::string n = rdstr(e + 8); if (n == "Light") light = i; else if (n == "Trap") trap = i; }
    if (!light || !trap) return false;
    g_trapName = trap; g_lightName = light; return true;
}

// The guard sound, the way the game does it when a guard is marked (0x0077757F): Sam plays Sound[count] on slot 7. Restores the stack itself.
extern "C" void samPlays(u32 func, u32 sam, u32 sound);
__asm__(".globl _samPlays\n_samPlays:\n pushl %ebp\n movl %esp, %ebp\n pushl $-1\n pushl $0\n pushl $0\n pushl $0\n pushl $7\n pushl 16(%ebp)\n movl 12(%ebp), %ecx\n call *8(%ebp)\n movl %ebp, %esp\n popl %ebp\n ret\n");
static volatile LONG g_guardSound = 0;                // marks placed + 1 when one should play
static void lightFrame() {                            // on the game's own thread
    lightEntries();
    LONG want = InterlockedExchange(&g_guardSound, 0); if (!want) return;
    u32 m = g_marks; if (!m || rd32(m) != MARKS_VT) return;
    int n = want - 1 > 5 ? 5 : want - 1;
    u32 who = rd32(m + 0xB8), sound = rd32(m + 0x88 + n * 4), func = rd32(rd32(who) + 0x320), vt = rd32(sound);
    if (!who || !sound || func < 0x401000 || func >= 0xF29000 || vt < 0xF2A000 || vt >= 0x1400000 || (rd32(who + 0x64) >> 28 & 1)) return;
    samPlays(func, who, sound);
}

// The E3 sound: uncut_sounds\mark_light1.wav to mark_light6.wav next to the exe, one per mark already placed.
// The files are the player's own (tools/extract_e3_sounds.py), they never come with the mod.
struct Clip { WAVEFORMATEX f; std::string pcm; bool ok; };
static Clip g_clip[6]; static volatile LONG g_played = 0;
static bool loadClip(const std::string &path, Clip &c) {
    std::string t; c.ok = false; FILE *f = fopen(path.c_str(), "rb"); if (!f) return false;
    char b[4096]; size_t got; while ((got = fread(b, 1, sizeof b, f)) > 0 && t.size() < 20000000) t.append(b, got); fclose(f);
    if (t.size() < 44 || t.compare(0, 4, "RIFF") || t.compare(8, 4, "WAVE")) return false;
    bool fmt = false; memset(&c.f, 0, sizeof c.f);
    for (size_t at = 12; at + 8 <= t.size();) {
        u32 n; memcpy(&n, &t[at + 4], 4); size_t left = t.size() - at - 8; if (n > left) n = (u32)left;
        if (!t.compare(at, 4, "fmt ") && n >= 16) { memcpy(&c.f, &t[at + 8], 16); fmt = true; }
        if (!t.compare(at, 4, "data")) c.pcm = t.substr(at + 8, n);
        at += 8 + (size_t)n + (n & 1);
    }
    c.ok = fmt && c.f.wFormatTag == 1 && c.f.wBitsPerSample == 16 && c.f.nChannels >= 1 && c.f.nChannels <= 2 && c.pcm.size() >= 4;
    return c.ok;
}
static DWORD WINAPI playThread(LPVOID which) {
    Clip &c = g_clip[(int)(INT_PTR)which]; HMODULE m = LoadLibraryA("winmm.dll"); if (!m) return 0;
    auto open = (decltype(&waveOutOpen))(void *)GetProcAddress(m, "waveOutOpen"); auto prep = (decltype(&waveOutPrepareHeader))(void *)GetProcAddress(m, "waveOutPrepareHeader");
    auto write = (decltype(&waveOutWrite))(void *)GetProcAddress(m, "waveOutWrite"); auto undo = (decltype(&waveOutUnprepareHeader))(void *)GetProcAddress(m, "waveOutUnprepareHeader");
    auto reset = (decltype(&waveOutReset))(void *)GetProcAddress(m, "waveOutReset"); auto close = (decltype(&waveOutClose))(void *)GetProcAddress(m, "waveOutClose");
    if (!open || !prep || !write || !undo || !reset || !close) return 0;
    int volume = cfg.lightVolume;
    std::string pcm = c.pcm; pcm.resize(pcm.size() & ~(size_t)3); short *p = (short *)&pcm[0];
    for (size_t i = 0; i < pcm.size() / 2; i++) p[i] = (short)(p[i] * volume / 100);
    HWAVEOUT h; MMRESULT r = open(&h, WAVE_MAPPER, &c.f, 0, 0, CALLBACK_NULL); if (r) { logLine("light sound: could not open the sound device"); return 0; }
    WAVEHDR d = {}; d.lpData = &pcm[0]; d.dwBufferLength = (DWORD)pcm.size();
    if (!prep(h, &d, sizeof d)) {
        if (!write(h, &d, sizeof d)) { InterlockedIncrement(&g_played); for (int i = 0; i < 1000 && !(d.dwFlags & WHDR_DONE); i++) Sleep(10); }
        reset(h); undo(h, &d, sizeof d);
    }
    close(h); return 0;
}
static DWORD WINAPI lightThread(LPVOID) {
    while (!g_drawing) Sleep(200);
    int r = 0; for (int i = 0; i < 60 && !(r = hookLights()); i++) Sleep(1000);
    if (r <= 0) { logLine(r ? "marking lights: hooking failed" : "marking lights: different game code, off"); return 0; }
    int have = 0; for (int i = 0; i < 6; i++) { char n[60]; snprintf(n, sizeof n, "uncut_sounds\\mark_light%d.wav", i + 1); have += loadClip(g_dir + n, g_clip[i]); }
    logLine(have == 6 ? "marking lights ready, E3 sounds found" : have ? "marking lights ready, some E3 sounds are missing or not usable" : "marking lights ready, no E3 sounds, using the guard sound");
    g_eachFrame = lightFrame;
    int entries = hookEntries(); if (entries <= 0) logLine("marking lights: the action list looks different, lights can be marked but not shot");
    std::vector<u32> before; u32 of = 0, tried = 0;
    for (;; Sleep(10)) {
        if (entries > 0 && !g_lightName && ticks() - tried > 3000) {
            tried = ticks();
            if (findEntryNames()) for (u32 vt : SCHEME_VTS) for (u32 o : objects(vt)) if (!className(o).empty()) sawScheme(o);   // those made before the hook
        }
        u32 m = g_marks; if (!m || rd32(m) != MARKS_VT) { before.clear(); of = 0; continue; }
        u32 list = rd32(m + 0x2C); int count = (int)rd32(m + 0x30); if (count < 0 || count > 32) continue;
        std::vector<u32> now; for (int i = 0; i < count; i++) if (u32 t = rd32(list + i * 0x18)) now.push_back(t);
        if (m == of) for (u32 t : now) if (std::find(before.begin(), before.end(), t) == before.end() && isLight(t)) {
            int k = count > 6 ? 5 : count - 1;
            if (cfg.lightSound == 2 || (cfg.lightSound == 1 && !g_clip[k].ok)) InterlockedExchange(&g_guardSound, count + 1);
            else if (cfg.lightSound == 1) if (HANDLE h = CreateThread(NULL, 0, playThread, (LPVOID)(INT_PTR)k, 0, NULL)) CloseHandle(h);
        }
        before = now; of = m;
    }
}
