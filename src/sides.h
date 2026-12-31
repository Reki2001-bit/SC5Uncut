// Shoulder swap. The game's camera settings (ConvictionCamera.ini) place the camera about 45 cm to the RIGHT of Sam: the middle number of idealMin / idealMid / idealMax
// and of "secure". The other shoulder is the same number, negative. We find these numbers in memory by their values and change them just before the camera's own update, so
// walls, the reticle and the aim stay the game's own work. Cover has its own left and right cameras and is left alone. The gun stays in Sam's right hand.
struct SwMode { const char *name; float ideal[3][3], secure[3]; };
static const SwMode SW_MODES[] = {
    {"walk",        {{-190, 45, 0},  {-190, 45, -22}, {-100, 45, -10}}, {0, 29.5f, 0}},
    {"walk aim",    {{-110, 55, 35}, {-130, 45, -15}, {-130, 40, 25}},  {0, 29.5f, 0}},
    {"crouch",      {{-190, 50, 20}, {-190, 50, 0},   {-100, 50, 20}},  {0, 29.5f, 15}},
    {"crouch aim",  {{-100, 43, 20}, {-130, 43, 2},   {-80, 38, 30}},   {0, 29.5f, 15}},
    {"run",         {{-190, 55, 0},  {-190, 55, -20}, {-140, 55, 0}},   {0, 10, 0}},
    {"shield",      {{-140, 35, 0},  {-135, 45, -20}, {-70, 40, -12}},  {-10, 31.5f, 15}},
    {"shield aim",  {{-150, 40, 5},  {-150, 40, -10}, {-120, 40, 15}},  {-10, 31.5f, 15}},
};
static const int SW_COUNT = sizeof SW_MODES / sizeof SW_MODES[0];
struct SwSpot { u32 at; float x, z, y; };                     // one place with three numbers, y as the game had it. Not in the game's order, or the search would find this list
static std::vector<SwSpot> swSpots; static CRITICAL_SECTION swLock; static float swNow = 1;      // under swLock; swNow = what the settings hold now: 1 = right, -1 = left
static volatile int swState = 0;                              // 0 = not looked yet, 1 = ready, -1 = this game is different
static volatile bool swLeft[2] = {}; static float swSide[2] = {1, 1}; static volatile u32 swCam[2] = {}; static volatile u32 swAsked[2] = {};
static volatile long swLost = 0;

struct SwLive { u32 at; int mode, two; bool safe; float way; };      // at = idealMin; safe = the secure place is there too; way: 1 = right, -1 = left
static std::vector<SwLive> swLive; static volatile u32 swSecure = 0; static const u32 SW_IMPL = 0x580;      // under swLock; swSecure = how far "secure" lies before idealMin
static bool swIs(u32 a, const float *w) { float v[3]; return grab(a, v, 12) && !memcmp(v, w, 12); }
static int swFind() {                                         // off the game's thread; the settings must hold the game's own values (right shoulder)
    std::vector<SwSpot> found; std::set<u32> have; auto add = [&](u32 a, const float *w) { if (have.insert(a).second) found.push_back({a, w[0], w[2], w[1]}); };
    int kinds = 0; for (const SwMode &m : SW_MODES) {
        int n = 0, safe = 0, alone = 0; u32 step = 0;
        for (u32 a : scanMem(m.ideal[1], 12, true, 4)) {
            u32 s = 0; for (u32 k = 12; k <= 0x80 && !s; k += 4) if (swIs(a - k, m.ideal[0]) && swIs(a + k, m.ideal[2])) s = k;      // all three in a row, the same distance apart
            if (!s) { alone++; if (alone <= 3) for (int l = -3; l < 4; l++) { u32 d[8] = {}; grab(a + l * 32, d, 32); note("shoulder: %s alone %08X %+4d: %08X %08X %08X %08X %08X %08X %08X %08X", m.name, a, l * 32, d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7]); } continue; }
            for (int i = 0; i < 3; i++) add(a + (i - 1) * s, m.ideal[i]); n++; step = s;
            for (u32 k = 12; k <= 0x100; k += 4) if (swIs(a - s - k, m.secure)) { add(a - s - k, m.secure); safe++; swSecure = k; break; }
        }
        note("shoulder: secure %X before; %s: %d blocks, %X apart, %d with the secure place, %d alone", (u32)swSecure, m.name, n, step, safe, alone); if (step && step != 12) swSecure = 0; kinds += n > 0;
    }
    EnterCriticalSection(&swLock); swSpots.swap(found); swNow = 1; swLive.clear(); LeaveCriticalSection(&swLock); return kinds;
}
static void swPut(float side) {                               // under swLock. Writes only where the numbers are still the ones we know
    if (side == swNow) return; size_t n = 0;
    for (SwSpot &p : swSpots) { float v[3], was = p.y * swNow; if (!grab(p.at, v, 12) || v[0] != p.x || v[2] != p.z || std::fabs(v[1] - was) > .01f) { swLost = swLost + 1; continue; } wrf(p.at + 4, p.y * side); swSpots[n++] = p; }
    swSpots.resize(n); swNow = side;
}
// When a camera mode begins, the game copies the settings into a working copy of its own and uses only that. So the settings change at once (for the next mode), and the
// copies in use glide. They hang on the camera: ECamera +580 = its inner object, from there the camera's entities (CameraEntity_Mode, _Blender).
static int swRow(const float *v) {                            // which mode's three places these are, whatever the side; -1 = none
    for (int m = 0; m < SW_COUNT; m++) { bool ok = true; for (int i = 0; i < 3 && ok; i++) { const float *w = SW_MODES[m].ideal[i]; ok = v[i * 3] == w[0] && v[i * 3 + 2] == w[2] && std::fabs(v[i * 3 + 1]) <= w[1] + .01f; } if (ok) return m; } return -1;
}
static bool swRead(u32 a, void *to, u32 n) { SIZE_T got = 0; return ReadProcessMemory(GetCurrentProcess(), (void *)(uintptr_t)a, to, n, &got) && got == n; }
static void swWalk(int two) {                                 // off the game's thread: the copies that hang on this camera
    u32 cam = swCam[two], first = cam ? peek(cam + SW_IMPL) : 0; if (first < 0x10000 || (first & 3)) return;
    struct Node { u32 at, from, off; int depth; }; std::vector<Node> todo = {{first, cam, SW_IMPL, 0}}; std::set<u32> seen = {first, cam}; std::vector<SwLive> got; static std::set<u32> told; static u32 b[0x200];
    for (size_t k = 0; k < todo.size() && k < 500; k++) {
        Node n = todo[k]; u32 words = 0; for (; words < 0x200 && swRead(n.at + words * 4, b + words, 0x100); words += 0x40) {} if (!words) continue;
        const bool entity = b[0] >= 0x01010700 && b[0] <= 0x01010E00;
        for (u32 i = 0; i + 9 <= words; i++) {
            float v[9]; memcpy(v, b + i, 36); if (v[0] >= 0 || v[0] < -1000 || !(v[0] == v[0])) continue; int m = swRow(v); if (m < 0) continue; u32 at = n.at + i * 4;
            EnterCriticalSection(&swLock); bool table = false; for (SwSpot &p : swSpots) if (p.at == at) { table = true; break; }
            if (entity || !k || !table) {      // in use. What the search took for a setting is taken off that list
                if (table) for (size_t q = 0; q < swSpots.size(); ) if (swSpots[q].at >= at - swSecure && swSpots[q].at < at + 36) swSpots.erase(swSpots.begin() + q); else q++;
                float sec[3]; bool safe = swSecure && swRead(at - swSecure, sec, 12) && sec[0] == SW_MODES[m].secure[0] && sec[2] == SW_MODES[m].secure[2] && std::fabs(std::fabs(sec[1]) - SW_MODES[m].secure[1]) < .01f;
                got.push_back({at, m, two, safe, std::max(-1.f, std::min(1.f, v[4] / SW_MODES[m].ideal[1][1]))}); table = false;
            }
            LeaveCriticalSection(&swLock); if (told.size() < 60 && told.insert(at).second) note("shoulder: player %d, %s %s at %08X = %08X +%X (first word %08X), step %d from %08X +%X, y %.1f, %d looked at", two + 1, SW_MODES[m].name, table ? "setting" : "in use", at, n.at, i * 4, b[0], n.depth, n.from, n.off, v[4], (int)k);
        }
        if (n.depth < 3) for (u32 i = 0; i < words && todo.size() < 500; i++) if (b[i] > 0x1400000 && b[i] < 0xFFFF0000 && !(b[i] & 3) && seen.insert(b[i]).second) todo.push_back({b[i], n.at, i * 4, n.depth + 1});
    }
    EnterCriticalSection(&swLock); std::vector<SwLive> all; for (SwLive &o : swLive) if (o.two != two) all.push_back(o);
    for (SwLive &g : got) { for (SwLive &o : swLive) if (o.at == g.at && o.mode == g.mode && o.two == two) g = o; all.push_back(g); } swLive.swap(all); LeaveCriticalSection(&swLock);      // one that is gliding goes on from where it is
}
static float swEase(float way) { if (way >= 1 || way <= -1) return way; float t = (way + 1) / 2; return 2 * t * t * (3 - 2 * t) - 1; }
// The game's thread, before the camera's own work, once per picture and player: each player has his own shoulder.
static bool swAims(int p, u32 me);
#include "mirror.h"
static void swBefore(u32 cam) {
    if (cam == swCam[0]) mrBoth(0);
    if (swState != 1) return; int two = swCam[1] && cam == swCam[1]; if (!two && cam != swCam[0]) return;
    static LARGE_INTEGER was[2]; LARGE_INTEGER now, f; QueryPerformanceCounter(&now); QueryPerformanceFrequency(&f); float dt = std::min(.1f, (float)((double)(now.QuadPart - was[two].QuadPart) / f.QuadPart)); was[two] = now;
    const float want = swLeft[two] ? -1.f : 1.f, by = dt / .15f; swSide[two] = want;      // 0.3 s from side to side
    EnterCriticalSection(&swLock); swPut(want);
    for (SwLive &l : swLive) {
        if (l.two != two) continue; const SwMode &m = SW_MODES[l.mode]; float v[9]; if (l.way == want) { u32 y = 0; float have = 0; if (!grab(l.at + 16, &y, 4)) continue; memcpy(&have, &y, 4); if (have == m.ideal[1][1] * want) continue; }
        if (!grab(l.at, v, 36) || swRow(v) != l.mode) continue;      // used for something else meanwhile
        l.way = want > l.way ? std::min(want, l.way + by) : std::max(want, l.way - by); float s = swEase(l.way); swSide[two] = s; for (int i = 0; i < 3; i++) wrf(l.at + i * 12 + 4, m.ideal[i][1] * s);
        float sec[3]; if (l.safe && grab(l.at - swSecure, sec, 12) && sec[0] == m.secure[0] && sec[2] == m.secure[2] && std::fabs(sec[1]) <= m.secure[1] + .01f) wrf(l.at - swSecure + 4, m.secure[1] * s);
    }
    LeaveCriticalSection(&swLock);
}
// Only for the log: copies that are still on the old side a while after a press, wherever they are.
static void swLeftOver() {
#ifdef WRITE_LOG
    float side = swLeft[0] ? 1.f : -1.f; int all = 0; for (const SwMode &m : SW_MODES) { float w[9]; for (int i = 0; i < 3; i++) { w[i * 3] = m.ideal[i][0]; w[i * 3 + 1] = m.ideal[i][1] * side; w[i * 3 + 2] = m.ideal[i][2]; }
        for (u32 a : scanMem(w, 36, true, 4)) if (all++ < 12) { u32 vt = 0, k = 0; for (; k < 0x1000 && !vt; k += 4) { u32 x = peek(a - k); if (x >= 0x01010700 && x <= 0x01010E00) vt = x; } note("shoulder: STILL ON THE OLD SIDE: %s at %08X, entity %08X %X before", m.name, a, vt, k); } }
    note("shoulder: %d copies still on the old side", all);
#endif
}
static void swAfter(u32 cam) {                                // only for the log: where the camera really is, seen from Sam
#ifdef WRITE_LOG
    int two = swCam[1] && cam == swCam[1]; u32 me = two ? (u32)g_secondSam : sam; if (swState != 1 || !swAsked[two] || !me || (!two && cam != swCam[0])) return;
    static u32 last[2]; u32 t = GetTickCount(); if (t - swAsked[two] > 2500 || t - last[two] < 100) return; last[two] = t; float c[3], s[3]; if (!grab(cam + fcLoc.off, c, 12) || !grab(me + 0x94, s, 12)) return;
    float yaw = (rd32(cam + fcRot.off + 4) & 0xFFFF) * 6.2831853f / 65536, x = c[0] - s[0], y = c[1] - s[1];
    note("shoulder: player %d, %4u ms, wanted %+.2f, camera %+.0f cm to the right, %.0f behind, %.0f above, %s", two + 1, t - swAsked[two], swSide[two], -x * std::sin(yaw) + y * std::cos(yaw), -x * std::cos(yaw) - y * std::sin(yaw), c[2] - s[2], two ? "" : samState().c_str());
#endif
}
static volatile bool swLook2 = false;
static void swPress(int two) {
    if (swState != 1) { if (!two) tell(swState < 0 ? "SHOULDER SWAP: NOT POSSIBLE" : "SHOULDER SWAP: NOT READY YET"); return; }
    swLeft[two] = !swLeft[two]; swAsked[two] = GetTickCount() | 1; EnterCriticalSection(&swLock); int n = (int)swSpots.size(); LeaveCriticalSection(&swLock);
    swLook2 = true; note("shoulder: player %d wants %s, %d numbers, %ld lost", two + 1, swLeft[two] ? "left" : "right", n, (long)swLost);
}
// The game's own list of blocked actions stops what the controller's combination (LT + LEFT) would do besides: LEFT also changes the gadget, so not while the rest of the
// combination is held; LT also takes cover, rolls and slides, so not while the player aims (right stick, middle mouse button) outside of cover.
struct SwBlock { unsigned button; const char *name, *cmd; u32 ix, cx; };      // button 0 = while aiming
static SwBlock swActs[] = {{4, "InventoryUtilityState", "CycleLeft"}, {8, "InventoryUtilityState", "CycleRight"}, {1, "UseSonarGogglesState", "Normal"}, {1, "UseSonarGogglesState", "ForceOff"},
    {0, "CoverNavStartState", ""}, {0, "CoverNavStartState", "InstantCheck"}, {0, "RollState", ""}, {0, "SlideOnGroundState", ""}};
static const int SW_ACTS = sizeof swActs / sizeof swActs[0];
static volatile bool swNames = false, swHold[2] = {}; static u32 swMine[2][SW_ACTS] = {};      // swMine = the Sam we blocked it for
static Prop swAimBit; static bool swAimKnown = false; static u32 swAimAt[2] = {};      // since when he aims outside of cover, 0 = he does not
static void swNamesFind() {
    for (SwBlock &b : swActs) { b.ix = nameIndex(b.name); b.cx = b.cmd[0] ? nameIndex(b.cmd) : 0; if (!b.ix || (b.cmd[0] && !b.cx)) { b.ix = 0; note("shoulder: the game has no name %s %s", b.name, b.cmd); } }
    swAimKnown = fcProp("EPlayerPawn", "m_bIsInPreciseAimingMode", swAimBit); note("shoulder: aiming %s +%X %X", swAimKnown ? "is" : "NOT found", swAimBit.off, swAimBit.mask); swNames = true;
}
static bool swAims(int p, u32 me) {                           // on foot or with a human shield; cover, ledges and pipes have cameras of their own
    if (!swAimKnown || swState != 1 || !(rd32(me + swAimBit.off) & swAimBit.mask)) return false; std::string s = samState(p ? secondSm() : sm); return s == "MovementState" || s.compare(0, 11, "HumanShield") == 0;
}
static void swBlocks() {                                      // the game's thread, with its own updates
    if (!swNames) return;
    for (int p = 0; p < 2; p++) {
        As as(p); u32 me = cValid() ? cMe() : 0, t = GetTickCount(); bool aims = cfg.swapOn && me && swAims(p, me);
        if (aims != (swAimAt[p] != 0)) { swAimAt[p] = aims ? t | 1 : 0; note("shoulder: player %d %s", p + 1, aims ? "aims" : "does not aim outside of cover any more"); } swTell[p] = aims && t - swAimAt[p] >= 2000 && t - swAimAt[p] < 0x80000000u;
        if (l_code > 0) for (int i = 0; i < SW_ACTS; i++) {
            SwBlock &b = swActs[i]; u32 &mine = swMine[p][i]; if (mine && mine != me) mine = 0; if (!me || !b.ix) continue;
            bool want = b.button ? swHold[p] && swState == 1 && (cfg.swapPad.mask & b.button) : aims; if (want == (mine != 0) || (mine && l_sam_[p])) continue;      // carrying and the free camera block more: they count on what was blocked when they began
            u32 list = rd32(me + AT_ACTIONS), ix = b.ix, cx = b.cx; if (!l_listOk(list)) continue; const Named n = {ix, cx, b.name, b.cmd};
            if (want) { if (!l_listed(list, n)) { l_block(list, NULL, &ix, &cx); if (l_listed(list, n)) mine = me; } } else { l_allow(list, NULL, &ix, &cx); mine = 0; }
        }
    }
}
static void swKeys(const Input &in) {                         // after the free camera has taken its keys away
    if (!cfg.swapOn) { for (int i = 0; i < 2; i++) { swHold[i] = false; if (swLeft[i]) swPress(i); } return; }      // switched off with F5 while on the left: back
    static bool was[2] = {}; bool now[2] = {keyHeld(in, cfg.swap.key) || padHeld(in, cfg.swapPad), cfg.swapPad.mask && (in.buttons2 & cfg.swapPad.mask) == cfg.swapPad.mask};
    const unsigned rest = cfg.swapPad.mask & ~0xFu; swHold[0] = rest && (in.buttons & rest) == rest && !(camHolds); swHold[1] = rest && g_split && (in.buttons2 & rest) == rest;
    for (int i = 0; i < 2; i++) { if (now[i] && !was[i] && (!i || g_split)) swPress(i); was[i] = now[i]; }
}
static u32 swCamOf(u32 me) { u32 c = me ? w_object(me, "Controller") : 0, cam = c ? w_object(c, "m_camera") : 0; return cam && className(cam) == "ECamera" ? cam : 0; }
static void swLook() {                                        // whose camera is whose, and the settings, once per level
    u32 me = samValid() ? sam : 0; swCam[0] = swCamOf(me); swCam[1] = g_split ? swCamOf(g_secondSam) : 0; if (!swCam[0]) return;
    static u32 done = 0; EnterCriticalSection(&swLock); bool whole = !swSpots.empty(); for (SwSpot &p : swSpots) { float v[3]; if (!grab(p.at, v, 12) || v[0] != p.x || v[2] != p.z) { whole = false; break; } } LeaveCriticalSection(&swLock);
    if (whole || (done == me && swState)) return; done = me;
    swState = 0; Sleep(60); EnterCriticalSection(&swLock); swPut(1); LeaveCriticalSection(&swLock);      // what is left of the old ones back to the right first
    int n = swFind(); swState = n >= 2 ? 1 : -1; note("shoulder swap: %s, %d of %d kinds, %d numbers", n >= 2 ? "ready" : "NOT possible", n, SW_COUNT, (int)swSpots.size());
}
static DWORD WINAPI swThread(LPVOID) {
    static volatile LONG on = 0; if (InterlockedExchange(&on, 1)) return 0; while (fcState != 1) Sleep(500); swNamesFind(); u32 looked = 0, walked = 0, late = 0; int checks = 0;
    for (;; Sleep(15)) {
        u32 t = GetTickCount(); if (!looked || t - looked > 500) { looked = t | 1; swLook(); } if (swState != 1) continue;
        if (swLook2) { swLook2 = false; walked = 0; late = t | 1; } bool soon = late && t - late < 2000;      // at once after a press, often for two seconds, then now and then
        if (!walked || t - walked > (soon ? 60u : 500u)) { walked = t | 1; swWalk(0); if (swCam[1]) swWalk(1); }
        if (late && !soon && checks < 4) { checks++; late = 0; swLeftOver(); }
    }
}
