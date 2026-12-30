// While Sam interrogates somebody: from the hold into the human shield (the game does it in two co-op scenes), and special moves at a wall or a low wall.
// Both are played by the game's own hit (BrutalizeEnemyState): for the length of one hit its places stand for another pair of animations, as for the window (window.h).
// All these animations begin and end in the hold and are in the shared bundle, so they work in every level.
struct SpWay { u32 sam, man, g[3], w[3]; };              // guard and wall, seen from Sam at the moment of contact: angle, cm, heading (raw floats, MoveMgrNamed.bin)
struct SpMove { const char *name; int kind; u32 time; SpWay way[3]; int apart; };      // kind: 0 wall, 1 low wall, 2 door; apart: cm between the two men 2 s into it (worked out from the animations)
         // straight, 45 degrees from the left, from the right; no number = the straight one
static const SpMove SP[] = {
    {"kick", 0, 0x40066000, {{0x23281005, 0xF8DB1834, {0x43A774B1, 0x426542C0, 0}, {0x43AABB4B, 0x42BFF9FD, 0x43340008}}, {}, {}}, 57},
    {"face punch", 0, 0x40022000, {{0xE7408B3F, 0x93ECB386, {0x43A0A7C1, 0x4278FF3C, 0}, {0x43AA1B66, 0x42C2F9F3, 0x43340001}}, {0x2340DFC7, 0x2AAEB62D, {0x43A25909, 0x4279C38C, 0}, {0x43957A9D, 0x42B9858D, 0x43070174}},
        {0x6AEE6BF5, 0x1E2E63D8, {0x43A2BE08, 0x4277CC3F, 0}, {0x41A5028B, 0x42C202AE, 0x43610006}}}, 60},
    {"wall slam", 0, 0x401DE000, {{0x49E56027, 0xD388987A, {0x41A60436, 0x4278ABD3, 0}, {0x419383A5, 0x42BD18F2, 0x43340005}}, {0x1B839068, 0xDCC242E8, {0x41A60145, 0x4278ABD3, 0}, {0x43A92379, 0x42BE39A7, 0x43070F7D}},
        {0xAB25527B, 0x9BFDBB19, {0x41A60C7A, 0x4278ABD4, 0}, {0x42714094, 0x42B0BA72, 0x43610E15}}}, 62},
    {"pillar", 0, 0x40756000, {{0x4E720CC2, 0x272E1BDD, {0x43B3FD35, 0x421FCEFC, 0}, {0x3F163E58, 0x4270D207, 0x433405A5}}, {0x11D5A472, 0x6251763E, {0x43B3FF43, 0x421FCEFC, 0x43B3FFED}, {0x43A16C1F, 0x426BC985, 0x4307016D}},
        {0xB5059CC5, 0x475E5021, {0x43B3FDED, 0x421FCEFB, 0}, {0x421BE052, 0x42621C92, 0x4361043D}}}, 0},
    {"knee slam", 0, 0x4059A000, {{0xEE45BAE7, 0x9BB9094A, {0, 0, 0}, {0x43B2AA33, 0x42AD5122, 0x4331245B}}, {}, {}}, 0},
    {"door", 2, 0x3FA66000, {{0xDC76D759, 0x040E63CD, {0x433980F2, 0x3740E3A4, 0x3BA2C600}, {0x40DE94FC, 0x42A3D1B3, 0x43340008}}, {0xEEB10E95, 0xCC35DB0D, {0, 0, 0x43B3FDE7}, {0x43A3B525, 0x42A23928, 0x430705A1}},
        {0xAEEFCD23, 0x82299608, {0x43870000, 0x35000000, 0x43B3FFED}, {0x423D59D0, 0x429B1328, 0x43610871}}}, 0},
    {"table", 1, 0x40088000, {{0x007AE821, 0x0FFA9EA3, {0, 0, 0}, {0x41A0A506, 0x42529B50, 0x4333FFD5}}, {0xA69DDD9C, 0x9B188B6F, {0, 0, 0}, {0x43AB970F, 0x42583313, 0x4306FF98}},
        {0xFECADE77, 0x8C101412, {0x43736F5A, 0x350F1BBD, 0x43B3FFED}, {0x426CEE45, 0x423B9FB0, 0x4360FF98}}}, 0},
    {"pool table", 1, 0x40200000, {{0x9714D432, 0x4400857F, {0, 0, 0}, {0x41A0A285, 0x4252A133, 0x43340006}}, {0xF6D15519, 0xCDAB5F06, {0x41C9857F, 0x41F8E054, 0x43B3FFFE}, {0x43AB99A7, 0x4258329B, 0x4307001E}},
        {0x5005C100, 0x6F624EEC, {0x41C9851C, 0x41F8E053, 0}, {0x426CF94D, 0x423B92B7, 0x4361001E}}}, 0},
    {"mixing desk", 1, 0x400EE000, {{0xBD3FB1B9, 0x7FE0921B, {0, 0, 0}, {0x43AAD1E4, 0x4284931E, 0x4333FDA3}}, {0xCB79B903, 0xACB306BF, {0, 0, 0}, {0x43975F24, 0x427A0432, 0x4306FFE2}}, {0x8987AC5E, 0xC81624E1, {0, 0, 0x38778000}, {0x419F8278, 0x42820743, 0x4360FFE2}}}, 0},
    {"piano", 1, 0x402AA000, {{0x969043FD, 0x8BD43642, {0x439F39F7, 0x4194598E, 0}, {0x43B2D76A, 0x42798AB1, 0x43340008}}, {0xEBA55B7E, 0x4425D951, {0x439F39F0, 0x4194598E, 0}, {0x439FD689, 0x4272D815, 0x43070008}},
        {0x90CCB2BC, 0xFD3E4307, {0x439F39E7, 0x4194598D, 0}, {0x42108D9D, 0x426C3030, 0x43610008}}}, 0}};
static const int SPN = sizeof SP / sizeof *SP;
static const u32 SH_PAIR[2][2] = {{0x08057FFF, 0x0D6F7A95}, {0x08CF5DE8, 0x0DA55882}};      // into the shield, and the same backwards (made by work/reverse.py, only there when it is in the bundles)
static const u32 SH_T[2] = {0x40AA0000, 0x30444033};      // into the shield, 2.33 s: length and blends as the game keeps them (half floats)
// Where the wall is in the game's own wall hits. It has no number, so it is found by its place: angle, cm, heading, time, which way
static const struct { u32 a, cm, h, time; int way; } SP_WALLS[] = {
    {0x400133B4, 0x42A96E9A, 0x43340000, 0x3FCCC000, 0}, {0x40013468, 0x42A96EA9, 0x43340000, 0x3FCCC000, 0}, {0x4000ECDD, 0x42A9713A, 0x4333FFBB, 0x3FCCC000, 0}, {0x43A118AD, 0x42A6FF26, 0x4306FFFE, 0x3FCCC000, 1}, {0x43A118B1, 0x42A6FF1D, 0x4306FFFE, 0x3FCCC000, 1},
    {0x43A118B2, 0x42A6FF3C, 0x4306FFFF, 0x3FCCC000, 1}, {0x4229D140, 0x42A17F65, 0x43610001, 0x3FCCC000, 2}, {0x4229D162, 0x42A17F6F, 0x43610001, 0x3FCCC000, 2}, {0x43AE9C08, 0x42BDFD8F, 0x4334000C, 0x40112000, 0}, {0x439A5207, 0x42B80ADD, 0x4307000C, 0x40112000, 1},
    {0x439A5207, 0x42B80ADC, 0x4307000C, 0x40112000, 1}, {0x41ED7FF7, 0x42B9228C, 0x4361000C, 0x40112000, 2}, {0x41ED7FF7, 0x42B9228B, 0x4361000C, 0x40112000, 2}, {0x43B3F091, 0x42CFADFE, 0x43340008, 0x40878000, 0}, {0x439F8773, 0x42CB1060, 0x43070008, 0x40878000, 1},
    {0x4223979E, 0x42C95A0C, 0x43610008, 0x40878000, 2}, {0x41543D8C, 0x42DD4AC5, 0x43340007, 0x40378000, 0}, {0x41543D6A, 0x42DD4ACC, 0x43340007, 0x40378000, 0}, {0x43A68CE7, 0x42D8E06E, 0x43070006, 0x40378000, 1}, {0x43A68CE9, 0x42D8E07B, 0x43070006, 0x40378000, 1},
    {0x42598D11, 0x42D225CE, 0x43610006, 0x40378000, 2}, {0x42598D15, 0x42D225DA, 0x43610006, 0x40378000, 2}, {0x4194B120, 0x42BC521E, 0x43340E15, 0x401DE000, 0}, {0x41945019, 0x42BC9439, 0x433409DD, 0x401DE000, 0}, {0x4194501A, 0x42BC9439, 0x433409DD, 0x401DE000, 0},
    {0x4194B122, 0x42BC521F, 0x43340E15, 0x401DE000, 0}, {0x43A92379, 0x42BE39A7, 0x43070F7D, 0x401DE000, 1}, {0x42714094, 0x42B0BA72, 0x43610E15, 0x401DE000, 2}, {0x42714095, 0x42B0BA73, 0x43610E15, 0x401DE000, 2}};
// a place, seen from its number: +8 record, +14 / +18 length and blends, +34 angle, +38 cm, +3C heading, +40 upper half: moment of contact
static const u32 A_ANGLE = 0x34, A_CM = 0x38, A_HEAD = 0x3C, A_TIME = 0x40, SP_REC = 0x0111D42C;
static u32 sp_half(u32 f) { return !f ? 0 : ((f >> 23 & 255) - 112) << 10 | (f >> 13 & 1023); }
struct SpOwn { u32 ref[2], t[2][2]; }; static SpOwn sp_own[SPN][3]; static u32 sh_ref[2][2] = {}; struct SpWall { u32 at; int way; }; static std::vector<SpWall> sp_walls;      // at = its cm
static void sp_ids(std::set<u32> &want) { for (auto &m : SP) for (auto &w : m.way) if (w.sam) { want.insert(w.sam); want.insert(w.man); } for (auto &x : SH_PAIR) want.insert(x, x + 2); for (auto &w : SP_WALLS) want.insert(w.cm); }
static bool sp_mine(u32 v) { static std::set<u32> all; if (all.empty()) sp_ids(all); return all.count(v) != 0; }
static void sp_found(const std::vector<u32> &hits) {      // from h_look, under i_moves
    memset(sp_own, 0, sizeof sp_own); memset(sh_ref, 0, sizeof sh_ref); sp_walls.clear(); int other = 0;
    for (u32 a : hits) {
        u32 v = peek(a); for (int b = 0; b < 2; b++) for (int i = 0; i < 2; i++) if (v == SH_PAIR[b][i] && !sh_ref[b][i] && recordOk(a - 0x1C, SP_REC, v)) sh_ref[b][i] = a - 0x1C;
        for (auto &w : SP_WALLS) if (v == w.cm && peek(a - 4) == w.a && peek(a + 4) == w.h) { if (peek(a + 8) >> 16 == sp_half(w.time)) sp_walls.push_back({a, w.way}); else other++; break; }
        if (rd32(a + 4) != REF_VT) continue;
        for (int k = 0; k < SPN; k++) for (int y = 0; y < 3; y++) { const SpWay &w = SP[k].way[y]; if (!w.sam || (v != w.sam && v != w.man)) continue; int i = v == w.man; SpOwn &o = sp_own[k][y]; u32 r = rd32(a + 8);
            if (o.ref[i] || !recordOk(r, SP_REC, v)) continue; if (peek(a + A_TIME) >> 16 != sp_half(SP[k].time) || (i && (peek(a + A_ANGLE) != w.g[0] || peek(a + A_CM) != w.g[1]))) { other++; continue; }      // must look exactly as in the file, or our picture of a place is wrong
            o.ref[i] = r; o.t[i][0] = rd32(a + 0x14); o.t[i][1] = rd32(a + 0x18); }
    }
    std::string s; for (int k = 0; k < SPN; k++) { char b[90]; snprintf(b, sizeof b, " %s %d%d%d", SP[k].name, sp_own[k][0].ref[0] && sp_own[k][0].ref[1], sp_own[k][1].ref[0] && sp_own[k][1].ref[1], sp_own[k][2].ref[0] && sp_own[k][2].ref[1]); s += b; }
    note("special:%s; %u walls, %d places look different; shield animations %d, back %d", s.c_str(), (u32)sp_walls.size(), other, sh_ref[0][0] && sh_ref[0][1], sh_ref[1][0] && sh_ref[1][1]);
}
static bool sp_can(int k, int y = 0) { const SpOwn &o = sp_own[k][y]; return h_apart == (int)A_CM && sp_walls.size() && o.ref[0] && o.ref[1] && recordOk(o.ref[0], SP_REC, SP[k].way[y].sam) && recordOk(o.ref[1], SP_REC, SP[k].way[y].man); }

// ---- the places of the hits, changed and put back
struct SpWord { u32 at, was, now; }; static std::vector<SpWord> sp_words; static std::vector<u32> sp_counts;
static void sp_set(u32 at, u32 v) { u32 was = peek(at); if (was != v) { sp_words.push_back({at, was, v}); wr32(at, v); } }
static void sp_back() {
    if (!sp_held) return; u32 n = 0; for (size_t i = sp_words.size(); i--;) if (peek(sp_words[i].at) == sp_words[i].now) { wr32(sp_words[i].at, sp_words[i].was); n++; } for (u32 r : sp_counts) count(r, -1);
    note("special: %u of %u words put back", n, (u32)sp_words.size()); sp_words.clear(); sp_counts.clear(); sp_held = false;
}
static bool sh_have(int b) { return recordOk(sh_ref[b][0], SP_REC, SH_PAIR[b][0]) && recordOk(sh_ref[b][1], SP_REC, SH_PAIR[b][1]); }
static bool sp_put(int k) {                               // -1: into the shield, -2: back from it, all places; else only those for walls
    const int b = k == -2;
    for (auto &s : h_slots) if (!h_ok(s)) { note("special: a place has changed, searching again"); h_look(); break; } if (h_slots.empty()) return false; if (!recordVt) recordVt = h_vt; int n = 0;
    if (k < 0 ? !sh_have(b) : !sp_can(k)) return false; sp_held = true;
    for (auto &s : h_slots) {
        if (k >= 0 && !s.wall) continue; int y = k >= 0 && sp_can(k, s.way) ? s.way : 0; u32 ref = k < 0 ? sh_ref[b][s.man] : sp_own[k][y].ref[s.man]; const u32 *t = k < 0 ? SH_T : sp_own[k][y].t[s.man]; if (!count(ref, 1)) continue; sp_counts.push_back(ref); n++;
        sp_set(s.at + 8, ref); sp_set(s.at + 0x14, t[0]); sp_set(s.at + 0x18, t[1]);
        if (k >= 0) sp_set(s.at + A_TIME, (peek(s.at + A_TIME) & 0xFFFF) | sp_half(SP[k].time) << 16);
        if (s.man && (k >= 0 || s.wall) && h_apart == (int)A_CM) for (int i = 0; i < 3; i++) sp_set(s.at + A_ANGLE + i * 4, k < 0 ? 0 : SP[k].way[y].g[i]);
        sp_set(s.at, k < 0 ? SH_PAIR[b][s.man] : s.man ? SP[k].way[y].man : SP[k].way[y].sam);
    }
    if (k >= 0) for (auto &w : sp_walls) { int y = sp_can(k, w.way) ? w.way : 0; const u32 *to = SP[k].way[y].w; sp_set(w.at - 4, to[0]); sp_set(w.at, to[1]); if (y == w.way) sp_set(w.at + 4, to[2]); sp_set(w.at + 8, (peek(w.at + 8) & 0xFFFF) | sp_half(SP[k].time) << 16); }
    note("special: %d places stand for %s", n, b ? "the way back from the shield" : k < 0 ? "the way into the shield" : SP[k].name); return n > 0;
}

// ---- the human shield, begun exactly as the level command PlayerHumanShieldBegin does it (007228EE), at the end of the hit instead of the hold. Only on the game's thread
static volatile u32 sh_me[2] = {}, sh_him[2] = {}, sh_did[2] = {}; static volatile bool sh_late[2] = {}; static volatile int sh_code = 0;      // sh_code: 1 ready, -1 the game code is not as expected
typedef void (__attribute__((thiscall)) *StartState_t)(u32, u32 *, u32 *, int); static StartState_t oStartState = NULL; static const u32 START_STATE = 0x559808;
static bool sh_check() {
    unsigned char b[0x130]; if (!grab(0x7228EE, b, sizeof b)) return false; auto call = [&](u32 a) { u32 i = a - 0x7228EE, d; memcpy(&d, b + i + 1, 4); return b[i] == 0xE8 ? a + 5 + d : 0; };
    return call(0x722914) == 0x458CD3 && call(0x72295C) == 0x55B814 && call(0x722966) == 0x56B7C8 && call(0x722972) == 0x569BA0 && call(0x7229BE) == 0x59E81D && call(0x7229ED) == 0x511B68 && call(0x722A0D) == START_STATE
        && !memcmp(b + 0xB1, "\x8B\x46\x3C\x83\x88\x80\x06\x00\x00\x20", 10) && !memcmp(b + 0xBB, "\x8B\x46\x3C\x81\x88\x7C\x06\x00\x00\x00\x80\x00\x00", 13) && rdstr(0x10B2E6C) == "HumanShieldMovementState" && rdstr(0x10B2194) == "SPHumanShieldAction"
        && grab(START_STATE, b, 10) && !memcmp(b, "\x55\x8B\xEC\x51\x83\x65\xFC\x00\x56\x57", 10);
}
extern "C" void __cdecl __attribute__((force_align_arg_pointer, used)) sh_begin(u32 me, u32 man) {
    typedef void (__attribute__((thiscall)) *On)(u32, u32); typedef void (__attribute__((thiscall)) *Alone)(u32); typedef void (__attribute__((thiscall)) *MakeName)(u32 *, const char *, int);
    static u32 state[2] = {}, keys[2] = {}; if (!state[0]) { ((MakeName)0x458CD3)(state, (const char *)0x10B2E6C, 2); ((MakeName)0x458CD3)(keys, (const char *)0x10B2194, 2); }
    ((On)0x55B814)(me, man); ((On)0x56B7C8)(me, man); ((On)0x569BA0)(me, (u32)(uintptr_t)keys);
    u32 ai = rd32(man + 0xA38), part = ai ? rd32(ai + 0x61C) : 0; if (part) ((Alone)rd32(rd32(part) + 0x3E8))(part);
    wr32(man + 0x680, rd32(man + 0x680) | 0x20); wr32(man + 0x67C, rd32(man + 0x67C) | 0x8000); ((void (__cdecl *)(u32, u32, u32, u32, u32))0x59E81D)(0x2D, me, man, 0, 0);
    u32 tell[15] = {0xD2}; tell[10] = 1; if (ai) ((void (__attribute__((thiscall)) *)(u32, u32 *, u32, u32))0x511B68)(ai, tell, 0, 1);
    u32 how[6] = {man, 0xFFFFFFFF}; oStartState(me, state, how, 2);
}
static bool sh_take(int p, u32 me) {                      // the one who waits for it, once
    u32 man = sh_him[p]; if (!man || sh_me[p] != me) return false; sh_him[p] = 0; if (rd32(me) != SAM_VT || rd32(man) != GUARD_VT || !guardAlive(man) || !rd32(man + 0xA38)) { sh_did[p] = 2; return false; }
    sh_did[p] = 1; sh_begin(me, man); return true;
}
static void __attribute__((thiscall)) hkStartState(u32 me, u32 *name, u32 *how, int kind) {
    for (int p = 0; p < 2; p++) if (sh_him[p] && sh_me[p] == me && name && nameOf(*name) == "InterrogateWalkState" && sh_take(p, me)) return;
    oStartState(me, name, how, kind);
}
static void sh_hook() {                                   // once, off the game's thread
    if (sh_code) return; if (!sh_check()) { sh_code = -1; note("shield: DIFFERENT GAME CODE, not offered"); return; } MH_STATUS st = MH_Initialize(); void *at = (void *)(uintptr_t)START_STATE;
    bool ok = (st == MH_OK || st == MH_ERROR_ALREADY_INITIALIZED) && MH_CreateHook(at, (void *)hkStartState, (void **)&oStartState) == MH_OK && MH_EnableHook(at) == MH_OK; sh_code = ok ? 1 : -1; note("shield: %s", ok ? "ready" : "could not be prepared");
}

// ---- back from the shield into the hold: the steps of the level command PlayerInterrogateBegin (00722BB8), then a hit whose places stand for the way into the shield, backwards
static volatile int sh_ret[2] = {}; static u32 sh_retMan[2] = {}, sh_retMe[2] = {}; static bool sh_retMove[2] = {}; static int sh_retCode = 0;      // sh_ret: 1 asked, 2 in the hold, 3 the move is started, -1 not possible
static bool sh_retCheck() {
    unsigned char b[0x160]; if (!grab(0x722BB8, b, sizeof b)) return false; auto call = [&](u32 a) { u32 i = a - 0x722BB8, d; memcpy(&d, b + i + 1, 4); return b[i] == 0xE8 ? a + 5 + d : 0; };
    return call(0x722BDF) == 0x458CD3 && call(0x722C24) == 0x55B814 && call(0x722C72) == 0x577698 && call(0x722C7F) == 0x56B7C8 && call(0x722C8B) == 0x569BA0 && call(0x722CBB) == 0x511B68 && call(0x722D0E) == START_STATE
        && rdstr(0x10B3380) == "InterrogateWalkState" && rdstr(0x10B21A8) == "SPInterrogateAction" && rdstr(0x10B3F00) == "BrutalizeEnemyState";
}
extern "C" void __cdecl __attribute__((force_align_arg_pointer, used)) sh_leave(u32 me, u32 man, int step) {      // step 1: into the hold, 2: the move
    typedef void (__attribute__((thiscall)) *On)(u32, u32); typedef void (__attribute__((thiscall)) *MakeName)(u32 *, const char *, int); static u32 hold[2] = {}, keys[2] = {}, hit[2] = {};
    if (!hold[0]) { ((MakeName)0x458CD3)(hold, (const char *)0x10B3380, 2); ((MakeName)0x458CD3)(keys, (const char *)0x10B21A8, 2); ((MakeName)0x458CD3)(hit, (const char *)0x10B3F00, 2); }
    u32 how[6] = {man, 0xFFFFFFFF}; if (step == 2) { oStartState(me, hit, how, 2); return; }
    ((On)0x55B814)(me, man); if (u32 gun = rd32(me + 0x664)) { ((On)0x577698)(me, gun); wr32(me + 0x664, 0); }
    ((On)0x56B7C8)(me, man); ((On)0x569BA0)(me, (u32)(uintptr_t)keys); wr32(man + 0x680, rd32(man + 0x680) & ~0x20u); wr32(man + 0x67C, rd32(man + 0x67C) & ~0x8000u);      // the two marks of a shield
    u32 tell[15] = {0xD2}; tell[10] = 1; if (u32 ai = rd32(man + 0xA38)) ((void (__attribute__((thiscall)) *)(u32, u32 *, u32, u32))0x511B68)(ai, tell, 0, 0);
    oStartState(me, hold, how, 2);
}
static void sh_retFrame(int p) {                          // the game's thread, every picture
    int step = sh_ret[p]; if (step != 1 && step != 2) return; Who w = whoIs(p); u32 man = sh_retMan[p]; std::string st = w.valid() && w.me == sh_retMe[p] ? w.state() : "";
    if (rd32(man) != GUARD_VT || !guardAlive(man)) { sh_ret[p] = -1; return; }
    if (step == 1) { if (st != "HumanShieldMovementState") { sh_ret[p] = -1; return; } sh_leave(w.me, man, 1); sh_ret[p] = 2; }
    else if (st == "InterrogateWalkState") { if (sh_retMove[p]) sh_leave(w.me, man, 2); sh_ret[p] = 3; }
}

// ---- what stands before him. The hold itself asks the game's world (0073E7BC) whether something is 50 cm ahead, but only when he is pushed against it, and it skips some things (doors);
// the game's hits look for a wall on their own, farther away. So the same question is asked here all the time, a longer way: a box at chest height, and one above the head (nothing there = a low wall)
struct Sight { int kind; float cm; u32 what; bool skipped; }; static Sight sp_sight[2] = {}; static volatile int sp_seen[2] = {}; static u32 sp_lookAt[2] = {}; static int sp_eye = 0; static const float SP_REACH = 120;      // kind: 0 nothing, 1 low wall, 2 wall, 3 door
static bool sp_eyeOk() {
    if (!sp_eye) { unsigned char b[0xCE]; auto call = [&](u32 a) { u32 i = a - 0x7D7572, d; memcpy(&d, b + i + 1, 4); return b[i] == 0xE8 ? a + 5 + d : 0; };
        sp_eye = grab(0x7D7572, b, sizeof b) && !memcmp(b, "\x55\x8B\xEC\x83\xEC\x0C\x53\x56\x57\x8B\xF1", 11) && call(0x7D757D) == 0x4432FA && call(0x7D75C0) == 0x7D6BBB && !memcmp(b + 0xCB, "\xC2\x1C\x00", 3) && rdstr(0x1001DC0) == "GameNoInfo" ? 1 : -1; note("sight: %s", sp_eye > 0 ? "ready" : "DIFFERENT GAME CODE, only his pose at a wall counts"); }
    return sp_eye > 0;
}
extern "C" bool __cdecl __attribute__((force_align_arg_pointer, used)) sp_ray(u32 me, float cm, float up, u32 *hit) {      // true = something is there
    u32 world = rd32(me + 0x134); if (!world || !rd32(world + 0x244) || !rd32(rd32(world + 0x28))) return false; V3 a = rdv(me + 0x94); float yaw = (rd32(me + 0xA4) & 0xFFFF) * 6.2831853f / 65536;
    float from[3] = {a.x, a.y, a.z - rdf(me + 0x278) + up}, to[3] = {from[0] + std::cos(yaw) * cm, from[1] + std::sin(yaw) * cm, from[2]}, box[3] = {15, 15, 30}; memset(hit, 0, 32 * 4); float one = 1; memcpy(&hit[0x34 / 4], &one, 4);
    ((int (__attribute__((thiscall)) *)(u32, u32 *, u32, float *, float *, u32, const char *, float *))0x7D7572)(world, hit, me, to, from, 0x8300001, (const char *)0x1001DC0, box); return hit[1] != 0;
}
static bool sp_isDoor(u32 o) { u32 vt = rd32(o); for (u32 d : DOOR_VTS) if (vt == d) return true; return lower(className(o)).find("door") != std::string::npos; }
static void sp_look(int p) {                              // the game's thread, ten times a second
    u32 now = GetTickCount(); if (now - sp_lookAt[p] < 100) return; sp_lookAt[p] = now; Who w = whoIs(p); Sight s = {}; if (!w.valid() || w.state() != "InterrogateWalkState" || !sp_eyeOk()) { sp_seen[p] = 0; return; }
    u32 hit[32], top[32]; if (sp_ray(w.me, SP_REACH, 96, hit)) {
        u32 o = hit[1], vt = rd32(o); float t, n[2]; memcpy(&t, &hit[0x34 / 4], 4); memcpy(n, &hit[0x24 / 4], 8); float yaw = (rd32(w.me + 0xA4) & 0xFFFF) * 6.2831853f / 65536;
        if (vt != GUARD_VT && vt != SAM_VT && n[0] * std::cos(yaw) + n[1] * std::sin(yaw) < -.5f) { s.cm = t * SP_REACH; s.what = o; s.skipped = rd32(o + 0x60) & 0x400000; s.kind = sp_isDoor(o) ? 3 : sp_ray(w.me, s.cm + 20, 192, top) ? 2 : 1; }
    }
    if (s.kind != sp_sight[p].kind || s.what != sp_sight[p].what) note("sight: %s%s, %.0f cm, %s%s", p ? "player 2, " : "", !s.kind ? "nothing" : s.kind == 1 ? "low wall" : s.kind == 2 ? "wall" : "DOOR", s.cm, s.what ? className(s.what).c_str() : "", s.skipped ? ", the hold skips it" : ""); if (s.kind == 3 && s.what != sp_sight[p].what) { const char *why = NULL; u32 vt = rd32(s.what); bool ours = vt == DOOR_VTS[0] || vt == DOOR_VTS[1]; if (ours) why = b_shut(s.what); note("sight: this door %s%s (kind %08X, type %d, state %d)", b_kickable(s.what) ? "can be kicked in" : "stays as it is ", why ? why : "", vt, ours ? rd8(s.what + D_TYPE) : -1, ours ? rd8(s.what + D_STATE) : -1); }
    sp_sight[p] = s; sp_seen[p] = s.kind;
}
static float sp_doorAt(int p) { return sp_sight[p].cm; }
static int sp_before(int p) { int k = sp_seen[p]; return k ? k : sp_wall[p]; }

// ---- C near a wall: a tap is the game's own hit, twice a special move. The game begins its hit the moment the key goes down, so near a wall that
// action is switched off (the game's own switch, limits.h) and begun by the mod once it is clear which one is meant. The key itself is only read.
static volatile bool sp_wish[2] = {}; static u32 sp_off[2] = {}, sp_names[2] = {}; static bool sp_ours[2][2] = {};      // sp_off: the character it is switched off for
static void sp_find() { if (sp_names[0] || !nameBase) return; l_check(); for (u32 i = 1; i < 0x40000 && !(sp_names[0] && sp_names[1]); i++) { u32 e = rd32(nameBase + i * 4); if (!e) continue; std::string s = lower(rdstr(e + 8)); if (s == "brutalizeenemystate") sp_names[0] = i; else if (s == "damageenemyevent") sp_names[1] = i; } }      // the second: a double tap
static void sp_frame() {                                  // the game's thread, every picture
    for (int p = 0; p < 2; p++) {
        sp_look(p); sh_retFrame(p);
        if (sh_late[p]) { sh_late[p] = false; Who w = whoIs(p); if (w.valid() && w.state() == "InterrogateWalkState") sh_take(p, w.me); }
        if (!sp_wish[p] && !sp_off[p]) { specCan[p] = false; continue; } Who w = whoIs(p); u32 me = w.valid() ? w.me : 0; if (me && sp_off[p] && sp_off[p] != me) { sp_off[p] = 0; sp_ours[p][0] = sp_ours[p][1] = false; }      // another level: that Sam is gone
        bool want = sp_wish[p] && me && l_code > 0 && sp_names[0] && w.state() == "InterrogateWalkState"; if (want == (sp_off[p] == me && me)) { specCan[p] = want; continue; }
        if (sp_off[p]) { u32 list = me == sp_off[p] ? rd32(me + AT_ACTIONS) : 0; if (l_listOk(list)) for (int i = 0; i < 2; i++) if (sp_ours[p][i]) { u32 n = sp_names[i], none = 0; l_allow(list, NULL, &n, &none); } sp_ours[p][0] = sp_ours[p][1] = false; sp_off[p] = 0; }
        else if (want) { u32 list = rd32(me + AT_ACTIONS); if (l_listOk(list)) for (int i = 0; i < 2; i++) { Named x = {sp_names[i], 0, "", ""}; if (!x.ix || l_listed(list, x) || (i && !sp_ours[p][0])) continue; u32 n = x.ix, none = 0; l_block(list, NULL, &n, &none); sp_ours[p][i] = l_listed(list, x); } if (sp_ours[p][0]) sp_off[p] = me; else sp_wish[p] = false; }
        specCan[p] = sp_off[p] != 0;
    }
}
struct SpRun { int what = 0, k = -1; bool begun = false, judged = false, pressed = false; u32 at = 0, man = 0, told = 0; };      // what: 1 the game's own hit, 2 special, 3 into the shield, 4 back from it
static u32 sp_played[2] = {}; static int sp_last[2] = {-1, -1};      // per player: a move that has been SEEN is not chosen again before all others for that place have been
static bool sp_fits(int k, int kind) { return SP[k].kind == (kind == 1 ? 1 : 0) || (kind == 3 && SP[k].kind == 2); }
static int sp_pick(int p, int kind) {
    u32 all = 0; for (int k = 0; k < SPN; k++) if (sp_fits(k, kind) && sp_can(k)) all |= 1u << k; if (!all) return -1;
    if (!(all & ~sp_played[p])) { sp_played[p] &= ~all; if ((all & (all - 1)) && sp_last[p] >= 0) sp_played[p] |= all & 1u << sp_last[p]; }      // a new round, not beginning with the one just seen
    int best = -1; for (int k = 0; k < SPN; k++) if (all & ~sp_played[p] & 1u << k) if (best < 0 || SP[k].kind > SP[best].kind) best = k; return best;      // at a door its own move first
}
static void sp_step(SpRun &r, const Who &w, bool ok) {    // each player's thread, all the time
    const int p = w.two; std::string st = ok ? w.state() : ""; bool walk = st == "InterrogateWalkState", hit = st == "BrutalizeEnemyState"; u32 now = GetTickCount(), man = p ? flagged2 : flagged;
    if (!r.what) {
        bool held = st == "HumanShieldMovementState"; int beside = walk ? sp_before(p) : 0; bool quiet = !winAsk[p] && !winMelee[p] && !h_asked[p] && !sp_held; if (walk || held) { sp_find(); sh_hook(); if (!windowFrame) windowFrame = h_frame; }
        shieldCan[p] = walk && quiet && sh_code > 0 && sh_ref[0][0] && sh_ref[0][1] && h_slots.size() && man && rd32(man) == GUARD_VT; sp_wish[p] = quiet && (specBusy[p] ? walk : beside && sp_pick(p, beside) >= 0);
        { u32 g = held ? rd32(w.me + 0xC28) : 0; if (held && !sh_retCode) { sh_retCode = sh_retCheck() ? 1 : -1; note("shield: the way back %s", sh_retCode > 0 ? "is ready" : "is not offered, DIFFERENT GAME CODE"); } if (held && rd32(g) != GUARD_VT) g = sh_retMan[p]; backMan[p] = g; backCan[p] = held && quiet && sh_code > 0 && sh_retCode > 0 && g && rd32(g) == GUARD_VT && guardAlive(g); }
        kickDoor[p] = walk && sp_seen[p] == 3 && b_kickable(sp_sight[p].what); kickCan[p] = walk && quiet && i_kick && man && rd32(man) == GUARD_VT;
        int what = backAsk[p] && backCan[p] ? 4 : shieldAsk[p] && shieldCan[p] ? 3 : specCan[p] ? (int)specAsk[p] : 0; backAsk[p] = shieldAsk[p] = false; specAsk[p] = 0; if (!what) return;
        r = SpRun(); r.man = what == 4 ? (u32)backMan[p] : man; r.k = what == 2 ? sp_pick(p, beside) : -1; if (what == 2 && r.k < 0) what = 1; sp_wish[p] = shieldCan[p] = backCan[p] = kickCan[p] = false; for (int i = 0; i < 60 && sp_off[p]; i++) Sleep(5);
        if (sp_off[p]) { note("special: NO PICTURE CAME, the hit stays switched off"); return; }
        bool move = what != 4 || (h_slots.size() && sh_have(1)); if (!move) note("shield: the animation back is not there, without it");
        if (what > 1 && move) { if (!TryEnterCriticalSection(i_moves())) { note("special: not now, the other player is busy"); return; } bool free_ = !sp_held && !h_busy[0] && !h_busy[1] && !h_asked[0] && !h_asked[1]; if (free_) { h_back(); free_ = sp_put(what == 4 ? -2 : what == 3 ? -1 : r.k); if (!free_) sp_back(); } LeaveCriticalSection(i_moves()); if (!free_) { note("special: not possible now"); return; } }
        r.what = what; r.at = GetTickCount(); if (what == 4) { sh_retMe[p] = w.me; sh_retMan[p] = r.man; sh_retMove[p] = move; note("shield: back asked, guard %08X, marks %08X %08X, gun %08X", r.man, rd32(r.man + 0x680), rd32(r.man + 0x67C), rd32(w.me + 0x664)); MemoryBarrier(); sh_ret[p] = 1; } else winMelee[p] = true; V3 a = rdv(w.me + 0x94); note("%sspecial: %s asked, %s, Sam %.0f %.0f %.0f turned %u", p ? "player 2, " : "", what == 1 ? "the game's own hit" : what == 2 ? SP[r.k].name : what == 3 ? "human shield" : "back from the shield", beside == 1 ? "low wall" : beside == 3 ? "door" : beside ? "wall" : "no wall", a.x, a.y, a.z, (rd32(w.me + 0xA4) & 0xFFFF) * 360 / 65536); note("special: his pose says %d, sight %d at %.0f cm", (int)sp_wall[p], sp_sight[p].kind, sp_sight[p].cm); return;
    }
    if (!r.begun) {
        if (hit) { r.begun = true; r.at = now; winMelee[p] = false; if (r.what == 3) { sh_did[p] = 0; sh_me[p] = w.me; MemoryBarrier(); sh_him[p] = r.man; } note("special: the game begins it"); return; }
        if (r.what == 4) {                                // the hold first, then the move; if the state does not come by itself, his melee button
            if (sh_ret[p] < 0) { note("shield: NOT POSSIBLE, Sam is in %s", st.c_str()); }
            else if (now - r.at < 2000) { if (sh_ret[p] == 3 && walk && !sh_retMove[p]) { note("shield: back in the hold"); r = SpRun(); sh_ret[p] = 0; return; } if (sh_ret[p] == 3 && walk && !r.pressed && now - r.at > 250) { r.pressed = true; winMelee[p] = true; note("shield: the move did not start by itself, pressed"); } return; }
        } else if (walk && now - r.at < 1500) return; note("special: THE GAME DID NOT BEGIN IT, Sam is in %s", st.c_str());
    } else if (hit) {
        if (r.what == 2 && !r.judged && now - r.at >= 2000 && r.man && rd32(r.man) == GUARD_VT) {      // without a wall the game plays a plain headbutt instead: seen by how far the two are apart. That one does not count
            r.judged = true; V3 a = rdv(w.me + 0x94), b = rdv(r.man + 0x94); float d = std::hypot(a.x - b.x, a.y - b.y); bool real = std::fabs(d - SP[r.k].apart) < 11; note("special: %s, %.0f cm apart, %d expected", real ? "it plays" : "THE GAME SAW NO WALL, a plain hit instead", d, SP[r.k].apart);
            if (real) { sp_played[p] |= 1u << r.k; sp_last[p] = r.k; }
        }
        if (now - r.at >= r.told && r.man && rd32(r.man) == GUARD_VT) { r.told += 500; V3 a = rdv(w.me + 0x94), b = rdv(r.man + 0x94); float t; note("special: %.1f s, Sam %.0f %.0f turned %u, guard %.0f cm away, move %08X, physics %d", (now - r.at) / 1000.f, a.x, a.y, (rd32(w.me + 0xA4) & 0xFFFF) * 360 / 65536, std::hypot(a.x - b.x, a.y - b.y), playingNow(w.me, t), rd8(r.man + G_PHYSICS)); }
        return;
    } else {
        if (r.what == 3 && walk && sh_him[p]) { note("shield: the end of the move was missed, begun from the hold"); sh_late[p] = true; for (int i = 0; i < 60 && sh_late[p]; i++) Sleep(5); Sleep(30); st = w.valid() ? w.state() : ""; }
        note("special: over after %.2f s, now in %s%s", (now - r.at) / 1000.f, st.c_str(), r.what != 3 ? "" : sh_did[p] == 1 ? ", shield begun" : sh_did[p] == 2 ? ", THE GUARD CANNOT BE USED" : ", SHIELD NOT BEGUN");
    }
    sh_him[p] = 0; sh_ret[p] = 0; winMelee[p] = false; if (r.what > 1) { EnterCriticalSection(i_moves()); sp_back(); LeaveCriticalSection(i_moves()); } r = SpRun();
}
