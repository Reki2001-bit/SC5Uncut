// Holding the guard Sam interrogates out of a window. The museum has this move at one marked window (Kobin); the mod offers it at the others.
// While he holds somebody in front of a window, the game's places for hits in the open (BrutalizeEnemyState, its melee button) stand for the window move, so the
// game's own button plays it. At its start both men are slid to the place the game itself uses: 105.9 cm in front of the frame, 19.3 cm to the side, facing out.
// Outside, the throw button lets go of him: he goes limp and falls. Otherwise Sam pulls him in again by himself, as in the museum.
static volatile bool sp_held = false; static volatile int sp_wall[2] = {}; static void sp_ids(std::set<u32> &), sp_found(const std::vector<u32> &), sp_frame(); static bool sp_mine(u32);      // spec.h; sp_wall: 1 = beside a low wall, 2 = a high one
static std::vector<u32> h_scan(const std::set<u32> &want) {   // every place that holds one of these values, in one pass (scanMem looks for one value only)
    std::vector<u32> out; if (want.empty()) return out; ScanLock hold; static unsigned char some[8192]; memset(some, 0, sizeof some); for (u32 v : want) some[(v >> 2 & 0xFFFF) >> 3] |= 1 << (v >> 2 & 7);
    static u32 buf[0x10000]; MEMORY_BASIC_INFORMATION m, mine; int here; VirtualQuery(&here, &mine, sizeof mine); void *stackOf = NULL;
    for (uintptr_t a = 0x10000; VirtualQuery((void *)a, &m, sizeof m) == sizeof m;) {
        uintptr_t start = (uintptr_t)m.BaseAddress, end = start + m.RegionSize; if (end <= a) break; a = end;
        if (m.State == MEM_COMMIT && (m.Protect & PAGE_GUARD)) stackOf = m.AllocationBase; if (stackOf && m.AllocationBase == stackOf) continue; DWORD p = m.Protect & 0xFF;
        if (m.State != MEM_COMMIT || (p != PAGE_READWRITE && p != PAGE_WRITECOPY) || (m.Protect & (PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE)) || m.AllocationBase == (void *)g_self || m.AllocationBase == mine.AllocationBase) continue;
        for (uintptr_t at = start, left = m.RegionSize; left;) {       // counted down: an address past the top of memory would begin at 0 again
            size_t n = std::min<size_t>(sizeof buf, left); struct Next { uintptr_t &at, &left; size_t n; ~Next() { at += n; left -= n; } } next{at, left, n}; if (!grab((u32)at, buf, n)) continue;
            for (size_t i = 0; i < n / 4; i++) { u32 v = buf[i]; if ((some[(v >> 2 & 0xFFFF) >> 3] >> (v >> 2 & 7) & 1) && want.count(v)) out.push_back((u32)(at + i * 4)); }
        }
    }
    return out;
}
static bool h_place(u32 o, V3 &p) { if (!grab(o + 0x94, &p, 12)) return false; for (float f : {p.x, p.y, p.z}) if (!(std::fabs(f) < 1e6f)) return false; return std::fabs(p.x) + std::fabs(p.y) > 1; }
static bool h_thing(u32 o) { u32 v = peek(o); if (v < 0xF29000 || v >= 0x1300000) return false; return !className(o).empty(); }          // most objects of a level, Sam too, have no name that can be read
static const u32 W_SAM = 0x790D5F38, W_MAN = 0x2F55F935, W_OPEN[] = {0xE8590120, 0x44C3FE85, 0xACC60F0A, 0x896A00C6, 0x7CFBAE35, 0x4696A471};      // the last three are the guard's
// The same move begun straight, 45 degrees from the left and from the right, and the game's hits against a wall with the direction each begins in (MoveMgrNamed.bin).
// Two ways to get past the wall under the sill, which makes the game choose one of those: the melee key with the Force Throw patch on ("there is nothing here to hit him
// against"), or the mod's own key, for which the wall hits stand for the window move too. Those keep a distance between the two men (raw angle and cm), taken out meanwhile.
static const u32 W_PAIR[3][2] = {{W_SAM, W_MAN}, {0x31B49C00, 0x085C8A23}, {0xE77F6B03, 0x5226A648}};
static const struct { u32 sam, man; int way; u32 cm; } W_WALL[] = {
    {0xDA0C8674, 0xD0108F51, 0, 0x421E4EA9}, {0xA28216C6, 0xD66522BB, 1, 0x41D43B18}, {0x92CEB19E, 0xDACED442, 2, 0x42325384}, {0xF3D03B73, 0x5B3FDE43, 0, 0x4297313F}, {0x5144CF2C, 0xF62FC5FB, 1, 0x4299EE9A},
    {0x97216888, 0x8074085B, 2, 0x42985D3A}, {0x0E0B4D37, 0x5E809647, 0, 0x42EECD00}, {0xDC505E41, 0x08616BC3, 1, 0x42829C62}, {0xAD047386, 0xA76A8736, 2, 0}, {0x4398DB60, 0xFDD2FEBE, 0, 0x41CBF03D},
    {0x888A4FBC, 0x5C31C3D2, 1, 0}, {0x9A4E2F52, 0x48FEF34C, 2, 0}, {0x7C122D65, 0x017C805C, 0, 0x4278ABD3}, {0xCD753856, 0x742C2873, 1, 0x4278ABD3}, {0xD94282A7, 0xC66E74BB, 2, 0x4278ABD4}};
static const float W_AHEAD = 105.9f, W_SIDE = 19.3f; static const u32 W_OUT = 2000, W_IN = 5500, W_SLIDE = 900, W_SLID = 1250;      // the game lines them up itself first; the move toward the window begins after that
struct WinSlot { u32 at, id, ref, t[2]; bool man, wall; int way; u32 cm; };
// h_wide: the wall hits too. h_apart: where the distance stands, seen from the number (0 = not found)
static std::vector<WinSlot> h_slots, h_was, h_now; static WinSlot h_from[3][2]; static bool h_wide = false; static int h_apart = 0; static u32 h_vt = 0; static volatile bool h_can = false, h_held = false;
struct Pane { u32 o; V3 p; float yaw; }; static std::vector<Pane> h_panes;       // written and read under i_moves
// Over a low wall there is no window frame for Sam's left hand to hold on to: his left arm (bones 7 to 10) stays as it hangs at the start of the move. The loaded
// animation itself is changed for that ("AnD", format 0x107; one u32 for each bone and key: the three smaller parts, 10 bits each, going round from the largest) and put back after.
struct ArmKey { u32 at, was, now; }; struct ArmClip { u32 at, id; std::vector<ArmKey> keys; }; static std::vector<ArmClip> h_clips; static bool h_armOn = false; static u32 h_armTill[2] = {};
static void h_quat(u32 w, float *q) { int m = w >> 30; float s = 0; for (int k = 0; k < 3; k++) { float v = ((int)(w >> 10 * k & 1023) - 511) / 511.f * .70710678f; q[(m + 1 + k) & 3] = v; s += v * v; } q[m] = std::sqrt(std::max(0.f, 1 - s)); }
static u32 h_pack(const float *q) { int m = 0; for (int i = 1; i < 4; i++) if (std::fabs(q[i]) > std::fabs(q[m])) m = i; u32 w = (u32)m << 30; for (int k = 0; k < 3; k++) { int v = (int)std::lround(q[(m + 1 + k) & 3] * (q[m] < 0 ? -1 : 1) / .70710678f * 511) + 511; w |= (u32)std::min(1023, std::max(0, v)) << 10 * k; } return w; }
static float h_soft(float x) { x = std::min(1.f, std::max(0.f, x)); return x * x * (3 - 2 * x); }
static bool h_armClip(u32 at, u32 id) {
    if (peek(at) != 0x1A446E41 || peek(at + 4) != 0x107 || peek(at + 8) != id) return false; std::vector<u32> w(0x2000); u32 have = 0; while (have < w.size() && grab(at + have * 4, &w[have], 0x400)) have += 0x100;
    int bones = 0; for (u32 i = 5; i < 12; i++) bones += __builtin_popcount(w[i]); if ((w[5] & 0x7FF) != 0x7FF) return false;      // hips to left hand, all there: bone number = place
    for (u32 i = 0x20; i + 4 < have; i++) { if (w[i + 1] != 0x3E000008) continue; u32 st = w[i + 2] & 0xFFFF, n = w[i + 2] >> 16, rate = w[i + 3]; if (st % 4 || st < (u32)bones * 4 || st > (u32)bones * 4 + 64 || n < 60 || n > 2000 || rate < 5 || rate > 60 || i + 4 + n * st / 4 > have) continue;
        ArmClip c = {at, id, {}}; u32 still = (u32)(.4f * rate); for (u32 k = 0; k < n; k++) { float t = (float)k / rate, much = h_soft((t - 1) / .5f) * (1 - h_soft((t - 6) / .7f)); if (much <= 0) continue;
            for (u32 b = 7; b <= 10; b++) { u32 j = i + 4 + k * st / 4 + b; float x[4], y[4], l = 0, d = 0; h_quat(w[j], x); h_quat(w[i + 4 + still * st / 4 + b], y); for (int e = 0; e < 4; e++) d += x[e] * y[e]; for (int e = 0; e < 4; e++) { x[e] = x[e] * (1 - much) + y[e] * (d < 0 ? -much : much); l += x[e] * x[e]; } l = std::sqrt(l); if (l < .01f) continue; for (float &v : x) v /= l; c.keys.push_back({at + j * 4, w[j], h_pack(x)}); } }
        h_clips.push_back(c); return true; }
    return false;
}
static void h_arm(bool on) {                              // under i_moves
    if (on == h_armOn) return; h_armOn = on; u32 n = 0, all = 0; for (auto &c : h_clips) { if (peek(c.at) != 0x1A446E41 || peek(c.at + 8) != c.id) continue; for (auto &k : c.keys) { all++; if (peek(k.at) == (on ? k.was : k.now)) { wr32(k.at, on ? k.now : k.was); n++; } } }
    note("window: left arm %s, %u of %u keys", on ? "held still" : "as it was", n, all);
}
static bool h_armReady() { for (auto &c : h_clips) if (peek(c.at) == 0x1A446E41 && peek(c.at + 8) == c.id) return true; return false; }
static void h_armAgain() {                                // the game loads the animation only when it first needs it
    u32 t = GetTickCount(); h_arm(false); h_clips.clear(); for (u32 a : h_scan({W_PAIR[0][0], W_PAIR[1][0], W_PAIR[2][0]})) for (auto &x : W_PAIR) if (peek(a) == x[0]) h_armClip(a - 8, x[0]);
    note("window: searched for the arm again, %u animations, %lu ms", (u32)h_clips.size(), GetTickCount() - t); h_arm(true);
}
static bool h_ok(const WinSlot &s) { return rd32(s.at) == s.id && rd32(s.at + 4) == REF_VT && rd32(s.at + 8) == s.ref && recordOk(s.ref, h_vt, s.id); }
static void h_look() {
    u32 t = GetTickCount(), vt = 0; std::set<u32> want(W_OPEN, W_OPEN + 6); for (auto &x : W_PAIR) want.insert(x, x + 2); for (auto &x : W_WALL) { want.insert(x.sam); want.insert(x.man); } std::vector<WinSlot> v; WinSlot from[3][2] = {};
    h_arm(false); h_clips.clear(); sp_ids(want); std::vector<u32> hits = h_scan(want); sp_found(hits);
    for (u32 a : hits) {
        if (sp_mine(peek(a))) continue;
        if (peek(a - 8) == 0x1A446E41) { for (auto &x : W_PAIR) if (peek(a) == x[0]) h_armClip(a - 8, x[0]); continue; }
        if (rd32(a + 4) != REF_VT) continue; WinSlot s = {a, rd32(a), rd32(a + 8), {rd32(a + 0x14), rd32(a + 0x18)}, false, false, 0, 0}; bool own = false;
        if (!s.ref || !recordOk(s.ref, rd32(s.ref), s.id) || (vt && rd32(s.ref) != vt)) continue; vt = rd32(s.ref);
        for (int k = 0; k < 6; k++) if (s.id == W_PAIR[k / 2][k & 1]) { s.man = k & 1; from[k / 2][k & 1] = s; own = true; } if (own) continue;
        for (auto &x : W_WALL) if (s.id == x.sam || s.id == x.man) { s.man = s.id == x.man; s.wall = true; s.way = x.way; if (s.man) s.cm = x.cm; }
        for (int i = 3; i < 6; i++) s.man = s.man || s.id == W_OPEN[i]; v.push_back(s);
    }
    if (from[0][0].at) { u32 keys = 0; for (auto &c : h_clips) keys += c.keys.size(); note("window: %u animations for the arm, %u keys", (u32)h_clips.size(), keys); }
    h_slots = v; h_vt = vt; memcpy(h_from, from, sizeof from); h_can = v.size() && from[0][0].at && from[0][1].at; h_panes.clear(); u32 walls = 0; for (auto &s : v) walls += s.wall;
    if (v.size()) {                                       // the distance: the same place for every wall hit, or it is not that
        h_apart = 0; int most = 0; for (int k = -0x180; k <= 0x180; k += 4) { int n = 0; std::set<u32> kinds; for (auto &s : v) if (s.cm) { if (peek(s.at + k) == s.cm) { n++; kinds.insert(s.cm); } } if (kinds.size() > 2 && n > most) { most = n; h_apart = k; } }
        if (h_apart) for (auto &s : h_slots) if (s.wall && s.man) { u32 c = peek(s.at + h_apart); float f; memcpy(&f, &c, 4); s.cm = f > 1 && f < 200 ? c : 0; }      // another list of the game has the same hits with other distances
        note("window: the distance in wall hits is %s (%+d, %d places)", h_apart ? "found" : "NOT FOUND", h_apart, most);
    }
    if (h_can) { u32 cc = peek(peek(sam + 0x24) + 0x24), cls = 0; if (nameOf(peek(cc + 0x20)) == "Class") for (u32 a : h_scan({cc})) if (nameOf(peek(a - 4)) == "WindowFrameObject") { cls = a - 0x24; break; }
        if (cls) for (u32 a : h_scan({cls})) { V3 p; u32 o = a - 0x24; if (h_thing(o) && h_place(o, p)) h_panes.push_back({o, p, (rd32(o + 0xA4) & 0xFFFF) * 6.2831853f / 65536}); } }
    note("window: %u places (%u for walls), move %s, %u windows, searched in %lu ms", (u32)v.size(), walls, h_can ? "loaded" : "NOT IN THIS LEVEL", (u32)h_panes.size(), GetTickCount() - t);
}
static void h_back() {
    if (!h_held) return; int back = 0; for (size_t i = 0; i < h_now.size(); i++) { WinSlot &d = h_now[i], &s = h_was[i]; if (rd32(d.at) != d.id || rd32(d.at + 4) != REF_VT || rd32(d.at + 8) != d.ref) continue; wr32(d.at + 8, s.ref); wr32(d.at + 0x14, s.t[0]); wr32(d.at + 0x18, s.t[1]); if (d.cm && h_apart && peek(d.at + h_apart) == 0) wr32(d.at + h_apart, s.cm); wr32(d.at, s.id); count(d.ref, -1); back++; }
    note("window: %d of %u places put back", back, (u32)h_now.size()); h_was.clear(); h_now.clear(); h_held = h_wide = false;
}
static void h_hold(bool wide) {
    bool ok = h_ok(h_from[0][0]) && h_ok(h_from[0][1]); for (auto &s : h_slots) ok = ok && h_ok(s); if (!ok) { note("window: a place has changed, searching again"); h_look(); if (!h_can) return; }
    if (!recordVt) recordVt = h_vt;
    for (auto &s : h_slots) { if (s.wall && !wide) continue; int way = h_from[s.way][0].at && h_from[s.way][1].at && h_ok(h_from[s.way][0]) && h_ok(h_from[s.way][1]) ? s.way : 0; WinSlot n = h_from[way][s.man]; n.at = s.at; n.cm = s.cm; if (!count(n.ref, 1)) continue; wr32(n.at + 8, n.ref); wr32(n.at + 0x14, n.t[0]); wr32(n.at + 0x18, n.t[1]); if (n.cm && h_apart) wr32(n.at + h_apart, 0); wr32(n.at, n.id); h_was.push_back(s); h_now.push_back(n); }
    h_held = true; h_wide = wide; note("window: melee now holds him out (%u places%s)", (u32)h_now.size(), wide ? ", walls too" : "");
}
struct Goal { bool ok; V3 p; float yaw; u32 pane; };
static Goal h_near(u32 me) {                              // in front of a window, on its room side and facing it
    Goal g = {}; V3 s = rdv(me + 0x94); float best = 1e9f, face = (rd32(me + 0xA4) & 0xFFFF) * 6.2831853f / 65536;
    for (auto &w : h_panes) {
        float nx = std::cos(w.yaw), ny = std::sin(w.yaw), x = s.x - w.p.x, y = s.y - w.p.y, ahead = x * nx + y * ny, side = x * ny - y * nx;
        if (ahead < 40 || ahead > 190 || std::fabs(side) > 70 || std::fabs(s.z - w.p.z) > 60 || -(std::cos(face) * nx + std::sin(face) * ny) < .64f || ahead >= best) continue;
        best = ahead; g = {true, {w.p.x + nx * W_AHEAD - ny * W_SIDE, w.p.y + ny * W_AHEAD + nx * W_SIDE, s.z}, w.yaw + 3.1415927f, w.o};
    }
    return g;
}
// Beside a low wall the game itself lets the two lean over it: his standing poses "waitintercontact1u" (group Surface > Horizontal; 2u = Vertical, a high one).
// The game lines them up at such a wall for its own hits, at nearly the window's distance, so nothing needs to slide there.
static int h_beside(u32 me, int p) {
    static V3 at[2]; static int on[2]; static u32 last[2]; float t; u32 id = playingNow(me, t); V3 s = rdv(me + 0x94); bool low = id == 0x4D2A7C10 || id == 0x9DFDA8D4, high = id == 0xB0228354 || id == 0xEBC04FB2 || id == 0x7993D4FE;
    if (id != last[p]) { last[p] = id; if (low || high) note("window: %sbeside a %s wall, %.0f %.0f %.0f turned %u, pose %08X", p ? "player 2, " : "", low ? "LOW" : "high", s.x, s.y, s.z, (rd32(me + 0xA4) & 0xFFFF) * 360 / 65536, id); }
    if (low || high) { on[p] = low ? 1 : 2; at[p] = s; } else if (std::hypot(s.x - at[p].x, s.y - at[p].y) > 12) on[p] = 0; return on[p];
}
// The slide, on the game's own thread, a bit with every picture
struct Slide { volatile bool on; u32 me, man, at, last; Goal g; }; static Slide h_slide[2];
static void h_slideTo(u32 o, const Goal &g, float k) {
    V3 p = rdv(o + 0x94); wrf(o + 0x94, p.x + (g.p.x - p.x) * k); wrf(o + 0x98, p.y + (g.p.y - p.y) * k);
    u32 yaw = rd32(o + 0xA4); int d = (short)(unsigned short)((u32)(int)(g.yaw * 65536 / 6.2831853f) - yaw); wr32(o + 0xA4, yaw + (int)(d * k));
}
// A deadly fall, done the way the game's own level job TakeDamage does it (004D6616): two helpers fill in the damage, then the man's own method +5D4 takes it. Only on the game's thread.
// (Writing his health at +55C does nothing: that is a copy, the game writes the real one over it.)
static volatile u32 h_kill = 0; static volatile int h_killed = 0;      // 1 done, -1 the game code is not as expected
static bool h_hurt(u32 man, int much) {
    unsigned char b[0xB3]; if (!grab(0x4D6616, b, sizeof b)) return false; auto call = [&](u32 a) { u32 i = a - 0x4D6616, d; memcpy(&d, b + i + 1, 4); return b[i] == 0xE8 ? a + 5 + d : 0; };
    if (call(0x4D6672) != 0x59E385 || call(0x4D66A0) != 0x59E51E || memcmp(b + 0x6A, "\xB8\x50\x90\x40\x01", 5) || memcmp(b + 0xA1, "\xFF\x90\xD4\x05\x00\x00", 6)) return false;
    u32 room[32] = {}, what[11], full[64] = {}; u32 *made = ((u32 *(__cdecl *)(u32 *, int, u32, u32, u32, u32, u32, u32, u32, u32, u32))0x59E385)(room, much, 0, 0, 0, 0, 0, 0, 0, 4, 0); memcpy(what, made, sizeof what);
    ((u32 *(__cdecl *)(u32 *, u32 *, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32))0x59E51E)(full, what, man, 0, 0, 0x1409050, 0x1409050, 0x1409050, 0, 0, 0, 0);
    ((void (__thiscall *)(u32, u32 *, u32, u32))rd32(rd32(man) + 0x5D4))(man, full, 0, 1); return true;
}
static void h_frame() {
    sp_frame();
    if (u32 man = h_kill) { h_kill = 0; h_killed = rd32(man) == GUARD_VT && h_hurt(man, 10000) ? 1 : -1; }
    for (int p = 0; p < 2; p++) {
        Slide &s = h_slide[p]; if (!s.on) continue; u32 now = GetTickCount(), t = now - s.at; if (rd32(s.me) != SAM_VT || t > 2000) { s.on = false; continue; }
        if (t < W_SLIDE) { s.last = now; continue; } float left = t < W_SLID ? W_SLID - t + 1.f : 1.f, k = std::min(1.f, (now - s.last) / left); s.last = now; if (t >= W_SLID) k = 1;
        h_slideTo(s.me, s.g, k); if (s.man && rd32(s.man) == GUARD_VT) h_slideTo(s.man, s.g, k); if (t >= W_SLID) s.on = false;
    }
}
// Let go of outside: limp, with a push away from the wall, until he lies still
struct Fall { u32 man; float fx, fy; Who w; };
// Only the game itself can make a man limp who never was before: its release does, by an entry "RagdollPhys_Powered" (MoveMgrNamed.bin) of the guard's half that begins at 1.57 s
// (four half floats: begin, blend, end, blend). For a drop that beginning moves to the start of the release. Sam's hand would follow the neck for 1.47 s: that ends early too.
static const u32 LIMP_AT = 0x33203E4A, LIMP_END = 0x3800433C, LIMP_NOW = 0x332027AE, HAND_END = 0x00003DDE, HAND_NOW = 0x00002E66;
static std::vector<u32> h_limps, h_hands;
static void h_times() {
    std::vector<u32> l, h; for (u32 a : scanValue(LIMP_AT)) { bool ok = peek(a + 4) == LIMP_END; note("window: limp time at %08X: %08X %08X [%08X] %08X%s", a, peek(a - 8), peek(a - 4), peek(a), peek(a + 4), ok ? "" : ", another one"); if (ok) l.push_back(a); }
    for (auto &x : i_slots) if (!x.man) for (u32 a = x.at; a < x.at + 0x400; a += 4) if (peek(a) == HAND_END && peek(a - 4) == 0x34CD0000 && peek(a - 8) == 2 && peek(a - 12) == 0x3DDE0000) { h.push_back(a); break; }
    h_limps = l; h_hands = h; note("window: %u limp times, %u hand times%s", (u32)l.size(), (u32)h.size(), l.empty() ? ": A DROP WILL COME 1.6 s LATE" : "");
}
static int h_swap(std::vector<u32> &v, u32 from, u32 to) { int n = 0; for (u32 a : v) if (peek(a) == from) { wr32(a, to); n++; } return n; }
static DWORD WINAPI h_fall(LPVOID q) {
    Fall f = *(Fall *)q; delete (Fall *)q; const Who w = f.w; volatile u32 &held = w.two ? heldRag2 : heldRag; volatile long &refused = w.two ? ::refused2 : ::refused, &mode = w.two ? ::refusedMode2 : ::refusedMode;
    long before = refused; u32 t0 = GetTickCount(), rag = 0; std::vector<u32> parts;
    struct Times { bool on = true; Times() { EnterCriticalSection(i_moves()); int a = h_swap(h_limps, LIMP_AT, LIMP_NOW), b = h_swap(h_hands, HAND_END, HAND_NOW); note("window: %d limp and %d hand times moved to the start", a, b); }
        void back() { if (!on) return; on = false; h_swap(h_limps, LIMP_NOW, LIMP_AT); h_swap(h_hands, HAND_NOW, HAND_END); note("window: times put back"); LeaveCriticalSection(i_moves()); } ~Times() { back(); } } times;
    release("window", 0, w.two ? w.m : 0, true); bool told = false, went = false;
    for (; GetTickCount() - t0 < 2500; Sleep(4)) { if (!w.valid() || rd32(f.man) != GUARD_VT) return 0; std::string st = w.state(); if (st == "InterrogateDropState") went = true; if (!told && GetTickCount() - t0 > 300) { told = true; note("window: 0.3 s after the drop Sam is in %s%s", st.c_str(), went ? "" : ": THE GAME DID NOT LET GO"); if (!went) return 0; }
        rag = rd32(f.man + G_RAGDOLL); if (rag && rd8(rag + R_MODE) == 3 && !(parts = bodyParts(f.man)).empty()) break; }
    if (parts.empty()) { held = 0; note("window: he did not go limp, ragdoll %08X mode %d, physics %d", rag, rag ? rd8(rag + R_MODE) : -1, rd8(f.man + G_PHYSICS)); return 0; }
    held = rag; V3 from = rdv(parts[0] + P_CENTER), c = from; u32 on = GetTickCount(), n = 0, still = 0; float fast = 0; const char *why = "time is up"; bool gone = false; note("window: limp after %lu ms, deadly from %.1f m", on - t0, cfg.deadly);
    for (; (n = GetTickCount() - on) < 12000; Sleep(4)) {
        if (times.on && (!w.valid() || w.state() != "InterrogateDropState")) times.back();
        if (rd32(f.man) != GUARD_VT || rd32(f.man + G_RAGDOLL) != rag) { gone = true; why = "he is gone"; break; } std::vector<u32> now = bodyParts(f.man); if (now.empty()) { why = "no longer limp"; break; }
        if (n < 200) for (u32 b : now) { wrv(b + P_LINEAR, {f.fx * 2.5f, f.fy * 2.5f, 1.f}); wrv(b + P_ANGULAR, {0, 0, 0}); }
        c = rdv(now[0] + P_CENTER); V3 v = rdv(now[0] + P_LINEAR); fast = std::max(fast, -v.z); int walk = rd8(f.man + G_PHYSICS); if (refused != before && (walk == 1 || walk == 2)) wr8(f.man + G_PHYSICS, LIMP_PHYSICS);
        float left = rdf(f.man + G_REVERT), full = rdf(f.man + G_BLEND); if (left > 0 && full > 0 && full < 5) wrf(f.man + G_REVERT, full);
        if (n < 700 || len(v) > .4f) still = 0; else if (!still) still = n; else if (n - still > 700) { why = "he lies still"; break; }
        if (cfg.deadly > 0 && from.z - c.z >= cfg.deadly && fast > 2 && v.z > -1 && n > 400) { why = "he hit the ground"; break; }
    }
    float down = from.z - c.z; bool kill = !gone && cfg.deadly > 0 && down >= cfg.deadly && guardAlive(f.man);
    if (kill) { static CRITICAL_SECTION one; static bool made = (InitializeCriticalSection(&one), true); (void)made; EnterCriticalSection(&one); h_killed = 0; windowFrame = h_frame; MemoryBarrier(); h_kill = f.man; for (int i = 0; i < 250 && !h_killed; i++) Sleep(4);
        int did = h_killed; h_kill = 0; LeaveCriticalSection(&one); note("window: %.1f m, the game's own damage: %s, health %d", down, did > 0 ? "given" : did ? "DIFFERENT GAME CODE" : "NO PICTURE CAME", (int)rd32(f.man + G_HEALTH)); }
    if (held == rag) held = 0; note("window: fall over after %.1f s (%s): %.1f m down, %.1f m out, fastest %.1f m/s, %s", n / 1000.f, why, from.z - c.z, (c.x - from.x) * f.fx + (c.y - from.y) * f.fy, fast, gone ? "gone" : guardAlive(f.man) ? "ALIVE" : "dead");
    if (kill && !guardAlive(f.man)) return 0;
    if (!gone && refused != before && guardAlive(f.man)) setRagdoll(f.man, mode ? (int)mode : 2, 1); return 0;
}
struct WinRun { bool on = false, ours = false, dropped = false, let = false; u32 at = 0, man = 0, told = 0, asked = 0, arm = 0; Goal g = {}; };
static bool h_walks[2], h_wants[2], h_busy[2], h_asked[2];
static void h_step(WinRun &r, const Who &w, bool ok) {     // each player's thread, all the time
    if (h_armTill[w.two] && (int)(GetTickCount() - h_armTill[w.two]) > 0 && TryEnterCriticalSection(i_moves())) { h_armTill[w.two] = 0; if (!h_armTill[!w.two]) h_arm(false); LeaveCriticalSection(i_moves()); }
    const int p = w.two; std::string st = ok ? w.state() : ""; bool walk = st == "InterrogateWalkState", own = st == "UseInterrogationObjectState", play = own || (st == "BrutalizeEnemyState" && (r.on || (h_held && h_wants[p])));
    if (!r.on && !play) {
        if (!TryEnterCriticalSection(i_moves())) return; struct Out { ~Out() { LeaveCriticalSection(i_moves()); } } out;
        static u32 again = 0; if (walk && h_can && h_panes.empty() && again != sam && !h_held && !sp_held && !h_busy[0] && !h_busy[1] && !h_asked[0] && !h_asked[1]) { again = sam; h_look(); }      // no windows: the level may still have been loading
        int beside = walk && !r.dropped ? h_beside(w.me, p) : 0; sp_wall[p] = beside; Goal g = {}; if (walk && h_can && !r.dropped) { g = h_near(w.me); bool low = beside == 1; winWall[p] = !g.ok && low; if (!g.ok && low) g = {true, rdv(w.me + 0x94), 0, 0}; } h_walks[p] = walk || st == "BrutalizeEnemyState"; h_wants[p] = g.ok; h_busy[p] = false; r.g = g;
        bool want = (h_wants[0] || h_wants[1]) && (!h_walks[0] || h_wants[0]) && (!h_walks[1] || h_wants[1]);      // the places are shared: somebody hitting in the open must not lean out of nothing
        if (r.asked && GetTickCount() - r.asked > 1500) { r.asked = 0; h_asked[p] = winMelee[p] = false; note("window: THE GAME DID NOT BEGIN IT"); }
        if (r.asked && walk) { h_wants[p] = true; return; }      // pressed, the game will begin any moment
        if (r.asked) { r.asked = 0; h_asked[p] = winMelee[p] = false; }
        if (winAsk[p]) { winAsk[p] = false; if (want && !h_busy[0] && !h_busy[1] && !sp_held) { h_back(); h_hold(true); if (h_wide) { r.asked = GetTickCount(); if (!g.pane) { h_armTill[p] = (r.asked + 2500) | 1; h_arm(true); } else { h_armTill[p] = 0; if (!h_armTill[!p]) h_arm(false); } h_asked[p] = winMelee[p] = true; note("%swindow: the mod's key", p ? "player 2, " : ""); return; } } }
        if (h_held && !h_busy[0] && !h_busy[1] && !h_asked[0] && !h_asked[1]) h_back(); winState[p] = want && g.ok ? 1 : 0;      // melee stays the game's own; only the mod's key holds him out
        if (r.dropped && !walk) r = WinRun(); else if (r.dropped && !r.let) { r.let = true; note("window: his hands are empty, the game's release follows"); release("window", 0, w.two ? w.m : 0); }
        return;
    }
    if (play && !r.on) {
        Goal g = r.g; r = WinRun(); r.g = g; r.on = true; r.ours = !own; r.at = GetTickCount(); r.man = w.two ? flagged2 : flagged; winDrop[p] = false; h_busy[p] = true; winState[p] = 2; V3 s = rdv(w.me + 0x94);
        h_asked[p] = winMelee[p] = false; note("%swindow: begins (%s%s), guard %08X, Sam %.0f cm from his place", w.two ? "player 2, " : "", own ? "the game's own" : "ours", !own && !g.pane ? ", at a low wall" : "", r.man, g.ok ? std::hypot(s.x - g.p.x, s.y - g.p.y) : -1);
        if (r.ours && g.ok && g.pane) { Slide &q = h_slide[p]; q.on = false; q.me = w.me; q.man = r.man; q.at = q.last = r.at; q.g = g; MemoryBarrier(); windowFrame = h_frame; q.on = true; }
        return;
    }
    u32 n = GetTickCount() - r.at; V3 s = rdv(w.me + 0x94); if (h_armTill[p]) h_armTill[p] = (GetTickCount() + 700) | 1;      // a little longer than the move: it fades out
    if (!play) {
        float t; note("window: over after %.2f s, now in %s, move %08X%s", n / 1000.f, st.c_str(), ok ? playingNow(w.me, t) : 0, r.dropped ? ", he was dropped" : ""); bool d = r.dropped; r = WinRun(); r.dropped = d; winState[p] = 0; h_slide[p].on = false; h_busy[p] = false; return;
    }
    if (n >= r.told && n < 2600) { r.told = n < 1500 ? n + 100 : n + 500; V3 m = rdv(r.man + 0x94); float t; u32 id = playingNow(w.me, t); note("window: %.2f s, Sam %.0f cm from his place, turned %.0f, guard %.0f cm from Sam, move %08X at %.2f", n / 1000.f, r.g.ok ? std::hypot(s.x - r.g.p.x, s.y - r.g.p.y) : -1, (rd32(w.me + 0xA4) & 0xFFFF) * 360 / 65536.f, std::hypot(s.x - m.x, s.y - m.y), id, t); }
    if (r.ours && !r.g.pane && r.arm < 2 && n > (r.arm ? 600 : 150) && n < 1000) { if (h_armReady()) r.arm = 2; else if (TryEnterCriticalSection(i_moves())) { r.arm++; h_armAgain(); LeaveCriticalSection(i_moves()); } }
    if (r.dropped) return; bool out = n >= W_OUT && n < W_IN && r.man && rd32(r.man) == GUARD_VT; winState[p] = out ? 3 : 2; if (!out) { winDrop[p] = false; return; }
    if (winDrop[p]) {
        winDrop[p] = false; r.dropped = true; winState[p] = 4; float yaw = (rd32(w.me + 0xA4) & 0xFFFF) * 6.2831853f / 65536; note("window: dropped after %.2f s", n / 1000.f); satAdd(r.man);
        CloseHandle(CreateThread(NULL, 0, h_fall, new Fall{r.man, std::cos(yaw), std::sin(yaw), w}, 0, NULL));
    }
}
