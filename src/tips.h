// Shows the mod's prompts in the game's own button tips (bottom left), with the game's font, icons and fades.
// Everything happens inside the game's own update of that panel, on its thread. If the game wants the slot, it gets it.
// Another mod may have hooked the same functions first (FusionFix does, with its split screen on): then ours runs first and passes on to it.
// Addresses are for the Steam version. If the code there looks different in any other way, nothing is hooked and there are no prompts.
static const u32 PANEL_VT = 0x011B4FD4, SET_TIP = 0x00DA302F, SHOW_TIP = 0x00DA31E1, SHOW_END = 0x00DA340A, PANEL_UPDATE = 0x00DA3410;
struct GameText { const wchar_t *text; int length, room; void *allocator; int spare; };
typedef void (__attribute__((thiscall)) *SetTip_t)(void *, int, GameText *, int);
typedef void (__attribute__((thiscall)) *ShowTip_t)(void *, int, int);
static SetTip_t oSetTip; static ShowTip_t oShowTip; extern "C" { void *oPanelUpdate; }
static u32 g_panel = 0; static int g_slot = -1, g_shown = 0;         // g_shown: 0 = nothing of ours, else its place in WORDS
static int g_iconSlot = -1; static bool g_gameOwns = false, g_inside = false; static u32 g_pauseUntil = 0;
static volatile u32 g_tipsAt = 0;                  // last time the game updated its panel

// The icon in front of our words. The game asks ICON for the slot's own button; for our tip we answer with the mod's key.
static const u32 ICON = 0x00DDE6C9, ASSIGN = 0x0040DBB2;
typedef void *(__cdecl *Icon_t)(int, void *);
typedef void (__attribute__((thiscall)) *Assign_t)(void *, const wchar_t *);
static Icon_t oIcon; static wchar_t g_icon[400] = L"";
static void *__cdecl hkIcon(int slot, void *result) {
    void *r = oIcon(slot, result);
    if (g_inside && slot == g_iconSlot) ((Assign_t)(uintptr_t)ASSIGN)(result, g_icon);
    return r;
}
static const std::map<std::string, int> JOY = {{"A",1},{"B",2},{"X",3},{"Y",4},{"LB",5},{"RB",6},{"BACK",7},{"START",8},{"LS",9},{"RS",10},{"RT",11},{"LT",12},{"UP",13},{"RIGHT",14},{"DOWN",15},{"LEFT",16}};
// "[G] DRAG BODY" or "{RB}+{LEFT} DRAG BODY" -> the way the game itself writes keys and buttons
static std::wstring iconFor(const char *t) {
    char color[8]; snprintf(color, sizeof color, "%06X", (unsigned)cfg.keyColor & 0xFFFFFF); std::string out, hold; if (!strncmp(t, "HOLD ", 5)) { hold = "HOLD "; t += 5; }       // a button to hold, not to tap
    while (*t == '[') {                                      // more than one key = pressed one after the other
        const char *e = strchr(t, ']'); if (!e) return L"";
        std::string k(t + 1, e);
        if (k == "MOUSE4" || k == "MOUSE5") out += std::string("<img src='") + (k == "MOUSE4" ? "MOUSE_SIDEBACK" : "MOUSE_SIDEFORWARD") + "' width='36' height='36' vspace='-8'>";
        else out += std::string("<font color='#") + color + "'>[" + (k == "CAPSLOCK" ? "CAPS LOCK" : k) + "]</font>";
        t = e + 1; if (!strncmp(t, " OR [", 5)) { out += " OR "; t += 4; } else if (!strncmp(t, " / HOLD [", 9)) { out += " / HOLD "; t += 8; }
    }
    bool plus = false;
    while (*t == '{') {
        const char *e = strchr(t, '}'); if (!e) break;
        auto it = JOY.find(std::string(t + 1, e)); if (it == JOY.end()) break;
        if (plus) out += "+";
        out += "<img src='IK_JOY" + std::to_string(it->second) + "' width='24' height='24' vspace='-8'>";
        t = e + 1; plus = *t == '+'; if (plus) t++; else if (!strncmp(t, " OR {", 5)) { out += " OR "; t += 4; } else if (!strncmp(t, " / HOLD {", 9)) { out += " / HOLD "; t += 8; }
    }
    if (!out.empty()) out = hold + out;
    return std::wstring(out.begin(), out.end());
}

// Everything we show in the slot. The mod's line is "<keys> <words>", so the words are matched at the end of it.
static const wchar_t *const WORDS[] = {L"", L"DRAG BODY", L"LET GO", L"FORCE THROW", L"RELEASE", L"INTERROGATE", L"CARRY BODY", L"PUT DOWN BODY", L"THROW BODY", L"THROW / FAR THROW", L"THROW", L"HOLD OUT WINDOW", L"DROP", L"HOLD OVER WALL", L"RELEASE / KICK THROUGH DOOR", L"INTERROGATE / SPECIAL MOVE", L"HUMAN SHIELD", L"RELEASE / KICK", L"SWAP SHOULDER"};
static int tipOne(const std::string &l) {
    size_t k = l.compare(0, 5, "HOLD ") ? 0 : 5; if (l.size() <= k || (l[k] != '[' && l[k] != '{')) return 0;
    for (int i = 1; i < (int)(sizeof WORDS / sizeof *WORDS); i++) {
        std::string w = " " + std::string(WORDS[i], WORDS[i] + wcslen(WORDS[i]));
        if (l.size() > w.size() && !l.compare(l.size() - w.size(), w.size(), w)) return i;
    }
    return 0;
}
// one to four lines of keys and words; anything else (the help, messages) is drawn by the mod itself
static int tipFor(const char *text, int line = 0, std::string *own = NULL) {
    std::string l = text; int word = 0, n = 0;
    for (size_t from = 0; from != std::string::npos; n++) {
        size_t cut = l.find('\n', from); std::string one = l.substr(from, cut == std::string::npos ? cut : cut - from); int w = tipOne(one);
        if (!w || n > 3) return 0;
        if (n == line) { word = w; if (own) *own = one; }
        from = cut == std::string::npos ? cut : cut + 1;
    }
    return word;
}

static int slotNamed(u32 panel, const char *want) {
    int n = (int)rd32(panel + 0x10); if (n < 1 || n > 20) return -1;
    for (int i = 0; i < n; i++) {
        std::string s; u32 at = rd32(panel + 0x128 + i * 0x58);
        for (int k = 0; k < 60; k++) { int ch = rd16(at + k * 2); if (ch <= 0 || ch > 126) break; s += (char)ch; }
        if (s == std::string("_root.") + want || rdstr(at) == std::string("_root.") + want) return i;
    }
    return -1;
}
// The second to fourth line have slots of their own (D-pad right, up and down), above the first.
struct Line { const char *name; int slot; bool shown, owns; std::wstring icon, text; };
static Line g_lines[3] = {{"HudDPadRightButton", -1}, {"HudDPadUpButton", -1}, {"HudDPadDownButton", -1}};
static Line g_extra[6] = {{"HudXHoldButton", -1}, {"HudDPadLeftRightButton", -1}, {"HudStartButton", -1}, {"HudSelectButton", -1}, {"HudPressRTHButton", -1}, {"HudPressLTHButton", -1}};      // only for the free camera
static Line g_second[4] = {{"HudDPadLeftButton", -1}, {"HudDPadRightButton", -1}, {"HudDPadUpButton", -1}, {"HudDPadDownButton", -1}}; static u32 g_panel2 = 0; static char g_text2[240] = "";      // player 2 in split screen; the text is under g_lock
static Line *lineAt(void *panel, int slot) { if (!g_inside && g_panel2 && (u32)(uintptr_t)panel == g_panel2 && slot >= 0) for (auto &l : g_second) if (l.slot == slot) return &l; if (!g_inside && (u32)(uintptr_t)panel == g_panel && slot >= 0) { for (auto &l : g_lines) if (l.slot == slot) return &l; for (auto &l : g_extra) if (l.slot == slot) return &l; } return NULL; }
static void __attribute__((thiscall)) hkSetTip(void *panel, int slot, GameText *text, int id) {
    if (!g_inside && (u32)(uintptr_t)panel == g_panel && slot == g_slot) {
        g_gameOwns = true; g_shown = 0;
    }
    if (Line *l = lineAt(panel, slot)) { l->owns = true; l->shown = false; }
    oSetTip(panel, slot, text, id);
}
static void __attribute__((thiscall)) hkShowTip(void *panel, int slot, int state) {
    if (!g_inside && (u32)(uintptr_t)panel == g_panel && slot == g_slot) {
        if (state) { g_gameOwns = true; g_shown = 0; }
        else if (g_shown) return;                    // the game sees nothing of its own there and would hide ours
        else g_gameOwns = false;
    }
    if (Line *l = lineAt(panel, slot)) { if (state) { l->owns = true; l->shown = false; } else if (l->shown) return; else l->owns = false; }
    oShowTip(panel, slot, state);
}
static bool lineFree(u32 panel, Line &l) {                 // false = no such slot, or the game is using it
    if (l.slot < 0) return false; u32 state = rd32(panel + 0xD8 + l.slot * 4);
    if (l.shown && !state) l.shown = false; if (l.owns && !state) l.owns = false;
    return !l.owns && (l.shown || !state);
}
static void putLine(u32 panel, Line &l, int number, bool want, const std::wstring &icon, const std::wstring &text) {      // only for a free one
    if (!want && !l.shown) return; u32 *id = (u32 *)(uintptr_t)(panel + 0x84 + l.slot * 4);
    g_inside = true; g_iconSlot = l.slot;
    if (!want) { oShowTip((void *)(uintptr_t)panel, l.slot, 0); l.shown = false; }
    else if (!l.shown || icon != l.icon || text != l.text) {
        l.icon = icon; l.text = text; wcsncpy(g_icon, icon.c_str(), 399); GameText t = {l.text.c_str(), (int)l.text.size() + 1, (int)l.text.size() + 1, NULL, 0};
        *id = 0; oSetTip((void *)(uintptr_t)panel, l.slot, &t, 0x7100 + number); *id = 0;
        if (!l.shown) oShowTip((void *)(uintptr_t)panel, l.slot, 1); l.shown = true;
    }
    g_inside = false;
}
static void showLine(u32 panel, const char *now, Line &l, int index, int number) {        // index = which line of the text
    if (!lineFree(panel, l)) return;
    std::string own; int word = !rd32(panel + 0x818) ? tipFor(now, index, &own) : 0; putLine(panel, l, number, word != 0, word ? iconFor(own.c_str()) : L"", WORDS[word]);
}
// The free camera's prompts: any number of lines with keys and values anywhere in them. The game stacks every slot that is in use, the highest number on top,
// so the first line goes into the highest slot the game leaves free. "[L] CAMERA POS 3 - [,] LERP DURATION 4 S [.]"
static char g_camText[900] = "";                             // under g_lock
static std::wstring camHtml(const std::string &t) {
    char color[8]; snprintf(color, sizeof color, "%06X", (unsigned)cfg.camColor & 0xFFFFFF); std::string out;
    for (size_t i = 0; i < t.size(); i++) {
        size_t e = t[i] == '[' ? t.find(']', i + 1) : t[i] == '{' ? t.find('}', i + 1) : std::string::npos; if (e == std::string::npos) { out += t[i]; continue; }
        if (t[i] == '[') out += std::string("<font color='#") + color + "'>" + t.substr(i, e + 1 - i) + "</font>";
        else { auto it = JOY.find(t.substr(i + 1, e - i - 1)); if (it != JOY.end()) out += "<img src='IK_JOY" + std::to_string(it->second) + "' width='24' height='24' vspace='-8'>"; }
        i = e;
    }
    return std::wstring(out.begin(), out.end());
}
static bool showCam(u32 panel) {                             // true = the camera's prompts are on
    char now[sizeof g_camText]; EnterCriticalSection(&g_lock); memcpy(now, g_camText, sizeof now); LeaveCriticalSection(&g_lock); if (rd32(panel + 0x818)) now[0] = 0;
    std::vector<Line *> all; for (auto &l : g_extra) all.push_back(&l); if (*now) for (auto &l : g_lines) all.push_back(&l);
    std::sort(all.begin(), all.end(), [](Line *a, Line *b) { return a->slot > b->slot; });
    std::vector<std::string> want; for (char *p = now; *p;) { size_t n = strcspn(p, "\n"); want.push_back(std::string(p, n)); p += n; if (*p) p++; }
    size_t next = 0; static size_t had = 0;
    for (Line *l : all) {
        if (!lineFree(panel, *l)) continue; int number = 0x20 + (int)(l - (l >= g_extra && l < g_extra + 6 ? g_extra : g_lines)); if (next >= want.size()) { putLine(panel, *l, number, false, L"", L""); continue; }
        const std::string &t = want[next++]; size_t cut = t.find(' '); if (t[0] == '[') cut = t.find(']') + 1; if (cut > t.size()) cut = t.size();      // the first key goes where the game puts its icon
        putLine(panel, *l, number, true, camHtml(t.substr(0, cut)), camHtml(cut < t.size() ? t.substr(cut + 1) : " "));
    }
    if (want.size() != had) { had = want.size(); logLine(("camera prompts: " + std::to_string(had) + " lines, " + std::to_string(next) + " shown").c_str()); }
    return *now != 0;
}
static void showLines(u32 panel, const char *now) { if (!showCam(panel)) for (int i = 0; i < 3; i++) showLine(panel, now, g_lines[i], i + 1, i); }
// Split screen: each player has a panel of their own, and both are updated all the time. (Loading a level also brings a new panel, but the old one stops.)
static u32 g_ownTurns = 0, g_splitSam = 0, g_otherAt = 0;
static void otherPanel(u32 panel) {
    static u32 who = 0, turn = 0; static int both = 0;
    if (panel != who) { who = panel; both = 0; }
    if (turn != g_ownTurns) { turn = g_ownTurns; both++; }
    if (both < 10) return;
    g_otherAt = GetTickCount(); g_splitSam = sam; if (!g_split) { g_split = true; logLine("split screen: two players"); }
    if (panel != g_panel2) { for (auto &l : g_second) { l.slot = slotNamed(panel, l.name); l.shown = l.owns = false; } g_panel2 = panel; }
    char now[sizeof g_text2]; EnterCriticalSection(&g_lock); memcpy(now, g_text2, sizeof now); LeaveCriticalSection(&g_lock);
    static wchar_t keep[400]; memcpy(keep, g_icon, sizeof keep); for (int i = 0; i < 4; i++) showLine(panel, now, g_second[i], i, 3 + i); memcpy(g_icon, keep, sizeof keep);
}
static void ownPanel() {
    g_ownTurns++;
    if (g_split && sam && sam != g_splitSam && GetTickCount() - g_otherAt > 3000) { g_split = false; g_firstSam = g_secondSam = 0; g_panel2 = 0; logLine("split screen: over"); }
}
static void (*volatile g_eachFrame)() = NULL;          // runs on the game's own thread, once per HUD update
extern "C" void __cdecl beforePanelUpdate(u32 panel) {
    if (g_eachFrame) g_eachFrame();
    if (rd32(panel) != PANEL_VT || g_inside) return;
    if (panel != g_panel) {
        if (g_panel && GetTickCount() - g_tipsAt < 1000) { otherPanel(panel); return; }       // stay with the first
        g_panel = panel; g_shown = 0; g_gameOwns = false; g_slot = slotNamed(panel, "HudDPadLeftButton");
        for (auto &l : g_lines) { l.slot = slotNamed(panel, l.name); l.shown = l.owns = false; }
        std::string found; for (auto &l : g_extra) { l.slot = slotNamed(panel, l.name); l.shown = l.owns = false; found += " " + std::to_string(l.slot); } for (auto &l : g_lines) found += " " + std::to_string(l.slot); logLine(("HUD: prompt slots" + found + ", first line " + std::to_string(g_slot)).c_str());
        if (g_slot < 0) logLine("HUD: the game's prompt slot was not found, no prompts");
    }
    if (g_slot < 0) return;
    g_tipsAt = GetTickCount(); ownPanel();
    char now[1200]; EnterCriticalSection(&g_lock); memcpy(now, g_hud.text, sizeof now); LeaveCriticalSection(&g_lock); now[sizeof now - 1] = 0;
    { static wchar_t keep[400]; memcpy(keep, g_icon, sizeof keep); showLines(panel, now); memcpy(g_icon, keep, sizeof keep); }     // the first line compares its icon with this one
    int want = tipFor(now);
    u32 *state = (u32 *)(uintptr_t)(panel + 0xD8 + g_slot * 4), *id = (u32 *)(uintptr_t)(panel + 0x84 + g_slot * 4);
    if (g_shown && !*state) { g_shown = 0;             // the game hid the whole panel
        g_pauseUntil = GetTickCount() + 700; }
    if (g_gameOwns && !*state) g_gameOwns = false;
    if (rd32(panel + 0x818)) want = 0;               // the game forces a tip of its own
    if (!g_shown && *state) return;                  // the game is using the slot
    std::wstring icon = want ? iconFor(now) : L"";
    if (want == 3 && now[0] == '[') icon = L"DIRECTION+" + icon;             // keyboard: move and press the throw key
    bool newIcon = want && want == g_shown && icon != g_icon;                // changed between keyboard and controller
    if ((want == g_shown && !newIcon) || g_gameOwns || (want && (int)(GetTickCount() - g_pauseUntil) < 0)) return;
    g_inside = true; g_iconSlot = g_slot;
    if (want) {
        GameText t = {WORDS[want], (int)wcslen(WORDS[want]) + 1, (int)wcslen(WORDS[want]) + 1, NULL, 0};
        wcsncpy(g_icon, icon.c_str(), 399);
        *id = 0; oSetTip((void *)(uintptr_t)panel, g_slot, &t, 0x7000 + want);
        *id = 0;                                     // the game must never look up a number it does not know
        oShowTip((void *)(uintptr_t)panel, g_slot, 1);
    } else oShowTip((void *)(uintptr_t)panel, g_slot, 0);
    g_inside = false;
    g_shown = want;
}
// Runs our part first, then the game's update exactly as it was called, whatever its arguments are.
extern "C" void hkPanelUpdate();
__asm__(".globl _hkPanelUpdate\n_hkPanelUpdate:\n pushal\n pushfl\n cld\n subl $528, %esp\n leal 15(%esp), %eax\n andl $-16, %eax\n fxsave (%eax)\n"
        " pushl %eax\n pushl %ecx\n call _beforePanelUpdate\n addl $4, %esp\n popl %eax\n fxrstor (%eax)\n addl $528, %esp\n popfl\n popal\n jmp *_oPanelUpdate\n");
static bool calls(u32 at, u32 target) { return rd8(at) == 0xE8 && rd32(at + 1) + at + 5 == target; }
static bool same(u32 at, const char *want, size_t n) { return readable(at, n) && !memcmp((void *)(uintptr_t)at, want, n); }
// A jump to another module at the start of the function, and the game's own code after it. `whole` = where the first untouched instruction begins.
static bool hookedByOther(u32 at, const char *want, size_t n, size_t whole) {
    if (!readable(at, n) || rd8(at) != 0xE9) return false;
    u32 to = at + 5 + rd32(at + 1); MEMORY_BASIC_INFORMATION m;
    if (VirtualQuery((void *)(uintptr_t)to, &m, sizeof m) != sizeof m || m.State != MEM_COMMIT || !(m.Protect & 0xF0) || m.AllocationBase == (void *)GetModuleHandleA(NULL)) return false;
    for (size_t i = 5; i < n; i++) { int c = rd8(at + i); if (c != (unsigned char)want[i] && !(i < whole && (c == 0x90 || c == 0xCC))) return false; }
    return true;
}
static char g_tipsWhy[160] = ""; static int g_tipsShared = 0;
static bool usable(const char *name, u32 at, const char *want, size_t n, size_t whole) {
    if (same(at, want, n)) return true;
    if (hookedByOther(at, want, n, whole)) { g_tipsShared++; return true; }
    int k = snprintf(g_tipsWhy, sizeof g_tipsWhy, "%s at %08X has", name, at);
    for (size_t i = 0; i < n && k < (int)sizeof g_tipsWhy - 4; i++) k += snprintf(g_tipsWhy + k, sizeof g_tipsWhy - k, " %02X", rd8(at + i) & 255);
    return false;
}
static int hookTips() {
    g_tipsShared = 0;
    if (!usable("SetTip", SET_TIP, "\x55\x8B\xEC\x83\xEC\x78\x33\xC0\x53\x56\x8B\x75\x08\x57", 14, 6) || !usable("ShowTip", SHOW_TIP, "\x55\x8B\xEC\x83\xEC\x50\x53\x8B\x5D\x08\x85\xDB", 12, 6)
        || !usable("ShowTip's end", SHOW_END, "\x5E\x5B\xC9\xC2\x08\x00", 6, 0) || !usable("the panel update", PANEL_UPDATE, "\x55\x8D\x6C\x24\x8C\x81\xEC\xF4\x00\x00\x00\x53\x57\x8B\xD9", 15, 5)) return 0;
    if (!calls(0x00DA3050, ICON) || !calls(0x00DA3088, ASSIGN)) { snprintf(g_tipsWhy, sizeof g_tipsWhy, "the calls inside SetTip go to %08X and %08X", rd32(0x00DA3051) + 0x00DA3055, rd32(0x00DA3089) + 0x00DA308D); return 0; }
    MH_STATUS st = MH_Initialize(); if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) return -1;
    void *a = (void *)(uintptr_t)SET_TIP, *b = (void *)(uintptr_t)SHOW_TIP, *c = (void *)(uintptr_t)PANEL_UPDATE, *d = (void *)(uintptr_t)ICON;
    if (MH_CreateHook(a, (void *)hkSetTip, (void **)&oSetTip) != MH_OK || MH_CreateHook(b, (void *)hkShowTip, (void **)&oShowTip) != MH_OK || MH_CreateHook(c, (void *)hkPanelUpdate, &oPanelUpdate) != MH_OK || MH_CreateHook(d, (void *)hkIcon, (void **)&oIcon) != MH_OK
        || MH_EnableHook(d) != MH_OK || MH_EnableHook(a) != MH_OK || MH_EnableHook(b) != MH_OK || MH_EnableHook(c) != MH_OK) { MH_RemoveHook(d); MH_RemoveHook(c); MH_RemoveHook(b); MH_RemoveHook(a); return -1; }
    return 1;
}
static void tellSecond(const std::string &text) { EnterCriticalSection(&g_lock); snprintf(g_text2, sizeof g_text2, "%s", text.c_str()); LeaveCriticalSection(&g_lock); }
static DWORD WINAPI tipThread(LPVOID) {
    while (!g_drawing) Sleep(200);
    int r = 0; for (int i = 0; i < 60 && !(r = hookTips()); i++) Sleep(1000);
    if (!r) logLine(g_tipsWhy); else if (r > 0 && g_tipsShared) logLine("game prompts: another mod uses them too (FusionFix split screen?), working together with it");
    logLine(r > 0 ? "game prompts ready" : r ? "game prompts: hooking failed, no prompts" : "game prompts: different game code, no prompts");
    return 0;
}
// The mod itself only draws the credit, the controls hint and the controls screen. Prompts are the game's own or none.
static bool tipShows(const char *text) { return strncmp(text, "MOD MADE BY", 11) && !strstr(text, "SHOW CONTROLS") && strncmp(text, "SPLINTER CELL: CONVICTION UNCUT", 31); }
