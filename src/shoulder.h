static void letGo(const char *why); static void letGo2(const char *why);
static void cLetGo(const char *why) { if (c_two) letGo2(why); else letGo(why); }
// A limp body over Sam's shoulder: every part of it is pulled to its place in the carried pose, by speed only.
#include "carrydata.h"
static volatile bool shoulder_[2] = {};
#define shoulder shoulder_[c_two]
static volatile float sh_up = 0, sh_fwd = 0, sh_right = 0, sh_floor = 0.92f;      // fine tuning, metres; Sam's middle above the floor
// the player wants him down, or thrown
static volatile bool sh_putAsk_[2] = {};
#define sh_putAsk sh_putAsk_[c_two]
static volatile bool sh_heaveAsk_[2] = {};
#define sh_heaveAsk sh_heaveAsk_[c_two]
static volatile bool sh_limp = true;
static volatile bool sh_throw_[2] = {};
#define sh_throw sh_throw_[c_two]
// the body has left the shoulder
static volatile bool sh_ended_[2] = {};
#define sh_ended sh_ended_[c_two]
struct Q4 { float w, x, y, z; };
static Q4 qmul(Q4 a, Q4 b) { return {a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z, a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y, a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x, a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w}; }
static V3 turned(Q4 q, V3 v) { Q4 r = qmul(qmul(q, {0, v.x, v.y, v.z}), {q.w, -q.x, -q.y, -q.z}); return {r.x, r.y, r.z}; }
static const u32 P_TURN = 0x120, P_PLACE = 0xE0, P_BEFORE = 0xF0;   // his origin, and his centre one step ago (+0x100 = centre now, +0x110 = turn one step ago; read from the game, test 7)
static const u32 PUTSAM = 0xF234989A ^ 0x00C51100; static const float PUT_FREE = 1.9f;           // Sam's put-down; from here on the body lies by itself
// body on its way down; led by Sam's own move or by the time alone
static volatile bool sh_put_[2] = {};
#define sh_put sh_put_[c_two]
static volatile bool sh_putSam_[2] = {};
#define sh_putSam sh_putSam_[c_two]
static volatile u32 sh_putAt_[2] = {};
#define sh_putAt sh_putAt_[c_two]
struct Anchor { V3 at; Q4 turn; };
// where Sam's shoulders are, from the move he plays and how far along it is (seen from Sam: metres above the floor, x forward)
struct Fit { bool ok; V3 rel[2][17]; Q4 spin[2][17]; }; static Fit fit;
static Q4 flat(Q4 q) { float l = std::sqrt(q.w*q.w + q.x*q.x + q.y*q.y + q.z*q.z); return {q.w/l, q.x/l, q.y/l, q.z/l}; }
static Q4 mixTurn(Q4 a, Q4 b, float t) { float g = a.w*b.w + a.x*b.x + a.y*b.y + a.z*b.z < 0 ? -t : t; return flat({a.w*(1-t) + b.w*g, a.x*(1-t) + b.x*g, a.y*(1-t) + b.y*g, a.z*(1-t) + b.z*g}); }
static V3 mixAt(V3 a, V3 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t}; }
static Anchor collar(int m, float t) {
    auto &k = MOVES[m]; t = k.loop ? t - std::floor(t / k.length) * k.length : std::max(0.f, std::min(t, k.length)); float f = t / k.length * (k.n - 1); int i = std::min((int)f, k.n - 2); f -= i;
    const float *a = COLLAR[k.first + i], *b = COLLAR[k.first + i + 1]; return {mixAt({a[0], a[1], a[2]}, {b[0], b[1], b[2]}, f), mixTurn({a[3], a[4], a[5], a[6]}, {b[3], b[4], b[5], b[6]}, f)};
}
static void fitParts() {                                    // the parts against his shoulders at the start of the idle and of the walk
    // CARRIED belongs to Blacklist's own idle and walk (7 and 8), not to the mixed ones
    for (int p = 0; p < 2; p++) { Anchor a = collar(p ? 8 : 7, 0); Q4 inv = {a.turn.w, -a.turn.x, -a.turn.y, -a.turn.z};
        for (int i = 0; i < 17; i++) { auto &k = CARRIED[i]; fit.rel[p][i] = turned(inv, sub({k.at[p][0], k.at[p][1], k.at[p][2]}, a.at)); fit.spin[p][i] = qmul(inv, {k.turn[p][0], k.turn[p][1], k.turn[p][2], k.turn[p][3]}); } }
    fit.ok = true;
}
static const float WALK_WAY[] = {0, -45, 45, -90, 90, 180};        // MOVES[1] to [6]
static int walkFor(V3 move, float yaw, int now) {
    float f = move.x * std::cos(yaw) + move.y * std::sin(yaw), r = move.y * std::cos(yaw) - move.x * std::sin(yaw); if (f * f + r * r < .09f) return now;
    float a = std::atan2(r, f) * 57.29578f; auto off = [&](int i) { float d = std::fabs(a - WALK_WAY[i]); return d > 180 ? 360 - d : d; };
    int best = 0; for (int i = 1; i < 6; i++) if (off(i) < off(best)) best = i;
    return now >= 1 && off(now - 1) < off(best) + 12 ? now : best + 1;                // no flicker on the border between two
}
struct Clock { int move, way; u32 id, since, unknown; float t; Anchor shown, from; bool any; };
static Clock clk_[2] = {};
#define clk clk_[c_two]
static const u32 MESH_VT = 0x010D88E4, MOVE_VT = 0x010D831C, MOVE_ENTRY = 0x0112A364;
static bool clockAnchor(u32 me, bool walking, V3 move, float yaw, u32 now, Anchor &out) {
    u32 mesh = rd32(me + 0x210), mm = rd32(mesh) == MESH_VT ? rd32(mesh + 0xC4) : 0; if (!mm || rd32(mm) != MOVE_VT) return false;
    u32 e = rd32(mm + 0x508); float t = rdf(mm + 0x1414); if (!(t >= 0 && t < 1e5f)) return false;
    u32 id = rd32(e) == MOVE_ENTRY ? idFor ? idFor(me, e) : rd32(e + 0x2C) : 0; int m = -1; for (int i = 0; i < (int)MOVES.size(); i++) if (MOVES[i].id == id) { m = i; break; }
    if (m < 0) { clk.unknown = id; if (walking) clk.way = walkFor(move, yaw, clk.way ? clk.way : 1); else clk.way = 1; m = walking ? clk.way : 0; }     // one of the game's own short moves: his usual pose is close enough
    Anchor a = collar(m, t);
    if (!clk.any) { clk.any = true; clk.since = now - 1000; } else if (m != clk.move) { clk.from = clk.shown; clk.since = now; }
    clk.move = m; clk.id = id; clk.t = t; float f = std::min(1.f, (now - clk.since) / 250.f); f = f * f * (3 - 2 * f);   // the game fades between moves too
    clk.shown = f < 1 ? Anchor{mixAt(clk.from.at, a.at, f), mixTurn(clk.from.turn, a.turn, f)} : a; out = clk.shown; return true;
}
// which move Sam plays now and how far along he is; 0 if his movement object is not as expected
static u32 playingNow(u32 me, float &t) {
    u32 mesh = rd32(me + 0x210), mm = rd32(mesh) == MESH_VT ? rd32(mesh + 0xC4) : 0; t = -1; if (!mm || rd32(mm) != MOVE_VT) return 0;
    u32 e = rd32(mm + 0x508); t = rdf(mm + 0x1414); return rd32(e) == MOVE_ENTRY ? idFor ? idFor(me, e) : rd32(e + 0x2C) : 0;
}
// ---- throw: the body follows Sam's heave until he lets go, then it flies
static const u32 THROWSAM = 0x40E92C19 ^ 0x00C51100;   // in the idle's 8 s file: the game starts only such files on demand, and its end is never reached
static const float THROW_FREE = .6f, THROW_END = 2.0f;
static volatile bool sh_heave_[2] = {};
#define sh_heave sh_heave_[c_two]
// upward push: flatter after Sam's own heave
static volatile float sh_toss_[2] = {2.2f, 2.2f};
#define sh_toss sh_toss_[c_two]
static void heaveAt(float t, int part, V3 &at, Q4 &turn) {
    const int n = HEAVE_N; float f = std::max(0.f, std::min(t * 15, n - 1.001f)); int i = (int)f; f -= i; const float *a = HEAVE[i][part], *b = HEAVE[i + 1][part];
    at = mixAt({a[0], a[1], a[2]}, {b[0], b[1], b[2]}, f); turn = mixTurn({a[3], a[4], a[5], a[6]}, {b[3], b[4], b[5], b[6]}, f);
}
// ---- pickup: Ask = lie still and choose the move that fits; then the body follows it, led by the clock of Sam's own move
static volatile bool sh_pick_[2] = {};
#define sh_pick sh_pick_[c_two]
static volatile bool sh_pickAsk_[2] = {};
#define sh_pickAsk sh_pickAsk_[c_two]
static volatile int sh_pickWay_[2] = {-1, -1};
#define sh_pickWay sh_pickWay_[c_two]
struct PickFit { V3 hips; float turn; };      // from the move's own starting place to where the body really lies
static PickFit pickFit_[2] = {};
#define pickFit pickFit_[c_two]
static void pickAt(int way, float t, int part, V3 &at, Q4 &turn) {
    auto &k = PICKUPS[way]; float f = std::max(0.f, std::min(t * 15, k.n - 1.001f)); int i = (int)f; f -= i; const float *a = PICK[k.first + i][part], *b = PICK[k.first + i + 1][part];
    at = mixAt({a[0], a[1], a[2]}, {b[0], b[1], b[2]}, f); turn = mixTurn({a[3], a[4], a[5], a[6]}, {b[3], b[4], b[5], b[6]}, f); if (at.z < .05f) at.z = .05f;
    float u = std::min(1.f, t / k.touch), left = 1 - u * u * (3 - 2 * u); if (left <= 0) return;                   // eased into place before Sam's hands arrive
    const float *h = PICK[k.first][0]; float r = pickFit.turn * left, c = std::cos(r), s = std::sin(r); V3 d = {at.x - h[0], at.y - h[1], at.z};
    at = {h[0] + d.x * c - d.y * s + pickFit.hips.x * left, h[1] + d.x * s + d.y * c + pickFit.hips.y * left, d.z}; turn = qmul({std::cos(r / 2), 0, 0, std::sin(r / 2)}, turn);
}
static void putAt(float t, int part, V3 &at, Q4 &turn) {
    const int n = PUT_N; float f = std::max(0.f, std::min(t * 15, n - 1.001f)); int i = (int)f; f -= i; const float *a = PUT[i][part], *b = PUT[i + 1][part];
    at = mixAt({a[0], a[1], a[2]}, {b[0], b[1], b[2]}, f); turn = mixTurn({a[3], a[4], a[5], a[6]}, {b[3], b[4], b[5], b[6]}, f);
}
struct Shoulder { u32 lost; float putWorst; u32 rag, since, logAt; int where[17]; bool ok; V3 pos[16]; float yaw[16]; u32 at[16]; int n; float worst, walk, swing, follow, sway; V3 held[16][17]; u32 heldAt[16]; int heldN; u32 stood; int asleep, brought; u32 farSince; bool settled; const char *who; u32 last, thrown; };
static Shoulder sho_[2] = {};
#define sho sho_[c_two]
static volatile u32 ghost_[2][17] = {};
#define ghost ghost_[c_two]
static volatile bool ghostOn_[2] = {};
#define ghostOn ghostOn_[c_two]
// how firmly a part is held: the core stays on the shoulder, thighs and upper arms give a little, the rest hangs
static float firm(const char *n) {
    if (!sh_limp || !strncmp(n, "Hips", 4) || !strncmp(n, "Spine", 5)) return 1;
    return !strcmp(n, "LeftUpLegs") || !strcmp(n, "RightUpLegs") ? 0.03f : 0;
}
static float turnBy(float a) { while (a > 3.1415927f) a -= 6.2831853f; while (a < -3.1415927f) a += 6.2831853f; return a; }
static void pickChoose(const std::vector<u32> &parts, V3 s, float yaw) {
    V3 at[17]; Q4 q[17]; Q4 back = {std::cos(yaw / 2), 0, 0, -std::sin(yaw / 2)}; int spine = -1, core[4], n = 0;
    for (int i = 0; i < 17; i++) { u32 b = parts[i]; int id = sho.where[i]; at[id] = turned(back, sub(rdv(b + P_CENTER), s)); q[id] = qmul(back, {rdf(b + P_TURN + 12), rdf(b + P_TURN), rdf(b + P_TURN + 4), rdf(b + P_TURN + 8)}); }
    for (int i = 0; i < 17; i++) { if (!strcmp(CARRIED[i].name, "Spine2")) spine = i; if (n < 4 && (!i || !strncmp(CARRIED[i].name, "Spine", 5))) core[n++] = i; }
    int best = -1; float least = 1e9f; std::string l; char t[80];
    for (int w = 0; w < 8; w++) {
        auto *r = PICK[PICKUPS[w].first]; float turn = turnBy(std::atan2(at[spine].y - at[0].y, at[spine].x - at[0].x) - std::atan2(r[spine][1] - r[0][1], r[spine][0] - r[0][0])); V3 d = {at[0].x - r[0][0], at[0].y - r[0][1], 0}; float roll = 0;
        for (int i = 0; i < n; i++) { const float *k = r[core[i]] + 3; Q4 a = qmul({std::cos(turn / 2), 0, 0, std::sin(turn / 2)}, {k[0], k[1], k[2], k[3]}), b = q[core[i]]; roll += 2 * std::acos(std::min(1.f, std::fabs(a.w*b.w + a.x*b.x + a.y*b.y + a.z*b.z))) / n; }
        float cost = len(d) + .35f * std::fabs(turn) + .5f * roll; snprintf(t, sizeof t, " %s %.2f (%.2f m, %.0f, roll %.0f)", PICK_NAME[w], cost, len(d), turn * 57.3f, roll * 57.3f); l += t; if (cost < least) { least = cost; best = w; pickFit = {d, turn}; }
    }
    dragLine("pickup: body %.2f ahead, %.2f right, %.2f up;%s", at[0].x, at[0].y, at[0].z, l.c_str()); dragLine("pickup: chose %s, body to be moved %.2f m and turned %.0f degrees", PICK_NAME[best], len(pickFit.hips), pickFit.turn * 57.3f); sh_pickWay = best;
}
static bool shoulderStart(u32 rag, const std::vector<u32> &parts, u32 now) {
    sho = Shoulder(); sho.rag = rag; sho.since = sho.logAt = now;
    if (parts.size() != 17) { dragLine("shoulder: %d parts instead of 17, dragged by hand instead", (int)parts.size()); return false; }
    u32 skel = rd32(rd32(rag + 0x150) + 0x20), bones = rd32(skel + 0xC); int named = 0; std::string first;
    for (int i = 0; i < 17; i++) {
        std::string s = bones ? rdstr(rd32(rd32(bones + i * 4))) : ""; if (!i) first = s;
        size_t cut = s.rfind('_'); s = lower(cut == std::string::npos ? s : s.substr(cut + 1)); sho.where[i] = -1;
        for (int k = 0; k < 17; k++) if (s == lower(CARRIED[k].name)) { sho.where[i] = k; named |= 1 << k; }
    }
    if (named != 0x1FFFF) { dragLine("shoulder: part names not found (first: \"%s\"), using the usual order", first.c_str()); for (int i = 0; i < 17; i++) sho.where[i] = i; }
    else dragLine("shoulder: 17 named parts, first %s", first.c_str());
    sho.ok = true; return true;
}
static bool shoulderPull(u32 me, u32 g, u32 now) {
    std::vector<u32> parts = bodyParts(g); u32 rag = rd32(g + G_RAGDOLL);
    if (sho.rag != rag || !sho.since) shoulderStart(rag, parts, now);
    if (!sho.ok || parts.size() != 17) return false;
    V3 s = rdv(me + G_POS); s = {s.x / 100, s.y / 100, s.z / 100 - sh_floor};
    float yaw = (float)(rd32(me + 0xA4) & 0xFFFF) * 6.2831853f / 65536;
    if (!sho.n || now - sho.at[(sho.n - 1) & 15] >= 8) { sho.pos[sho.n & 15] = s; sho.yaw[sho.n & 15] = yaw; sho.at[sho.n & 15] = now; sho.n++; }
    V3 move = {0, 0, 0}; float spin = 0;                      // how Sam moves and turns, so that the body keeps up
    if (sho.n > 9) {
        int old = (sho.n - 9) & 15; float dt = (now - sho.at[old]) / 1000.0f;
        if (dt > 0.03f) { V3 d = sub(s, sho.pos[old]); move = {d.x / dt, d.y / dt, d.z / dt}; spin = turnBy(yaw - sho.yaw[old]) / dt; if (len(move) > 6) move = {0, 0, 0}; if (std::fabs(spin) > 12) spin = 0; }
    }
    float want = std::min(1.0f, std::sqrt(move.x * move.x + move.y * move.y)), by = std::min(0.1f, (sho.last ? now - sho.last : 0) / 400.0f); sho.last = now;
    sho.walk += std::max(-by, std::min(by, want - sho.walk));                          // 0.4 s from standing to walking and back
    if (sh_heave && !sho.thrown) {
        float t; u32 id = playingNow(me, t);
        if (id == THROWSAM) sho.lost = 0; else { if (!sho.lost) sho.lost = now; if (now - sho.lost > 100) { dragLine("throw: Sam does something else, the body flies at once"); sh_heave = false; sh_throw = true; } t = -1; }
        if (t >= THROW_FREE) { dragLine("throw: let go at %.2f s, core at most %.2f m from its path", t, sho.putWorst); sh_heave = false; sh_throw = true; sh_toss = 1.f; }
        if (sh_heave) {
            sh_throw = false; if (t < 0) return true; Q4 face = {std::cos(yaw / 2), 0, 0, std::sin(yaw / 2)};
            for (int i = 0; i < 17; i++) {
                u32 b = parts[i]; int id = sho.where[i]; V3 a, a2; Q4 q, q2; heaveAt(t, id, a, q); heaveAt(t + .05f, id, a2, q2); a = turned(face, a); a2 = turned(face, a2); q = qmul(face, q); q2 = qmul(face, q2);
                bool core = !strncmp(CARRIED[id].name, "Hips", 4) || !strncmp(CARRIED[id].name, "Spine", 5); float hold = core ? 1.f : firm(CARRIED[id].name) ? .4f : .04f;
                V3 way = sub({s.x + a.x, s.y + a.y, s.z + a.z}, rdv(b + P_CENTER)), step = sub(a2, a), was = rdv(b + P_LINEAR), wasTurn = rdv(b + P_ANGULAR); if (core && t > .1f) sho.putWorst = std::max(sho.putWorst, len(way));
                V3 go = {way.x * 12 + step.x * 20 + move.x - spin * a.y, way.y * 12 + step.y * 20 + move.y + spin * a.x, way.z * 12 + step.z * 20 + move.z}; float v = len(go), cut = v > 8 ? 8 / v : 1;
                wrv(b + P_LINEAR, {was.x + (go.x * cut - was.x) * hold, was.y + (go.y * cut - was.y) * hold, was.z + (go.z * cut - was.z) * hold});
                Q4 n = {rdf(b + P_TURN + 12), rdf(b + P_TURN), rdf(b + P_TURN + 4), rdf(b + P_TURN + 8)}; float unit = n.w*n.w + n.x*n.x + n.y*n.y + n.z*n.z; if (unit < .9f || unit > 1.1f) continue;
                auto rate = [](Q4 to, Q4 from, float k) { Q4 e = qmul(to, {from.w, -from.x, -from.y, -from.z}); if (e.w < 0) e = {-e.w, -e.x, -e.y, -e.z}; float h = std::sqrt(e.x*e.x + e.y*e.y + e.z*e.z), f = h > 1e-4f ? 2 * std::atan2(h, e.w) / h * k : 0; return V3{e.x * f, e.y * f, e.z * f}; };
                V3 r = rate(q, n, 12), r2 = rate(q2, q, 20); r = {r.x + r2.x, r.y + r2.y, r.z + r2.z + spin}; float z = len(r); if (z > 14) r = {r.x * 14 / z, r.y * 14 / z, r.z * 14 / z};
                wrv(b + P_ANGULAR, {wasTurn.x + (r.x - wasTurn.x) * hold, wasTurn.y + (r.y - wasTurn.y) * hold, wasTurn.z + (r.z - wasTurn.z) * hold});
            }
            return true;
        }
    }
    if (sh_throw && !sho.thrown) { sh_throw = false; sho.thrown = now; sh_ended = true; dragLine("shoulder: thrown, Sam %.1f m/s", len(move)); }
    ghostOn = !sho.thrown; if (ghostOn) for (int i = 0; i < 17; i++) ghost[i] = parts[i];
    if (sho.thrown) {                                          // a push for a moment, then he flies; he counts as held until he has landed
        u32 fly = now - sho.thrown;
        if (fly < 120) for (u32 b : parts) { wrv(b + P_LINEAR, {std::cos(yaw) * 4.5f + move.x, std::sin(yaw) * 4.5f + move.y, sh_toss}); wrv(b + P_ANGULAR, {0, 0, 0}); }
        else if (fly > 2500 || (fly > 500 && len(rdv(parts[0] + P_LINEAR)) < 0.4f)) { dragLine("shoulder: landed after %.1f s, %.1f m from Sam", fly / 1000.0f, len(sub(rdv(parts[0] + P_CENTER), s))); cLetGo("thrown"); sh_toss = 2.2f; }
        return true;
    }
    if (sh_pickAsk) { sh_throw = false; if (sh_pickWay < 0) pickChoose(parts, s, yaw); return true; }      // he lies where he is until Sam's move begins
    if (sh_pick) {
        sh_throw = false; int w = sh_pickWay; float t; u32 id = playingNow(me, t); bool on = w >= 0 && id == PICKUPS[w].id;
        if (on) sho.lost = 0; else { if (!sho.lost) sho.lost = now; if (now - sho.lost > 150) { dragLine("pickup: Sam does something else, the body goes up by itself"); sh_pick = false; sho.since = now; } }
        if (on) {
            Q4 face = {std::cos(yaw / 2), 0, 0, std::sin(yaw / 2)};
            for (int i = 0; i < 17; i++) {
                u32 b = parts[i]; int id = sho.where[i]; V3 a, a2; Q4 q, q2; pickAt(w, t, id, a, q); pickAt(w, t + .05f, id, a2, q2); a = turned(face, a); a2 = turned(face, a2); q = qmul(face, q); q2 = qmul(face, q2);
                bool core = !strncmp(CARRIED[id].name, "Hips", 4) || !strncmp(CARRIED[id].name, "Spine", 5); float hold = (core ? 1.f : firm(CARRIED[id].name) ? .4f : .04f) * std::min(1.f, .1f + t / .5f);
                V3 way = sub({s.x + a.x, s.y + a.y, s.z + a.z}, rdv(b + P_CENTER)), step = sub(a2, a), was = rdv(b + P_LINEAR), wasTurn = rdv(b + P_ANGULAR); if (core && t > PICKUPS[w].touch) sho.putWorst = std::max(sho.putWorst, len(way));
                V3 go = {way.x * 12 + step.x * 20 + move.x - spin * a.y, way.y * 12 + step.y * 20 + move.y + spin * a.x, way.z * 12 + step.z * 20 + move.z}; float v = len(go), cut = v > 8 ? 8 / v : 1;
                wrv(b + P_LINEAR, {was.x + (go.x * cut - was.x) * hold, was.y + (go.y * cut - was.y) * hold, was.z + (go.z * cut - was.z) * hold});
                Q4 n = {rdf(b + P_TURN + 12), rdf(b + P_TURN), rdf(b + P_TURN + 4), rdf(b + P_TURN + 8)}; float unit = n.w*n.w + n.x*n.x + n.y*n.y + n.z*n.z; if (unit < .9f || unit > 1.1f) continue;
                auto rate = [](Q4 to, Q4 from, float k) { Q4 e = qmul(to, {from.w, -from.x, -from.y, -from.z}); if (e.w < 0) e = {-e.w, -e.x, -e.y, -e.z}; float h = std::sqrt(e.x*e.x + e.y*e.y + e.z*e.z), f = h > 1e-4f ? 2 * std::atan2(h, e.w) / h * k : 0; return V3{e.x * f, e.y * f, e.z * f}; };
                V3 r = rate(q, n, 12), r2 = rate(q2, q, 20); r = {r.x + r2.x, r.y + r2.y, r.z + r2.z + spin}; float z = len(r); if (z > 14) r = {r.x * 14 / z, r.y * 14 / z, r.z * 14 / z};
                wrv(b + P_ANGULAR, {wasTurn.x + (r.x - wasTurn.x) * hold, wasTurn.y + (r.y - wasTurn.y) * hold, wasTurn.z + (r.z - wasTurn.z) * hold});
            }
        }
        if (sh_pick) return true;
    }
    if (sh_put) {                                              // every part follows Blacklist's own way down, seen from where Sam really is
        float t; u32 id = playingNow(me, t); if (!sh_putSam) t = (now - sh_putAt) / 1000.f;
        else if (id == PUTSAM) sho.lost = 0; else { if (!sho.lost) sho.lost = now; if (now - sho.lost > 150) { dragLine("put-down: Sam does something else, the body drops"); sh_put = false; cLetGo("put-down interrupted"); return true; } t = -1; }
        if (t >= PUT_FREE) { dragLine("put-down: done, furthest part on the way %.2f m, hips %.2f m above the floor", sho.putWorst, rdv(parts[0] + P_CENTER).z - s.z); sh_put = false; cLetGo("put down"); return true; }
        if (t < 0) return true;
        Q4 face = {std::cos(yaw / 2), 0, 0, std::sin(yaw / 2)};
        for (int i = 0; i < 17; i++) {
            u32 b = parts[i]; int id = sho.where[i]; V3 a, a2; Q4 q, q2; putAt(t, id, a, q); putAt(t + .05f, id, a2, q2); a = turned(face, a); a2 = turned(face, a2); q = qmul(face, q); q2 = qmul(face, q2);
            bool core = !strncmp(CARRIED[id].name, "Hips", 4) || !strncmp(CARRIED[id].name, "Spine", 5); float hold = (core ? 1.f : .4f) * std::min(1.f, (PUT_FREE - t) / .3f + .1f);
            V3 way = sub({s.x + a.x, s.y + a.y, s.z + a.z}, rdv(b + P_CENTER)), step = sub(a2, a), was = rdv(b + P_LINEAR), wasTurn = rdv(b + P_ANGULAR); if (core && t > .4f) sho.putWorst = std::max(sho.putWorst, len(way));
            V3 go = {way.x * 12 + step.x * 20 + move.x - spin * a.y, way.y * 12 + step.y * 20 + move.y + spin * a.x, way.z * 12 + step.z * 20 + move.z}; float v = len(go), cut = v > 7 ? 7 / v : 1;
            wrv(b + P_LINEAR, {was.x + (go.x * cut - was.x) * hold, was.y + (go.y * cut - was.y) * hold, was.z + (go.z * cut - was.z) * hold});
            Q4 n = {rdf(b + P_TURN + 12), rdf(b + P_TURN), rdf(b + P_TURN + 4), rdf(b + P_TURN + 8)}; float unit = n.w*n.w + n.x*n.x + n.y*n.y + n.z*n.z; if (unit < .9f || unit > 1.1f) continue;
            auto rate = [](Q4 to, Q4 from, float k) { Q4 e = qmul(to, {from.w, -from.x, -from.y, -from.z}); if (e.w < 0) e = {-e.w, -e.x, -e.y, -e.z}; float h = std::sqrt(e.x*e.x + e.y*e.y + e.z*e.z), f = h > 1e-4f ? 2 * std::atan2(h, e.w) / h * k : 0; return V3{e.x * f, e.y * f, e.z * f}; };
            V3 w = rate(q, n, 12), w2 = rate(q2, q, 20); w = {w.x + w2.x, w.y + w2.y, w.z + w2.z + spin}; float z = len(w); if (z > 12) w = {w.x * 12 / z, w.y * 12 / z, w.z * 12 / z};
            wrv(b + P_ANGULAR, {wasTurn.x + (w.x - wasTurn.x) * hold, wasTurn.y + (w.y - wasTurn.y) * hold, wasTurn.z + (w.z - wasTurn.z) * hold});
        }
        return true;
    }
    if (sho.walk > .02f) sho.stood = 0; else if (!sho.stood) sho.stood = now;
    Q4 look = {std::cos(yaw / 2), 0, 0, std::sin(yaw / 2)}; Anchor a = {}; if (!fit.ok) fitParts();
    bool seen = clockAnchor(me, sho.walk > .5f, move, yaw, now, a); if (seen) { V3 v = turned(look, a.at); a.at = {s.x + v.x, s.y + v.y, s.z + v.z}; a.turn = qmul(look, a.turn); }
    sho.follow = seen && fit.ok ? std::min(1.f, sho.follow + by * .8f) : std::max(0.f, sho.follow - by * .8f);
    V3 goals[17];
    float walk = sho.walk, c = std::cos(yaw), n = std::sin(yaw), t = (now - sho.since) / 1000.0f;
    float top = std::min(9.0f, 2 + 5 * t), topTurn = std::min(14.0f, 4 + 8 * t); Q4 face = {std::cos(yaw / 2), 0, 0, std::sin(yaw / 2)}; float worst = 0; const char *who = "";
    for (int i = 0; i < 17; i++) {
        u32 b = parts[i]; auto &k = CARRIED[sho.where[i]]; float hold = firm(k.name);
        int id = sho.where[i]; V3 rest = {0, 0, 0}; Q4 restTurn = {1, 0, 0, 0};
        if (seen && fit.ok) { V3 v = turned(a.turn, mixAt(fit.rel[0][id], fit.rel[1][id], sho.walk)), m = turned(look, {sh_fwd, sh_right, sh_up}); rest = {a.at.x + v.x + m.x, a.at.y + v.y + m.y, a.at.z + v.z + m.z}; restTurn = qmul(a.turn, mixTurn(fit.spin[0][id], fit.spin[1][id], sho.walk)); }
        V3 was = rdv(b + P_LINEAR), wasTurn = rdv(b + P_ANGULAR);
        if (!hold) { V3 at = rdv(b + P_CENTER), with = {move.x - spin * (at.y - s.y), move.y + spin * (at.x - s.x), move.z}, rel = sub(was, with); float fast = len(rel), most = 1.8f;
            if (sho.settled && fast > most) { float k = most / fast; was = {with.x + rel.x * k, with.y + rel.y * k, with.z + rel.z * k}; wrv(b + P_LINEAR, was); fast = most; } sho.swing = std::max(sho.swing, fast); if (partAsleep(b)) sho.asleep++; float w = len(wasTurn); float mostTurn = sho.settled ? 5 : 10; if (w > mostTurn) wrv(b + P_ANGULAR, {wasTurn.x * mostTurn / w, wasTurn.y * mostTurn / w, wasTurn.z * mostTurn / w}); continue; }      // hangs freely; only wild spinning is held back
        float l[3], q[4], dot = 0, size = 0;
        for (int j = 0; j < 3; j++) l[j] = k.at[0][j] + (k.at[1][j] - k.at[0][j]) * walk;
        for (int j = 0; j < 4; j++) dot += k.turn[0][j] * k.turn[1][j];
        for (int j = 0; j < 4; j++) { q[j] = k.turn[0][j] * (1 - walk) + k.turn[1][j] * walk * (dot < 0 ? -1 : 1); size += q[j] * q[j]; }
        size = std::sqrt(size); l[0] += sh_fwd; l[1] += sh_right; l[2] += sh_up;
        V3 arm = {l[0] * c - l[1] * n, l[0] * n + l[1] * c, l[2]}, goal = {s.x + arm.x, s.y + arm.y, s.z + arm.z}; float fw = seen && fit.ok ? sho.follow : 0;
        if (fw > 0) { V3 d = sub(rest, goal); sho.sway = std::max(sho.sway, id ? 0 : len(d)); goal = {goal.x + d.x * fw, goal.y + d.y * fw, goal.z + d.z * fw}; }
        goals[i] = goal; V3 way = sub(goal, rdv(b + P_CENTER));
        V3 with = {move.x - spin * arm.y, move.y + spin * arm.x, move.z};
        if (fw > 0 && sho.heldN > 6) {                         // locked to the bones: keep up with how this part's own place moves
            int old = (sho.heldN - 6) & 15; float dt = (now - sho.heldAt[old]) / 1000.f; V3 d = sub(goal, sho.held[old][i]);
            if (dt > .03f && dt < .3f && len(d) / dt < 7) with = {with.x + (d.x / dt - with.x) * fw, with.y + (d.y / dt - with.y) * fw, with.z + (d.z / dt - with.z) * fw};
        }
        V3 go = {way.x * 12 + with.x, way.y * 12 + with.y, way.z * 12 + with.z};
        float v = len(go), cut = v > top ? top / v : 1; go = {go.x * cut, go.y * cut, go.z * cut};
        wrv(b + P_LINEAR, {was.x + (go.x - was.x) * hold, was.y + (go.y - was.y) * hold, was.z + (go.z - was.z) * hold});
        if (len(way) > worst) { worst = len(way); who = k.name; }
        Q4 now4 = {rdf(b + P_TURN + 12), rdf(b + P_TURN), rdf(b + P_TURN + 4), rdf(b + P_TURN + 8)}; float unit = now4.w*now4.w + now4.x*now4.x + now4.y*now4.y + now4.z*now4.z;
        V3 w = {0, 0, 0};
        if (unit > 0.9f && unit < 1.1f) {
            Q4 want = qmul(face, {q[0] / size, q[1] / size, q[2] / size, q[3] / size}); if (fw > 0) { float d = want.w*restTurn.w + want.x*restTurn.x + want.y*restTurn.y + want.z*restTurn.z, g = d < 0 ? -fw : fw; want = flat({want.w*(1-fw) + restTurn.w*g, want.x*(1-fw) + restTurn.x*g, want.y*(1-fw) + restTurn.y*g, want.z*(1-fw) + restTurn.z*g}); }
            Q4 e = qmul(want, {now4.w, -now4.x, -now4.y, -now4.z}); if (e.w < 0) e = {-e.w, -e.x, -e.y, -e.z};
            float h = std::sqrt(e.x*e.x + e.y*e.y + e.z*e.z), a = 2 * std::atan2(h, e.w), f = h > 1e-4f ? a / h * 12 : 0; w = {e.x * f, e.y * f, e.z * f + spin};
            float z = len(w); if (z > topTurn) w = {w.x * topTurn / z, w.y * topTurn / z, w.z * topTurn / z};
        } else if (i == 0 && now - sho.logAt >= 3000) dragLine("shoulder: part rotation not where expected (%.2f)", unit);
        wrv(b + P_ANGULAR, {wasTurn.x + (w.x - wasTurn.x) * hold, wasTurn.y + (w.y - wasTurn.y) * hold, wasTurn.z + (w.z - wasTurn.z) * hold});
    }
    int hip = 0; for (int i = 0; i < 17; i++) if (!strcmp(CARRIED[sho.where[i]].name, "Hips")) hip = i;
    V3 away = sub(goals[hip], rdv(parts[hip] + P_CENTER)); float gap = len(away); if (gap < .15f && t > 1) sho.settled = true;
    if (sho.settled && gap > .6f && gap < 6) { if (!sho.farSince) sho.farSince = now; } else sho.farSince = 0;
    if (sho.farSince && now - sho.farSince > 500) {
        bool ok = true, place = true; for (u32 b : parts) { V3 a0 = rdv(b + P_PLACE), a1 = rdv(b + P_CENTER), a2 = rdv(b + P_BEFORE); if (len(sub(a0, a1)) > .6f) place = false; if (len(sub(a1, a2)) > .6f) ok = false; }
        static bool told = false; if (!told && !(ok && place)) { told = true; for (int i = 0; i < 17; i += 8) { u32 b = parts[i]; std::string l; char t[40]; for (u32 o = 0xC0; o < 0x160; o += 4) { snprintf(t, sizeof t, o & 15 ? " %.3f" : " | %.3f", rdf(b + o)); l += t; if ((o & 0x3C) == 0x3C) { dragLine("  part %d up to +%X:%s", i, o, l.c_str()); l.clear(); } } } }
        if (ok) for (u32 b : parts) { for (u32 o : {P_PLACE, P_BEFORE, P_CENTER}) if (place || o != P_PLACE) { V3 p = rdv(b + o); wrv(b + o, {p.x + away.x, p.y + away.y, p.z + away.z}); } wrv(b + P_LINEAR, move); wrv(b + P_ANGULAR, {0, 0, 0}); }
        dragLine("shoulder: left behind by %.2f m, %s", gap, ok ? "brought back" : "but his parts are not laid out as expected"); sho.farSince = 0; sho.brought++;
    }
    if (!sho.heldN || now - sho.heldAt[(sho.heldN - 1) & 15] >= 8) {
        int k = sho.heldN & 15; sho.heldAt[k] = now;
        for (int i = 0; i < 17; i++) if (firm(CARRIED[sho.where[i]].name)) sho.held[k][i] = goals[i];
        sho.heldN++;
    }
    if (t > 1.5f && worst > sho.worst) { sho.worst = worst; sho.who = who; }
    if (now - sho.logAt >= 3000) { sho.logAt = now; dragLine("shoulder: furthest part from its place now %.2f m (%s), worst %.2f m (%s), %s, limbs up to %.1f m/s, Sam %.1f m/s, %s, sway %.2f m", worst, who, sho.worst, sho.who ? sho.who : "-", sh_limp ? "limp" : "stiff", sho.swing, len(move), sho.follow > .9f ? "on his shoulders" : "FIXED PLACE", sho.sway); dragLine("  move %08X at %.2f s%s, last unknown move %08X, limbs asleep %d times, shoulders of %08X", clk.id, clk.t, MOVES[clk.move].id == clk.id ? "" : " (not ours)", clk.unknown, sho.asleep, MOVES[clk.move].id); sho.asleep = 0; sho.worst = sho.swing = sho.sway = 0; }
    return true;
}
