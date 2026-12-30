// A guard thrown forward (the normal or the far throw) breaks a closed wooden or glass door he hits. The game does the breaking: this is the call its
// own "smash the door with the human shield" move makes at the moment of the hit. Metal, locked, opened and broken doors stay as they are.
static const u32 DOOR_SMASH = 0x00536691;                // thiscall door (direction, place), ret 8
static const u32 DOOR_VTS[] = {0xF8805C, 0xF86B74};      // wood, glass
static const u32 D_FLAGS = 0x7C4, D_FRAME = 0x7CC, D_TYPE = 0x7D1, D_STATE = 0x7D2, D_MESH = 0x29C;
static CRITICAL_SECTION *b_lock() { static CRITICAL_SECTION c; static bool made = (InitializeCriticalSection(&c), true); (void)made; return &c; }
static std::vector<u32> b_doors;                         // under b_lock
struct Breaker { u32 man, me, at; float fc, fs; V3 from; bool told, kick; };
static Breaker b_now; static volatile bool b_on = false;
static bool b_code() {
    static const unsigned char C[] = {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x53, 0x56, 0x8B, 0x75, 0x08, 0x57, 0x8B, 0xD9, 0x80, 0xBB, 0xD1, 0x07, 0x00, 0x00, 0x00, 0x8D, 0x8B, 0x6C, 0x08, 0x00, 0x00};
    static int ok = -1; if (ok < 0) { unsigned char b[sizeof C]; ok = grab(DOOR_SMASH, b, sizeof b) && !memcmp(b, C, sizeof C); if (!ok) note("doors: different game code, they stay whole"); } return ok == 1;
}
static void b_find() {                                    // a search, so never on the game's thread
    if (!cfg.breakDoors || !b_code()) return; std::vector<u32> v; for (u32 vt : DOOR_VTS) for (u32 o : objects(vt)) if (!className(o).empty()) v.push_back(o);
    EnterCriticalSection(b_lock()); bool other = v.size() != b_doors.size(); b_doors.swap(v); u32 n = b_doors.size(); LeaveCriticalSection(b_lock()); if (other) note("doors: %u of wood or glass here", n);
}
static bool b_whole(u32 d) { u32 vt = rd32(d); int st = rd8(d + D_STATE), type = rd8(d + D_TYPE); return (vt == DOOR_VTS[0] || vt == DOOR_VTS[1]) && !(rd32(d + D_FLAGS) & 8) && rd32(d + D_FRAME) && st == 0 && (type == 0 || type == 2); }   // the game's own test (method +6BC), and closed
static V3 b_middle(u32 d) {                               // as the game's move asks for it; game's thread only
    u32 mesh = rd32(d + D_MESH), f = mesh ? rd32(rd32(mesh) + 0xC0) : 0; if (f < 0x401000 || f >= 0xF29000) return rdv(d + 0x94);
    float out[4] = {}; const float *r = ((const float *(__attribute__((thiscall)) *)(u32, float *))(uintptr_t)f)(mesh, out); return {r[0], r[1], r[2]};
}
static const char *b_shut(u32 d) {                        // doors the level wants shut. A lock does not count on wood: Sam can bash those in at any time himself
    const bool wood = rd32(d) == DOOR_VTS[0];
    for (const char *n : {"m_bLocked", "m_bUncrossable", "m_bUnlockedByDualEntry"}) { u32 at, bit; if (!i_flag(d, "Door", n, at, bit)) return "its settings are not known"; if (rd32(at) & bit && !(wood && !strcmp(n, "m_bLocked"))) return n; } return NULL;
}
static void b_smash(u32 d, V3 dir, u32 by) {
    V3 at = b_middle(d); typedef void(__attribute__((thiscall)) *User)(u32, u32); typedef void(__attribute__((thiscall)) *Smash)(u32, const V3 *, const V3 *);
    u32 user = rd32(rd32(d) + 0x6C0); bool known = user >= 0x401000 && user < 0xF29000;
    if (known) ((User)(uintptr_t)user)(d, by); ((Smash)(uintptr_t)DOOR_SMASH)(d, &dir, &at); if (known) ((User)(uintptr_t)user)(d, 0);
}
static void b_frame() {                                   // the game's thread, every picture
    if (!b_on) return; Breaker &b = b_now; u32 t = GetTickCount() - b.at;
    if (t > 3000 || rd32(b.me) != SAM_VT || !samValid() || rd32(b.man) != GUARD_VT) { b_on = false; return; }
    if (b.kick) { u32 rag = rd32(b.man + G_RAGDOLL); if (!rag || rd8(rag + R_MODE) != 3) return; }      // the foot lands when he goes limp; the animation alone would take him up to the door
    V3 man = rdv(b.man + 0x94), me = rdv(b.me + 0x94); if (t < 900 && std::hypot(man.x - b.from.x, man.y - b.from.y) < 25) return;      // still in Sam's hands
    std::vector<V3> pts; float fast = 0; for (u32 p : bodyParts(b.man)) { V3 v = rdv(p + P_LINEAR), c = rdv(p + P_CENTER); float ahead = v.x * b.fc + v.y * b.fs; if (ahead > .8f) fast = std::max(fast, ahead), pts.push_back({c.x * 100, c.y * 100, c.z * 100}); }
    V3 near_ = pts.empty() ? man : pts[0]; float early = std::min(fast * 4, 40.f);      // the way he makes in 0.04 s: a far throw is quick, the door must be open before he bounces off
    EnterCriticalSection(b_lock()); std::vector<u32> all = b_doors; LeaveCriticalSection(b_lock());
    for (u32 d : all) {
        V3 hinge = rdv(d + 0x94); if (std::hypot(hinge.x - near_.x, hinge.y - near_.y) > 350 || std::fabs(hinge.z - near_.z) > 300 || !b_whole(d)) continue;
        u32 frame = rd32(d + D_FRAME); float yaw = (rd32(frame + 0xA4) & 0xFFFF) * 6.2831853f / 65536, nx = std::cos(yaw), ny = std::sin(yaw); V3 c = b_middle(d);
        float side = (c.x - me.x) * nx + (c.y - me.y) * ny, into = b.fc * nx + b.fs * ny; if (side < 0) into = -into; if (into < .5f) continue;       // the throw must go at the door, not along it or away
        float half = std::hypot(c.x - hinge.x, c.y - hinge.y); if (half < 30 || half > 90) half = 55;
        auto hits = [&](const V3 &p, float reach) { float x = p.x - c.x, y = p.y - c.y; return std::fabs(x * nx + y * ny) < reach && std::fabs(y * nx - x * ny) < half + 15 && std::fabs(p.z - c.z) < 130; };
        const char *by = hits(man, 55) ? "his body" : NULL; for (auto &p : pts) if (!by && hits(p, 35 + early)) by = "a part of him";
        if (!by) continue; const char *why = b_shut(d); if (why) { if (!b.told) { b.told = true; note("doors: he hits a door that stays shut (%s)", why); } continue; }
        V3 dir = {b.fc, b.fs, 0}; b_on = false; u32 twin = 0; for (const char *n : {"m_pDoor", "m_pSecondDoor"}) { u32 o = w_object(frame, n); if (o && o != d) twin = o; }
        note("doors: %s hits a %s door after %.2f s, %.0f cm from its middle", by, rd8(d + D_TYPE) == 2 ? "glass" : "wooden", t / 1000.f, std::hypot(man.x - c.x, man.y - c.y));
        b_smash(d, dir, b.me); bool two = twin && b_whole(twin) && !b_shut(twin); if (two) b_smash(twin, dir, b.me);
        note("doors: broken %d%s", (rd32(d + D_FLAGS) & 8) || rd8(d + D_STATE + 1) > 4, two ? ", with its second wing" : ""); return;
    }
}
static void b_arm(u32 man, float fc, float fs, u32 me, bool kick = false) { b_on = false; if (!cfg.breakDoors || !man || !b_code()) return; b_now = {man, me, GetTickCount(), fc, fs, rdv(man + 0x94), false, kick}; MemoryBarrier(); doorFrame = b_frame; b_on = true; }
static bool b_kickable(u32 d) {                           // the door in front of him: known, closed, and one that breaks
    if (!cfg.breakDoors || !d || !b_code()) return false; EnterCriticalSection(b_lock()); bool known = std::find(b_doors.begin(), b_doors.end(), d) != b_doors.end(); LeaveCriticalSection(b_lock()); return known && b_whole(d) && !b_shut(d);
}
