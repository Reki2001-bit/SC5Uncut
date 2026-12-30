// The interrogation throw of the E3 2009 prototype. Retail lost the state but kept its animations. The game's own release (InterrogateDropState) is one
// synchronised move with a slot for Sam and one for the guard; for the length of one throw both slots point to a throw pair made to the release's length.
static const u32 DROP_SAM = 0x71943317, DROP_MAN = 0x10FBAA4D;
static std::string kind(u32 o) {                       // C++ class of an object, "" if it is none
    u32 vt = peek(o); if (vt < 0xF29000 || vt >= 0x1265000 || vt & 3) return "";
    u32 col = peek(vt - 4); if (col < 0xF29000 || col >= 0x1265000 || peek(col)) return "";
    u32 td = peek(col + 12); if (td < 0x1265000 || td >= 0x14A8000) return "";
    std::string t = rdstr(td + 8); return t.compare(0, 3, ".?A") ? "" : t.substr(4, t.find("@@") == std::string::npos ? std::string::npos : t.find("@@") - 4);
}
struct Fling { int way; const char *name; u32 sam, man; };
// the prototype's own animations; +S is the one of retail's leftovers that fits
static const Fling FLINGS[] = {{9, "backward (prototype)", 0x2EFCAE29, 0x6E4244C2}, {1, "forward", 0x320F68ED, 0x4570BC91}, {3, "right", 0x7C3299B7, 0xCF77B914}, {5, "back (retail)", 0x2EDABA00, 0x6E6450EB}, {7, "left", 0xB98C3167, 0x329BB11E}};
// The kick through a door: the first half of the game's "verbashkick", made to the release's length (carry/work/doorkick.py), then he goes limp as in every release.
static const Fling KICK = {KICK_WAY, "kick through the door", 0x23F81C54, 0xF80B1465}; static volatile bool i_kick = false; static const float KICK_SPEED = 7, KICK_UP = 1.5f;      // m/s
static const u32 HAND_KICK = 0x00003C66;                 // 1.1 s: when Sam's hand leaves the neck (the release: 1.47 s)
static int i_hands(bool kick);                           // window.h knows the places
// A guard Sam has let go sits on the floor. The game has its own grabs from the floor (Sam / guard, four sides, face up and face down).
static const u32 FLOOR_GRABS[] = {0xFB32E5C3, 0x86C7227D, 0xD94D7E43, 0x82057BC5, 0x30FDA5C4, 0xDD97218E, 0x86591300, 0x45B5D67F, 0x63241EF4, 0xBED4DFCD, 0x86EFA707, 0x27EE4D4F, 0x6EF07F0F, 0x0F2F5D0B, 0x404E3D7C, 0xE079922B};
static std::set<u32> i_sat;                              // guards Sam has let go in this level; under i_lock
static CRITICAL_SECTION *i_lock() { static CRITICAL_SECTION c; static bool made = (InitializeCriticalSection(&c), true); (void)made; return &c; }
static CRITICAL_SECTION *i_moves() { static CRITICAL_SECTION c; static bool made = (InitializeCriticalSection(&c), true); (void)made; return &c; }      // the game's one release move: one throw at a time
static void satAdd(u32 man) { EnterCriticalSection(i_lock()); i_sat.insert(man); LeaveCriticalSection(i_lock()); }
static bool satHas(u32 man) { EnterCriticalSection(i_lock()); bool r = i_sat.count(man) != 0; LeaveCriticalSection(i_lock()); return r; }
// One of the two players. two = player 2 in split screen
struct Who {
    bool two; u32 me, m;
    bool valid() const { return two ? secondSm() == m && g_secondSam == me && m : samValid() && sam == me; }
    std::string state() const { return samState(m); }
};
static Who whoIs(bool two) { return two ? Who{true, g_secondSam, secondSm()} : Who{false, sam, sm}; }
static bool i_flag(u32 o, const char *cls, const char *name, u32 &at, u32 &mask) {
    at = mask = 0; if (!w_ready || !o) return false; auto k = w_props.find(cls); if (k == w_props.end()) return false;
    for (auto &p : k->second) if (p.type == 'b' && lower(p.name) == lower(name)) { at = o + p.off; mask = p.mask; return true; }
    return false;
}
#include "doors.h"
// One press of V: write down what the game picks, and tell it that a guard who sits lies on the ground.
static void i_grab(const Who &w) {
    u32 man = w.two ? grabMan2 : grabMan, me = w.me, at = 0, bit = 0, t0 = GetTickCount(); if (!man || rd32(man) != GUARD_VT) return; float t;
    bool known = i_flag(man, "EAIPawn", "m_bInStayOnGround", at, bit), was = known && rd32(at) & bit, sat = satHas(man); float high = rdf(man + 0x278); bool mine = false;
    note("%sgrab: guard %08X, let go before %d, height %.0f, move %08X, ragdoll %d, physics %d, status %08X, on the ground %s", w.two ? "player 2, " : "", man, sat, high, playingNow(man, t), rd8(rd32(man + 0x29C) + 0x2C), rd8(man + 0x53), rd32(man + 0x680), !known ? "?" : was ? "yes" : "no");
    if (sat && high < 70 && known && !was) { wr32(at, rd32(at) | bit); mine = true; note("grab: he sits, the game is told so"); }
    std::string last; u32 a = 0, b = 0; int down = -1;
    for (; GetTickCount() - t0 < 6000 && w.valid(); Sleep(5)) {
        std::string s = w.state(); u32 x = playingNow(me, t), y = playingNow(man, t), sa, sb; int d = s == "PreInterrogateState" && i_flag(rd32(w.m + 0x30), "PreInterrogateState", "m_bOnGround", sa, sb) ? (rd32(sa) & sb) != 0 : -1;
        if (s != last || x != a || y != b || d != down) { note("grab: %.2f s, %s, Sam %08X, guard %08X, on the ground %d", (GetTickCount() - t0) / 1000.f, s.c_str(), x, y, d); last = s; a = x; b = y; down = d; }
        if (s == "InterrogateWalkState" || s == "InterrogateDropState" || !(w.two ? grabOn2 : grabOn)) break;
    }
    if (mine && rd32(man) == GUARD_VT) wr32(at, rd32(at) & ~bit);
}
struct Slot { u32 at, id, ref; bool man; };              // at = where the number stands; the reference (REF_VT, record) follows it
static std::vector<Slot> i_slots; static std::map<u32, u32> i_recs; static u32 i_vt = 0;
static bool slotOk(const Slot &s, u32 id, u32 ref) { return rd32(s.at) == id && rd32(s.at + 4) == REF_VT && rd32(s.at + 8) == ref; }
static void i_look() {
    u32 t = GetTickCount(); std::vector<Slot> v; u32 vt = 0; int loose = 0;
    for (u32 id : {DROP_SAM, DROP_MAN}) for (u32 a : scanValue(id)) {
        if (rd32(a + 4) != REF_VT) continue; u32 r = rd32(a + 8);
        note("throw: slot %08X at %08X, entry %08X %s, second %08X, record %08X (%08X, used %u, number %08X), times %08X %08X", id, a, a - 0x2C, kind(a - 0x2C).c_str(), rd32(a - 0x14), r, rd32(r), rd32(r + 4), rd32(r + 0x1C), rd32(a + 0x14), rd32(a + 0x18));
        if (!r || !recordOk(r, rd32(r), id) || (vt && rd32(r) != vt)) { loose++; continue; }
        vt = rd32(r); v.push_back({a, id, r, id == DROP_MAN});
    }
    std::map<u32, u32> recs = recordsOf(vt); int have = 0, low = 0; for (u32 id : FLOOR_GRABS) low += recs.count(id) != 0; note("floor grab: %d of 16 animations loaded", low); bool sam1 = false, man1 = false;
    for (auto &f : FLINGS) have += (recs.count(f.sam) != 0) + (recs.count(f.man) != 0); for (auto &s : v) (s.man ? man1 : sam1) = true;
    i_slots = v; i_recs = recs; i_vt = vt; interCan = have == 10 && sam1 && man1; i_kick = interCan && recs.count(KICK.sam) && recs.count(KICK.man);
    note("throw: %u slots (%d without a loaded animation), %d of 10 throw animations, searched in %lu ms: %s", (u32)v.size(), loose, have, GetTickCount() - t, interCan ? "ready" : "NOT POSSIBLE, only the normal release"); note("kick through a door: %s", i_kick ? "ready" : "ITS ANIMATIONS ARE NOT THERE");
}
// The far throw: the moment the game itself lets him go limp (about 1.6 s into its release) he gets a push, and he stays limp for a while.
// The other throws: no push, he only stays limp longer, so he can fall down stairs.
static const float THROW_LIMP = 5;                         // seconds, every throw while interrogating
struct Fly { u32 man; float fc, fs; Who w; int way; };
static DWORD WINAPI i_fly(LPVOID p) {
    Fly f = *(Fly *)p; delete (Fly *)p; const Who w = f.w; u32 t0 = GetTickCount(), me = w.me, rag = 0; volatile bool &isFar = w.two ? interFar2 : interFar, &holds = w.two ? dragging2 : dragging; volatile u32 &held = w.two ? heldRag2 : heldRag;
    volatile long &refused = w.two ? ::refused2 : ::refused, &refusedMode = w.two ? ::refusedMode2 : ::refusedMode; Drag &drag = w.two ? ::drag2 : ::drag; std::vector<u32> parts;      // his ragdoll may only be made when he first goes limp
    for (; GetTickCount() - t0 < 3000; Sleep(4)) { if (!w.valid() || rd32(f.man) != GUARD_VT) return 0; rag = rd32(f.man + G_RAGDOLL); if (rag && rd8(rag + R_MODE) == 3 && !(parts = bodyParts(f.man)).empty()) break; }
    const bool kick = f.way == KICK_WAY, far_ = kick || (f.way == 1 && isFar); const float speed = kick ? KICK_SPEED : cfg.farThrow, rise = kick ? KICK_UP : far_ ? cfg.farUp : f.way == 1 ? cfg.fwdUp : 0, ahead = f.way == 1 ? cfg.fwdAhead / 100 : 1; const bool plain = !far_ && f.way == 1; if (f.way == 1) isFar = false; const float limpFor = THROW_LIMP; const char *what = kick ? "door kick" : far_ ? "far throw" : f.way == 1 ? "forward throw" : f.way == 3 ? "right throw" : f.way == 7 ? "left throw" : "backward throw";
    if (parts.empty()) { note("%s: he did not go limp, ragdoll %08X mode %d, %u parts, physics %d", what, rag, rag ? rd8(rag + R_MODE) : -1, (u32)bodyParts(f.man).size(), rd8(f.man + G_PHYSICS)); return 0; } if (holds) return 0;
    long before = refused; held = rag; u32 on = GetTickCount(), n = 0; V3 from = rdv(parts[0] + P_CENTER); float top = from.z; bool slowed = false; int physics = rd8(f.man + G_PHYSICS); const char *why = "time is up"; bool gone = false;
    note("%s: limp after %.2f s, hips %.2f m from the floor of the throw, physics %d, push %.1f m/s ahead, %.1f up, for %.1f s", what, (on - t0) / 1000.f, from.z - rdf(me + 0x9C) / 100 + .9f, physics, far_ ? speed : 0.f, rise, limpFor); if (plain) note("forward throw: speed ahead %.0f percent", cfg.fwdAhead);
    for (; (n = GetTickCount() - on) < limpFor * 1000; Sleep(4)) {
        if (!w.valid() || rd32(f.man) != GUARD_VT || rd32(f.man + G_RAGDOLL) != rag) { gone = true; why = "he is gone"; break; }
        if (holds) { if (drag.owner == f.man && refused != before && !drag.landedMode) drag.landedMode = refusedMode ? (int)refusedMode : 2; note("%s: Sam took a body after %.1f s", what, n / 1000.f); return 0; }
        if (!guardAlive(f.man)) { why = "he died"; break; } if (w.state() == "PreInterrogateState") { why = "Sam grabs someone"; break; }
        std::vector<u32> now = bodyParts(f.man); if (now.empty()) { why = "no longer limp"; break; }
        if (far_ && n < 120) for (u32 b : now) { wrv(b + P_LINEAR, {f.fc * speed, f.fs * speed, rise}); wrv(b + P_ANGULAR, {0, 0, 0}); }
        else if (plain && n < 120) { for (u32 b : now) { V3 v = rdv(b + P_LINEAR); bool set = !slowed; if (set) v.x *= ahead, v.y *= ahead; if (rise > 0 && v.z < rise) v.z = rise, set = true; if (set) wrv(b + P_LINEAR, v); } slowed = true; }
        V3 c = rdv(now[0] + P_CENTER); top = std::max(top, c.z); int walk = rd8(f.man + G_PHYSICS); if (refused != before && (walk == 1 || walk == 2)) wr8(f.man + G_PHYSICS, LIMP_PHYSICS);
        float left = rdf(f.man + G_REVERT), full = rdf(f.man + G_BLEND); if (left > 0 && full > 0 && full < 5) wrf(f.man + G_REVERT, full);      // the timer for getting up
    }
    if (held == rag) held = 0; if (gone) { note("%s: %s", what, why); return 0; }
    V3 c = rdv(parts[0] + P_CENTER), d = sub(c, from); note("%s: over after %.1f s (%s), %.1f m ahead, %.1f right, %+.1f m high, at most %+.1f; the game wanted him back %ld times", what, n / 1000.f, why, d.x * f.fc + d.y * f.fs, d.y * f.fc - d.x * f.fs, d.z, top - from.z, refused - before);
    if (refused != before && guardAlive(f.man)) setRagdoll(f.man, refusedMode ? (int)refusedMode : 2, 1);
    return 0;
}
static float sp_doorAt(int p);
static void i_throw(int way, const Who &w) {
    if (!TryEnterCriticalSection(i_moves())) { note("throw: the other player is throwing"); return; }
    struct Out { ~Out() { LeaveCriticalSection(i_moves()); } } out;
    const Fling *f = &FLINGS[0]; for (auto &x : FLINGS) if (x.way == way) f = &x; const bool kick = way == KICK_WAY; if (kick) { if (!i_kick) { note("kick: its animations are not there"); return; } f = &KICK; }
    u32 a = i_recs[f->sam], b = i_recs[f->man]; bool ok = recordOk(a, i_vt, f->sam) && recordOk(b, i_vt, f->man);
    for (auto &s : i_slots) ok = ok && slotOk(s, s.id, s.ref) && recordOk(s.ref, i_vt, s.id);
    if (!ok) { note("throw: a place has changed, searching again"); i_look(); if (!interCan || (kick && !i_kick)) return; a = i_recs[f->sam]; b = i_recs[f->man]; }
    if (w.state() != "InterrogateWalkState") { note("throw: Sam is in %s", w.state().c_str()); return; }
    if (!recordVt) recordVt = i_vt; u32 me = w.me; std::vector<Slot> done;
    for (auto &s : i_slots) { u32 to = s.man ? b : a, id = s.man ? f->man : f->sam; if (!count(to, 1)) continue; wr32(s.at + 8, to); wr32(s.at, id); done.push_back({s.at, id, to, s.man}); }
    float p[3] = {}, q[3] = {}; grab(me + 0x94, p, 12); float face = (rd32(me + 0xA4) & 0xFFFF) * 6.2831853f / 65536, fc = std::cos(face), fs = std::sin(face); u32 man = w.two ? flagged2 : flagged; if (man) grab(man + 0x94, q, 12);
    note("%sthrow %s: %u slots changed, guard %08X, %.2f m from Sam", w.two ? "player 2, " : "", f->name, (u32)done.size(), man, man ? std::hypot(p[0] - q[0], p[1] - q[1]) / 100 : -1);
    if (man) satAdd(man); if (man) CloseHandle(CreateThread(NULL, 0, i_fly, new Fly{man, fc, fs, w, way}, 0, NULL)); if (way == 1 || kick) b_arm(man, fc, fs, me, kick); if (kick) note("kick: %d hand times moved, door %.0f cm away", i_hands(true), sp_doorAt(w.two)); release("throw", 0, w.two ? w.m : 0);
    u32 t = GetTickCount(), n = 0, told = 0; bool dropped = false; std::string last;
    for (; (n = GetTickCount() - t) < 7000; Sleep(10)) {       // the originals go back once Sam is through with it
        if (!w.valid()) break; std::string s = w.state();
        if (s != last) { note("throw: %.2f s, Sam is in %s", n / 1000.f, s.c_str()); last = s; }
        if (s == "InterrogateDropState") dropped = true; else if (n > 600 && s != "InterrogateWalkState") break; else if (!dropped && n > 1500) break;
        if (n / 500 > told && man && rd32(man) == GUARD_VT) { told = n / 500; float z[3] = {}, w[3] = {}; if (grab(me + 0x94, z, 12) && grab(man + 0x94, w, 12)) note("throw: %.1f s, Sam moved %.2f m, guard %.2f m (%+.2f ahead, %+.2f right of Sam's first direction), height %+.2f m, ragdoll %d", n / 1000.f, std::hypot(z[0] - p[0], z[1] - p[1]) / 100, std::hypot(w[0] - q[0], w[1] - q[1]) / 100, ((w[0] - q[0]) * fc + (w[1] - q[1]) * fs) / 100, ((w[1] - q[1]) * fc - (w[0] - q[0]) * fs) / 100, (w[2] - q[2]) / 100, rd8(rd32(man + 0x29C) + 0x2C)); }
    }
    if (kick) i_hands(false); int back = 0; for (size_t i = 0; i < done.size(); i++) { Slot &d = done[i]; if (!slotOk(d, d.id, d.ref)) continue; for (auto &s : i_slots) if (s.at == d.at) { wr32(d.at + 8, s.ref); wr32(d.at, s.id); count(d.ref, -1); back++; } }
    note("throw: over after %.2f s%s, %d of %u slots put back", n / 1000.f, dropped ? "" : ", THE RELEASE DID NOT START", back, (u32)done.size());
}
#include "window.h"
#include "spec.h"
static int i_hands(bool kick) { return kick ? h_swap(h_hands, HAND_END, HAND_KICK) : h_swap(h_hands, HAND_KICK, HAND_END); }
static void lookNow(bool fresh) { EnterCriticalSection(i_moves()); i_look(); h_times(); if (fresh && !h_busy[0] && !h_busy[1]) h_back(); if (!h_held && !sp_held) h_look(); LeaveCriticalSection(i_moves()); }
static void interRun(bool two) {
    u32 who = 0, at = 0, seen = two ? grabAt2 : grabAt, of = 0; bool walked = false; volatile int &wish = two ? interAsk2 : interAsk; WinRun win; SpRun spec; std::string was;
    if (!two) seen = 0;
    for (;; Sleep(15)) {
        Who w = whoIs(two); bool ok = w.valid(); u32 began = two ? grabAt2 : grabAt, man = two ? flagged2 : flagged;
        if (!two && ok && of != sam) { of = sam; EnterCriticalSection(i_lock()); i_sat.clear(); LeaveCriticalSection(i_lock()); }
        if (ok && (two ? grabOn2 : grabOn) && began != seen) { seen = began; try { i_grab(w); } catch (...) { note("grab: error"); } }
        if (ok && man && w.state() == "InterrogateDropState") satAdd(man);
        { std::string st = ok ? w.state() : ""; if (st != was) { if (was == "BrutalizeEnemyState" || was == "UseInterrogationObjectState") note("player %d: after the hit -> %s", two ? 2 : 1, st.c_str()); was = st; } }
        try { sp_step(spec, w, ok); } catch (...) { note("special: error"); }
        try { h_step(win, w, ok); } catch (...) { note("window: error"); }
        if (ok && who != w.me && w.state() == "HumanShieldMovementState") { who = w.me; lookNow(true); at = GetTickCount(); }      // a shield taken before anybody was interrogated
        int way = wish; if (!ok || w.state() != "InterrogateWalkState") { wish = 0; walked = false; if (!ok && two) Sleep(100); continue; }
        if (who != w.me || GetTickCount() - at > 60000) { bool fresh = who != w.me; who = w.me; lookNow(fresh); at = GetTickCount(); }      // once per level, then once a minute at most
        if (!walked) { walked = true; b_find(); }                       // once per grab: parts of a level come and go
        if (way) { wish = 0; if (interCan) try { i_throw(way, w); } catch (...) { note("throw stopped: error"); } }
    }
}
static DWORD WINAPI interThread(LPVOID) { interRun(false); return 0; }
static DWORD WINAPI interThread2(LPVOID) { interRun(true); return 0; }
