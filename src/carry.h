// Carrying a body on the shoulder with the moves of Splinter Cell: Blacklist (added to the player's own animation files by the install script).
// While Sam carries, his standing, walking, starting, stopping and turning entries in the game's move table point to the carry versions.
#include <algorithm>
#include <cstdarg>
static void note(const char *f, ...) {
    char b[1400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
#ifdef WRITE_LOG      // main.cpp
    if (FILE *o = fopen((g_dir + "conviction_uncut.log").c_str(), "a")) { fprintf(o, "%s\n", b); fclose(o); }
#endif
}
static bool grab(u32 a, void *to, size_t n) { for (size_t i = 0; i < n;) { size_t k = std::min(n - i, (size_t)(0x1000 - ((a + i) & 0xFFF))); if (!readable(a + i, k)) return false; memcpy((char *)to + i, (void *)(uintptr_t)(a + i), k); i += k; } return true; }
static u32 peek(u32 a) { u32 v; return grab(a, &v, 4) ? v : 0; }
static LONG CALLBACK onFault(EXCEPTION_POINTERS *e) {
    static volatile LONG count = 0; static void *last = NULL;
    DWORD c = e->ExceptionRecord->ExceptionCode; void *at = e->ExceptionRecord->ExceptionAddress;
    if ((c != 0xC0000005 && c != 0xC000001D && c != 0xC0000094 && c != 0xC00000FD && c != 0xC0000096) || at == last) return EXCEPTION_CONTINUE_SEARCH;
    HMODULE m = NULL; char name[MAX_PATH] = "?";
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)at, &m);
    if (m == GetModuleHandleA("kernelbase.dll") || m == GetModuleHandleA("kernel32.dll")) return EXCEPTION_CONTINUE_SEARCH;   // our own "is this readable" checks
    if (InterlockedIncrement(&count) > 25) return EXCEPTION_CONTINUE_SEARCH;
    last = at; if (m) GetModuleFileNameA(m, name, sizeof name);
    CONTEXT *x = e->ContextRecord; const char *file = strrchr(name, '\\');
    char s[900]; int n = snprintf(s, sizeof s, "FAULT %08lX at %p (%s+%X) thread %lu, %s %08lX, eax %08lX ebx %08lX ecx %08lX edx %08lX esi %08lX edi %08lX ebp %08lX esp %08lX, callers:",
        c, at, file ? file + 1 : name, (unsigned)((char *)at - (char *)m), GetCurrentThreadId(), e->ExceptionRecord->NumberParameters > 1 && e->ExceptionRecord->ExceptionInformation[0] ? "writing" : "reading",
        e->ExceptionRecord->NumberParameters > 1 ? (DWORD)e->ExceptionRecord->ExceptionInformation[1] : 0, x->Eax, x->Ebx, x->Ecx, x->Edx, x->Esi, x->Edi, x->Ebp, x->Esp);
    u32 self = (u32)(uintptr_t)g_self;
    for (u32 i = 0, k = 0; i < 400 && k < 24 && n < 800; i++) {
        u32 v = peek(x->Esp + i * 4);
        if (v >= 0x401000 && v < 0xF29000) { n += snprintf(s + n, sizeof s - n, " %08X", v); k++; }
        else if (v > self && v < self + 0x80000) { n += snprintf(s + n, sizeof s - n, " mod+%X", v - self); k++; }
    }
    note("%s", s);
    return EXCEPTION_CONTINUE_SEARCH;
}
static void watchFaults() { static bool on = false; if (!on) { on = true; AddVectoredExceptionHandler(0, onFault); note("--- crash notes on, mod at %p ---", (void *)g_self); } }


static const u32 ENTRY_VT = 0x0112A364, ENTRY_VT2 = 0x0112A354, REF_VT = 0x00F3D9B4, IDLE = 0xDA367AE4;
enum Kind { Stand, Walk, Step };                        // Step = the game's own starts, stops and sharp turns
struct Pair { u32 id; Kind kind; };
static const u32 LEGS = 0x00C51100;                     // our numbers: walks ^ (LEGS + 9), steps ^ LEGS, every way of standing = IDLE
static const Pair PAIRS[] = {
    // Sam, then Archer and Kestrel (439CFBDB, C6CE5F7A), then every other way of standing without a weapon
    {0x0EF2AA8D, Stand}, {0x07F1EF9E, Stand}, {0x23C26BEF, Stand}, {0x439CFBDB, Stand}, {0xC6CE5F7A, Stand}, {0x85B33A14, Stand},
    {0xDB134396, Stand}, {0xA01E17AF, Stand}, {0x365E2F84, Stand}, {0x195C8CA1, Stand}, {0xDF855285, Stand}, {0xB0F04DBB, Stand},
    {0xE63B91F4, Stand}, {0x7D0A9AA8, Stand}, {0x71D27015, Stand}, {0x3E69CDB0, Stand},
    {0x253C9F13, Walk}, {0xFFEBBA93, Walk}, {0xB2AEA1DA, Walk}, {0x906A6F2F, Walk}, {0xAA9CD137, Walk}, {0x790368CC, Walk},
    {0xC8BFA203, Walk}, {0xEC10B4C2, Walk}, {0xA04AF7BC, Walk}, {0x3F05D076, Walk},
    {0x276F8213, Step}, {0x85D7E694, Step}, {0xE80F4743, Step}, {0xFC5DCC64, Step}, {0xA3801FEC, Step}, {0xEA568678, Step},
    {0xAB18E1D4, Step}, {0xC52D28AA, Step}, {0x543F4B0E, Step}, {0x09BE4E38, Step}, {0x74323517, Step}, {0x7785AFAC, Step},
    {0xFC85E1DD, Step}, {0x8F6ED940, Step}, {0xC5B2AC6C, Step}, {0x73A065D4, Step}, {0x418E23F1, Step}, {0x0FC0148C, Step},
    {0x520D5499, Step}, {0xA463E825, Step}, {0x9F544D8F, Step}, {0x805FBF07, Step}, {0x8F8D75E2, Step}, {0x19194993, Step},
    {0x81F5EA35, Step}, {0xDDA0D7DD, Step}, {0x06CA8E37, Step}, {0x2F24171C, Step},
};
static u32 target(const Pair &p) { return p.kind == Stand ? IDLE : p.id ^ (p.kind == Walk ? LEGS + 9 : LEGS); }
static u32 half(float f) {                             // enough for 0 and 0.01 to 1000
    if (f <= 0) return 0; u32 v; memcpy(&v, &f, 4); return ((((v >> 23) - 112) << 10) + ((v >> 13) & 0x3FF));
}
// a standing entry gets the 8 s of our files; walks and steps keep the game's own timing. The blend time stays
static void standing(u32 w[2], const u32 old[2]) { w[0] = half(8) << 16; w[1] = half(8 - 1 / 30.f) | (old[1] & 0xFFFF0000); }
struct Swap { u32 entry, id, ref, time[2], to, toRef, now[2]; Kind kind; };
static std::vector<Swap> swaps_[2] = {};
#define swaps swaps_[c_two]
static volatile bool carrying_[2] = {};
#define carrying carrying_[c_two]
static u32 recordVt = 0;
static bool shape(u32 e) { return rd32(e) == ENTRY_VT && rd32(e + 0x18) == ENTRY_VT2 && rd32(e + 0x30) == REF_VT; }
static bool entryOk(u32 e, u32 id) { return shape(e) && rd32(e + 0x2C) == id; }
static bool count(u32 rec, int by) {                   // use counter of a loaded animation
    u32 n = rd32(rec + 4); if (rd32(rec) != recordVt || n < 1 || n > 100000 || !readable(rec + 4, 4)) return false;
    InterlockedExchangeAdd((volatile LONG *)(uintptr_t)(rec + 4), by); return true;
}
// idle records still counted while the put-down stands in for them
static std::vector<u32> extra_[2] = {};
#define extra extra_[c_two]
static u32 putRecord_[2] = {};
#define putRecord putRecord_[c_two]
static u32 throwRecord_[2] = {};
#define throwRecord throwRecord_[c_two]
#include "whose.h"
// The way the game itself forces walking: a cap on whatever speed the player asks for. Conviction's own walk is made for about 200, a man with a body is slower.
static const float PACE = 160; 
static float paceNow_[2] = {};
#define paceNow paceNow_[c_two]
static float capBase_[2] = {};
#define capBase capBase_[c_two]
static u32 capSam_[2] = {};
#define capSam capSam_[c_two]
static bool capOn_[2] = {};
#define capOn capOn_[c_two]
static void capWrite(float f) { if (!capSam || !cValid() || cMe() != capSam) return; u32 v; memcpy(&v, &f, 4); wr32(cMe() + 0xBC4, v); paceNow = f; }
static void setCap(bool on) {
    if (!on) { if (capOn && cValid() && cMe() == capSam && rdf(cMe() + 0xBC4) == paceNow) { u32 v; memcpy(&v, &capBase, 4); wr32(cMe() + 0xBC4, v); } capOn = false; capSam = 0; return; }
    if (!cValid()) return; float b = rdf(cMe() + 0xBC4); if (!(b >= PACE)) { note("cap left alone: %g", b); return; }
    capBase = b; capSam = cMe(); capOn = true; capWrite(PACE);
}
static void pace() {
    if (carrying && capSam != cMe() && cValid()) setCap(true);
    if (!capOn || !cValid() || cMe() != capSam) return;
    float f = rdf(cMe() + 0xBC4); if (f != paceNow && f >= PACE) { capBase = f; capWrite(PACE); }       // the game set its own cap meanwhile
}
// Sam's middle above the floor, from the game's own collision size
static void findFloor() {
    static u32 at = 0; static bool done = false; if (!nameBase || !cValid()) return; u32 index = 0;
    if (!done) for (u32 i = 1; i < 0x40000 && !index; i++) { u32 e = rd32(nameBase + i * 4); if (e && tolower(rd8(e + 8)) == 'c' && lower(rdstr(e + 8)) == "collisionheight") index = i; }
    done = true; if (index) for (u32 a : scanValue(index)) {
        u32 p = a - 0x20, c = rd32(p + 0x24), cls = rd32(p + 0x18);
        if (c && cls && nameOf(rd32(c + 0x20)) == "FloatProperty" && nameOf(rd32(cls + 0x20)) == "Actor") { at = rd16(p + 0x3E); break; }
    }
    float h = at ? rdf(cMe() + at) : 0; if (h > 80 && h < 130) sh_floor = h / 100;      // only his standing height counts
    note("collision height %g at +%X, floor taken %.2f m below Sam's middle", h, at, sh_floor);
}
// ---- doors, props and people do not touch the carried body; floors and walls (fixed things) still do
static const u32 TOUCH = 0x009097B0, TOUCH_SLOT = 0x010E682C + 4; static volatile long touchRefused = 0, touchKinds[16] = {};
typedef void *(__fastcall *Touch)(void *, void *, char *, u32, u32); static Touch oTouch = NULL;
static int isGhost(u32 body) { for (int p = 0; p < 2; p++) if (ghostOn_[p]) for (int i = 0; i < 17; i++) if (ghost_[p][i] == body) return p + 1; return 0; }
static void *__fastcall hkTouch(void *self, void *edx, char *result, u32 a, u32 b) {
    if ((ghostOn_[0] || ghostOn_[1]) && a > 0x10000 && b > 0x10000) {
        int ga = isGhost(a - 0x10), gb = isGhost(b - 0x10);
        if (ga != gb) { u32 other = (ga ? b : a) - 0x10; if (*(volatile u32 *)(uintptr_t)other == RIGID_VT) { int kind = *(volatile unsigned char *)(uintptr_t)(other + P_TYPE) & 15; InterlockedIncrement(&touchKinds[kind]); if (kind != 7) { InterlockedIncrement(&touchRefused); *result = 0; return result; } } }
    }
    return oTouch(self, edx, result, a, b);
}
static int hookTouch() {
    unsigned char c[0x80]; int ret = 0; if (rd32(TOUCH_SLOT) != TOUCH || !grab(TOUCH, c, sizeof c)) { note("collision check not found, doors still touch the body"); return 0; }
    for (int i = 0; i < 0x7D && !ret; i++) if (c[i] == 0xC2 && !c[i + 2]) ret = c[i + 1]; else if (c[i] == 0xC3 && c[i + 1] == 0xCC) break;
    if (ret != 12) { note("collision check has another shape (%d), left alone", ret); return 0; }
    MH_STATUS s = MH_Initialize(); if (s != MH_OK && s != MH_ERROR_ALREADY_INITIALIZED) return 0;
    if (MH_CreateHook((void *)(uintptr_t)TOUCH, (void *)hkTouch, (void **)&oTouch) != MH_OK || MH_EnableHook((void *)(uintptr_t)TOUCH) != MH_OK) { note("collision check could not be hooked"); return 0; }
    note("collision check hooked: doors and people do not touch the carried body"); return 1;
}
static int testWay = -2;                                // tests only: the way the imitation body lies
static void lift() {
    if (testWay >= 0) { shoulder = true; if (sh_pickAsk) sh_pickWay = testWay; return; }
    if (!cDragging() && !cNear()) { note("no limp body within reach: nothing lifted"); return; }
    sho.since = 0; sh_throw = sh_ended = false; shoulder = true; if (!cDragging()) cPress();
}
#include "props.h"
#include "limits.h"
// ---- Sam puts the body down with Blacklist's own move, played in place of his idle
// the game keeps an idle running after a swap; pointing its "current move" at another entry makes it choose, and so begin, again
static float fromHalf(u32 h) { int e = (h >> 10) & 31; return e ? std::ldexp(1 + (h & 1023) / 1024.f, e - 15) : 0; }
static bool restart(const std::vector<u32> &idles, u32 id, u32 most, const char *what, bool nudge = true, const std::set<u32> *any = NULL) {
    auto wanted = [&](u32 e) { u32 i = o_id(cMe(), e); return i == id || (any && any->count(i)); };
    u32 mesh = rd32(cMe() + 0x210), mm = rd32(mesh) == MESH_VT ? rd32(mesh + 0xC4) : 0; if (!mm || rd32(mm) != MOVE_VT || idles.empty()) return false;
    u32 began = GetTickCount(), first = rd32(mm + 0x508), nudges = 0, wrote = 0, wroteAt = 0; float t = 0;
    for (u32 n; (n = GetTickCount() - began) < most; Sleep(4)) {
        if (!cValid()) return false;
        u32 e = rd32(mm + 0x508); t = rdf(mm + 0x1414);
        if (shape(e) && wanted(e) && t >= 0 && t <= n / 1000.f + .03f) { note("%s: began after %u ms, %u nudges, clock %.2f, %08X", what, n, nudges, t, o_id(cMe(), e)); return true; }
        if (!nudge && std::find(idles.begin(), idles.end(), e) == idles.end()) { note("%s: Sam does something else", what); return false; }
        // a nudge is taken within about 15 ms or not at all; one still standing when the move ends crashes the game, so take it back quickly
        if (wrote && n - wroteAt > 70) { if (rd32(mm + 0x508) == wrote && shape(first)) wr32(mm + 0x508, first); wrote = 0; continue; }
        bool nearEnd = false; if (shape(e)) for (u32 h : {rd32(e + 0x40) >> 16, rd32(e + 0x44) & 0xFFFF}) { float left = fromHalf(h) - t; if (left > -.05f && left < .3f) nearEnd = true; }
        if (nudge && !nearEnd && n > 40 + nudges * 220 && nudges < idles.size()) {
            u32 to = idles[nudges++]; if (to == first && nudges < idles.size()) to = idles[nudges++];
            if (shape(e) && shape(to) && wanted(to)) { wr32(mm + 0x508, to); wrote = to; wroteAt = n; }
        }
    }
    if (wrote && cValid() && rd32(mm + 0x508) == wrote && shape(first)) wr32(mm + 0x508, first);     // a left-over nudge crashed the game when the move ended (test 10)
    note("%s: did not begin in %u ms, %u nudges, now %08X at %.2f s", what, most, nudges, o_id(cMe(), rd32(mm + 0x508)), t); return false;
}
// an idle may be changed at any moment but the last stretch before the 8 s of our files
static bool goodClock(float t) { return (t > .1f && t < 7.3f) || t > 8.1f; }
static std::vector<u32> idleEntries() { std::vector<u32> v; for (auto &s : swaps) if (s.kind == Stand) v.push_back(s.entry); return v; }
struct Hold { u32 me = cMe(); float was = rdf(cMe() + 0xBC4); bool on = true; Hold() { u32 z = 0; wr32(me + 0xBC4, z); l_still = l_still + 1; } void end() { if (!on) return; on = false; l_still = l_still - 1; if (cValid() && cMe() == me && rdf(me + 0xBC4) == 0) { u32 v; memcpy(&v, &was, 4); wr32(me + 0xBC4, v); } } ~Hold() { end(); } };
static bool putDown() {
    if (!shoulder || !cDragging() || sh_put || sho.thrown || !cValid()) { note("put-down: no body on the shoulder"); return false; }
    // Sam is stopped the way the game forces walking, with a cap of 0, whichever pace is in use
    Hold hold;
    float t = 0; u32 id = playingNow(cMe(), t), idle = 0, began = GetTickCount(); for (auto &s : swaps) if (s.kind == Stand) idle = s.toRef;
    bool led = putRecord && idle && rd32(putRecord) == recordVt && rd32(putRecord + 0x1C) == PUTSAM, ok = false;
    note("put-down: asked, Sam plays %08X at %.2f s, cap %g", id, t, hold.was);
    if (!led) note("put-down: Sam's move is not loaded, the body goes down without him");
    // Sam's move sits in an idle's 8 s file: the game starts such a file on demand. One-shot files crashed it (00764273, tests 10, 13, 27, 28)
    for (int tries = 0; led && !ok && tries < 2 && shoulder && cValid() && GetTickCount() - began < 6000; Sleep(4)) {
        id = playingNow(cMe(), t); if (id != IDLE || !goodClock(t)) continue;
        idleBecomes(IDLE, PUTSAM, putRecord); ok = restart(idleEntries(), PUTSAM, 480, "put-down"); if (!ok) { idleBecomes(PUTSAM, IDLE, idle); tries++; }
    }
    id = playingNow(cMe(), t);
    if (!led) while (cValid() && shoulder && GetTickCount() - began < 600) Sleep(10);
    if (led && !ok) { note("put-down: gave up after %lu ms, Sam plays %08X at %.2f s", GetTickCount() - began, id, t); return false; }
    if (led) { note("put-down: began after %lu ms, clock %.2f", GetTickCount() - began, t); }
    if (!shoulder) return true;
    sho.lost = 0; sho.putWorst = 0; sh_putAt = GetTickCount(); sh_putSam = led; sh_put = true; float x0[3] = {}, x1[3] = {}; grab(cMe() + 0x94, x0, 12); began = GetTickCount(); Again again = {"put-down", PUT_FREE};
    while (GetTickCount() - began < 4000 && cValid()) {
        // a movement key still held would walk him out of the move: he is only let go when the body lies down
        if (!led || t >= PUT_FREE) hold.end();
        Sleep(8); id = playingNow(cMe(), t);
        if (led && id != PUTSAM) { note("put-down: Sam left the move for %08X", id); break; }
        if (led ? t >= 2.5f || again.back(t) : !shoulder) break;
        if (led && !shoulder && t < PUT_FREE - .1f) { note("put-down: the body was let go at %.2f s", t); break; }
    }
    grab(cMe() + 0x94, x1, 12); note("put-down: over after %.2f s, Sam moved %.2f m", (GetTickCount() - began) / 1000.f, std::sqrt((x1[0] - x0[0]) * (x1[0] - x0[0]) + (x1[1] - x0[1]) * (x1[1] - x0[1])) / 100);
    for (int i = 0; i < 60 && shoulder; i++) Sleep(10); sh_put = false; return true;
}
// Sam heaves the body forward. True = the carry is over; if his move does not start, the body flies at once, as before
static bool heave() {
    if (!shoulder || !cDragging() || sh_put || sh_heave || sho.thrown || !cValid()) return false;
    Hold hold; float t = 0; u32 id = playingNow(cMe(), t), idle = 0, began = GetTickCount(); for (auto &s : swaps) if (s.kind == Stand) idle = s.toRef;
    bool led = throwRecord && idle && rd32(throwRecord) == recordVt && rd32(throwRecord + 0x1C) == THROWSAM, ok = false; note("throw: asked, Sam plays %08X at %.2f s", id, t);
    // the idle keeps its 8 s length in the entry, so a try that is not taken never meets the end of the shorter move
    while (led && cValid() && shoulder && GetTickCount() - began < 1500) { id = playingNow(cMe(), t); if (id == IDLE && goodClock(t)) break; Sleep(4); }
    if (led && id == IDLE && cValid() && shoulder) { u32 at = GetTickCount(); idleBecomes(IDLE, THROWSAM, throwRecord); ok = restart(idleEntries(), THROWSAM, 480, "throw"); if (!ok) idleBecomes(THROWSAM, IDLE, idle); else note("throw: began %lu ms after the key, %lu after the change", GetTickCount() - began, GetTickCount() - at); }
    if (!ok) { sh_toss = 2.2f; note("throw: without Sam's move (%08X at %.2f s)", id, t); sh_throw = true; return false; }
    sho.lost = 0; sho.putWorst = 0; sh_toss = 2.2f; sh_heave = true; began = GetTickCount(); Again again = {"throw", THROW_FREE + .05f};
    while (cValid() && GetTickCount() - began < 4000) { id = playingNow(cMe(), t); if (id != THROWSAM) { note("throw: Sam left the move for %08X", id); break; } if (t >= THROW_END || again.back(t)) break; Sleep(5); }
    note("throw: over after %.2f s", (GetTickCount() - began) / 1000.f); for (int i = 0; i < 150 && shoulder; i++) Sleep(10); return true;
}
#include "quick.h"
static int carryOff() {
    u32 began = GetTickCount(); if (!carrying) return 0;
    if (cDragging() && shoulder) cPress();
    bool nudge = !swaps.empty(); u32 was = 0; std::vector<u32> idles = idleEntries(); float ct; if (nudge) { u32 pl = playingNow(cMe(), ct); nudge = pl == PUTSAM || pl == THROWSAM || pl == IDLE; } std::set<u32> own; for (auto &s : swaps) if (s.kind == Stand) { own.insert(s.id); if (!was) was = s.id; }
        setCap(false); int ok = putBack(); if (nudge) { std::vector<u32> same; for (u32 e : idles) if (own.count(o_id(cMe(), e))) same.push_back(e); restart(same, was, 900, "normal idle", true, &own); } note("=== carry OFF, %d of %u entries put back, %lu ms ===", ok, (u32)swaps.size(), GetTickCount() - began); swaps.clear(); carrying = false; return -ok;
}
static bool testAlone = false;                          // tests only: the moves without a body
static int carryOn() {
    u32 began = GetTickCount(); if (carrying) return 0;
    if (!cValid()) { note("=== Sam not found yet, wait a little ==="); return 0; }
    if (crouched(c_two)) { note("=== Sam is crouched, nothing done ==="); return 0; }
    if (armed(c_two)) { note("=== Sam has a weapon in his hand, nothing done ==="); return 0; }
    if (!cNear() && !cDragging() && !testAlone) return 0;
    struct Busy { Busy() { q_busy = carryBusy = true; } ~Busy() { q_busy = carryBusy = false; } } busy;     // he is kept standing from here on
    note("=== carry ON, player %d, doing %s ===", c_two + 1, samState(cSm()).c_str());
    std::map<u32, const Pair *> want; std::map<u32, int> hits; for (auto &k : PAIRS) { want[k.id] = &k; hits[k.id] = 0; }
    std::vector<Swap> found; Known had = known(); bool quick = false; std::vector<u32> all; bool other = false;
    { Locked l; other = o_known(found); if (!o_count) recordVt = 0;                       // the other player carries: the entries as they were
        if (!other && !had.entries.empty()) { u32 vt; quick = fitting(had.entries, vt).size() == had.entries.size() && vt == had.vt; if (!quick) note("known entries do not fit any more, searching"); } }
    if (other) quick = !had.records.empty(); c_quick = quick; if (!other) all = quick ? had.entries : scanValue(ENTRY_VT);
    { Locked l; if (!other) { other = o_known(found); if (!other) for (u32 e : all) { Swap s = {}; s.entry = e; s.id = rd32(e + 0x2C); if (!want.count(s.id) || !shape(e)) continue; s.ref = rd32(e + 0x34); s.time[0] = rd32(e + 0x40); s.time[1] = rd32(e + 0x44); found.push_back(s); } }
        std::vector<Swap> good; for (Swap s : found) { auto k = want.find(s.id); if (k == want.end() || !s.ref || (recordVt && rd32(s.ref) != recordVt) || rd32(s.ref + 0x1C) != s.id) continue; s.kind = k->second->kind; s.to = target(*k->second); recordVt = rd32(s.ref); good.push_back(s); hits[s.id]++; }
        found.swap(good); }
    // the pickup: Sam has to stand in one of his idles, then the lying body chooses the move that fits
    int way8 = -1; u32 began8 = 0; if (cNear() || cDragging()) {
        Hold still; float t = 0; u32 pl = 0, s0 = GetTickCount(); bool idle = false;
        while (cValid() && GetTickCount() - s0 < 1500) { pl = playingNow(cMe(), t); idle = false; for (auto &s : found) if (s.kind == Stand && s.id == pl) idle = true; if (idle) break; Sleep(5); }
        if (!idle) note("pickup: Sam does not stand still (%08X), the body goes up by itself", pl);
        else {
            findFloor(); sh_pickWay = -1; sh_pickAsk = true; lift(); s0 = GetTickCount(); while (shoulder && sh_pickWay < 0 && GetTickCount() - s0 < 900) Sleep(5); way8 = sh_pickWay;
            if (way8 < 0) { note("pickup: no body in hand after %lu ms", GetTickCount() - s0); if (!cDragging() && testWay == -2 && !testAlone) { shoulder = sh_pickAsk = false; return 0; } }      // the other player was quicker
            else { pl = playingNow(cMe(), t); note("pickup: %s, Sam's idle %08X at %.2f s", PICK_NAME[way8], pl, t); }
        }
    }
    std::string none; char b[12]; for (auto &h : hits) if (!h.second) { snprintf(b, sizeof b, " %08X", h.first); none += b; }
    note("%u entries %s, %u to change, none for:%s", (u32)(other ? found.size() : all.size()), other ? "shared with the other player" : quick ? "known" : "in the table", (u32)found.size(), none.c_str());
    struct Undo { ~Undo() { sh_pickAsk = false; } } undo;     // whatever happens, the body is not left waiting
    if (found.empty() || found.size() > 300) { note("move table not as expected: nothing changed"); return 0; }
    std::map<u32, u32> rec; for (auto &s : found) rec[s.to] = 0; rec[PUTSAM] = 0; rec[THROWSAM] = 0; const u32 PICKID = way8 >= 0 ? PICKUPS[way8].id : 0; if (PICKID) rec[PICKID] = 0;
    bool all9 = quick; if (quick) for (auto &r : rec) { auto k = had.records.find(r.first); if (k != had.records.end() && recordOk(k->second, recordVt, r.first)) r.second = k->second; else all9 = false; }
    if (quick && !all9) { note("known animations do not fit any more, searching"); for (auto &r : rec) r.second = 0; }
    c_quick = all9; if (!all9) for (u32 r : scanValue(recordVt)) if (rd32(r + 0x18) == 0x00F3D864) { auto k = rec.find(rd32(r + 0x1C)); u32 n = rd32(r + 4); if (k != rec.end() && !k->second && n >= 1 && n < 100000) k->second = r; }
    throwRecord = rec[THROWSAM]; if (!throwRecord) { rec.erase(THROWSAM); note("throw move not found in memory"); }
    putRecord = rec[PUTSAM]; if (!putRecord) { rec.erase(PUTSAM); note("put-down move not found in memory"); }
    if (PICKID && !rec[PICKID]) { rec.erase(PICKID); way8 = -1; note("pickup %08X not found in memory, the body goes up by itself", PICKID); }
    for (auto &r : rec) { if (!r.second) { note("carry animation %08X not found in memory: nothing changed", r.first); return 0; } }
    note("carry animations: %u found", (u32)rec.size()); const u32 ready = GetTickCount() - began;
    for (u32 s0 = GetTickCount(); cValid() && GetTickCount() - s0 < 1300; Sleep(4)) { float t; u32 pl = playingNow(cMe(), t); bool idle = false; for (auto &s : found) if (s.kind == Stand && s.id == pl) idle = true; if (!idle || goodClock(t)) break; }
    note("lift: %s, ready after %lu ms, changing the entries after %lu ms", c_quick ? "nothing searched" : "SEARCHED", (DWORD)ready, GetTickCount() - began);
    for (auto &s : found) { if (way8 >= 0 && s.kind == Stand) s.to = PICKID; s.toRef = rec[s.to]; }
    movesOn(found);
    carrying = !swaps.empty(); q_busy = false; if (carrying) { setCap(true); findFloor(); float ct;
        if (way8 >= 0) {
            Hold still; auto toIdle = [&] { idleBecomes(PICKID, IDLE, rec[IDLE]); }; sho.lost = 0; sho.putWorst = 0; began8 = GetTickCount(); float x0[3] = {}, x1[3] = {}; grab(cMe() + 0x94, x0, 12);
            if (restart(idleEntries(), PICKID, 480, "pickup")) {
                sh_pick = true; sh_pickAsk = false; u32 id; bool left = false; const float T = PICKUPS[way8].length; Again again = {"pickup", T * .6f};
                while (cValid() && shoulder && GetTickCount() - began8 < 6000) { id = playingNow(cMe(), ct); if (id != PICKID) { left = true; note("pickup: Sam left the move for %08X at %.2f s", id, ct); break; } if (ct >= T - .2f) break; if (again.back(ct)) { sho.since = GetTickCount() - 1500; sh_pick = false; break; } Sleep(5); }
                toIdle(); if (!left && cValid()) restart(idleEntries(), IDLE, 900, "carry idle after the pickup"); grab(cMe() + 0x94, x1, 12);
                note("pickup: over after %.2f s, Sam moved %.2f m, body furthest from its path %.2f m", (GetTickCount() - began8) / 1000.f, std::sqrt((x1[0] - x0[0]) * (x1[0] - x0[0]) + (x1[1] - x0[1]) * (x1[1] - x0[1])) / 100, sho.putWorst); sho.since = GetTickCount() - 1500; sh_pick = false;
            } else { toIdle(); sh_pickAsk = false; note("pickup: did not start, the body goes up by itself"); restart(idleEntries(), IDLE, 900, "carry idle"); }
            sh_throw = sh_putAsk = sh_heaveAsk = false;
        } else if (!shoulder) lift();
        if (way8 < 0 && playingNow(cMe(), ct) == IDLE) restart(idleEntries(), IDLE, 900, "carry idle"); } note("%u entries changed, %lu ms", (u32)swaps.size(), GetTickCount() - began);
    return (int)swaps.size();
}
// ---- what the keys and prompts ask (screen.h)
static bool carryLoaded() { return cfg.bodyCarry && cfg.bodyDrag && c_has && c_has == sam; }
static bool carryAbleFor(int p) { As as(p); return carryLoaded() && (o_hooked || !(carrying_[!p] || lifting(!p))) && manOf(p) && (p ? bodyNear2 || dragging2 : bodyNear || dragging) && !shoulder && !carrying && !carryBusy && !crouched(p) && !armed(p); }
static bool carryAble() { return !carryAsk_[0] && carryAbleFor(0); }
static bool carryAble2() { return !carryAsk_[1] && carryAbleFor(1); }
static bool lowOne() { return crouched(0); }
static bool carryStands() { if (!cValid()) return false; if (r_ok()) return r_size() < .1f; float t; return playingNow(cMe(), t) == IDLE; }
static void (*camFind)() = NULL;      // freecam.h
static DWORD WINAPI propsThread(LPVOID) {
    for (; !nameBase || !samValid(); Sleep(200)) {}
    Sleep(1500); if (!w_load()) return 0; limitsLoad(); w_ready = true; if (camFind) camFind();
    for (;; Sleep(20)) {
        limitsHook(); crouchTell(); if (!samValid()) { Sleep(200); continue; }
        static u32 at = 0; if (GetTickCount() - at < 250) continue; at = GetTickCount(); for (int p = 0; p < 2; p++) { runFind(p); crouchFind(p); }
    }
}
static void carryLoop();
static DWORD WINAPI carryThread2(LPVOID) { c_two = true; carryLoop(); return 0; }      // player 2
static DWORD WINAPI carryThread(LPVOID) {
    while (g_dir.empty()) Sleep(20);
    std::string wrong = loadCarry(g_dir + "uncut_carry.dat");
    while (!g_drawing) Sleep(100);
    samCrouched = lowOne; watchFaults(); if (!cfg.bodyDrag) return 0;
    logLine(("body carrying: " + (wrong.empty() ? std::string("uncut_carry.dat loaded") : "OFF, uncut_carry.dat " + wrong + ". Bodies can still be dragged")).c_str());
    CreateThread(NULL, 0, propsThread, NULL, 0, NULL); if (!carryData) return 0;
    knowStart(); hookTouch(); whoseHook(); moveFrame = whoseFrame;
    idFor = o_id; carryHas = carryLoaded; carryCan = carryAble; carryCan2 = carryAble2; carryStill = carryStands;
    CreateThread(NULL, 0, carryThread2, NULL, 0, NULL); carryLoop(); return 0;
}
static void carryLoop() {
    for (u32 held = GetTickCount(), mine = 0;; Sleep(10)) {
        bool end = false;
        if (carryAsk) { if (carryAbleFor(c_two)) try { carryOn(); } catch (...) { note("lift stopped: error"); } carryAsk = false; mine = cMe(); held = GetTickCount();
            if (!carrying && shoulder && cDragging()) { note("lift failed: the body is let go"); cPress(); } }
        if (!carrying) { sh_putAsk = sh_heaveAsk = sh_ended = false; continue; }
        pace();
        if (sh_heaveAsk) { sh_heaveAsk = false; end = heave(); }
        if (!end && sh_putAsk) { sh_putAsk = false; end = putDown(); }
        // the body is gone, or it is another Sam; a reload of the mod (F5) only loses him for a moment
        if ((shoulder && cDragging() && cMe() == mine) || sh_heave || sh_throw) held = GetTickCount();
        if (end || sh_ended || (cValid() && cMe() != mine) || GetTickCount() - held > 1500) { sh_ended = false; carryOff(); }
    }
}
