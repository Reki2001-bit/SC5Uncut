// Body dragging: bodies are Havok ragdolls, and the game stores where each of their parts is and how fast it moves.
#include <algorithm>
#include <cstdarg>
bool wr8(u32 a, int v);
void setRagdoll(u32 guard, int mode, int physics);   // done by the game's own code, on its own thread
bool ragdollReady();                                 // false: the switch was not found, only dead bodies can be dragged
static volatile u32 heldRag = 0;                     // ragdoll of the living guard in Sam's hand
static volatile long refused = 0, refusedMode = 0;   // the game wanted to steer him by his animation

struct V3 { float x, y, z; };
static V3 rdv(u32 a) { return {rdf(a), rdf(a + 4), rdf(a + 8)}; }
static void wrf(u32 a, float f) { u32 v; memcpy(&v, &f, 4); wr32(a, v); }
static void wrv(u32 a, V3 v) { wrf(a, v.x); wrf(a + 4, v.y); wrf(a + 8, v.z); }
static V3 sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static float len(V3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }

static const u32 RIGID_VT = 0x010E66C4, INSTANCE_VT = 0x010FC54C;
static const u32 P_WORLD = 0x08, P_TYPE = 0xA8, P_IDLE = 0xAA, P_CENTER = 0x100, P_LINEAR = 0x180, P_ANGULAR = 0x190;
static const u32 G_POS = 0x94, G_RAGDOLL = 0x29C, G_HEALTH = 0x55C, G_STATUS = 0x680, G_PHYSICS = 0x53, G_REVERT = 0x3C, G_BLEND = 0x2BC;
static const u32 DOWN_BIT = 0x00800000, R_MODE = 0x2C, LIMP_PHYSICS = 10;

static std::vector<u32> bodyParts(u32 guard) {       // empty unless he is limp
    std::vector<u32> out;
    if (rd32(guard) != GUARD_VT) return out;
    u32 rag = rd32(guard + G_RAGDOLL), inst = rag ? rd32(rag + 0x150) : 0;
    if (!inst || rd32(inst) != INSTANCE_VT) return out;
    u32 list = rd32(inst + 8), n = rd32(inst + 12);
    if (n < 10 || n > 40) return out;
    for (u32 i = 0; i < n; i++) {
        u32 b = rd32(list + i * 4);
        int t = rd32(b) == RIGID_VT && rd32(b + P_WORLD) ? rd8(b + P_TYPE) : 0;
        if (t < 1 || t > 5) return {};               // not moved by physics
        out.push_back(b);
    }
    return out;
}
static bool guardAlive(u32 g) { return (int)rd32(g + G_HEALTH) > 0; }
static bool guardDown(u32 g) { return !guardAlive(g) || (rd32(g + G_STATUS) & DOWN_BIT) || rd8(g + G_PHYSICS) == (int)LIMP_PHYSICS; }
static bool partAsleep(u32 b) { return rdf(b + P_CENTER + 12) == 0; }

// beside Sam's hip, turning with him, in metres (0 = right hand, 1 = left hand)
static V3 handAt(u32 me, int side) {
    V3 s = rdv(me + G_POS);
    float yaw = (float)(rd32(me + 0xA4) & 0xFFFF) * 6.2831853f / 65536, k = side ? -0.33f : 0.33f;
    return {s.x / 100 - std::sin(yaw) * k, s.y / 100 + std::cos(yaw) * k, s.z / 100 - 0.15f};
}

struct Drag {
    u32 part, owner, grabbedAt, lastDown;
    int side, landedMode; long refusedBefore;
    V3 past[16]; u32 pastTime[16]; int pastCount;
    std::map<u32, u32> limp;                         // bodies, and since when
};
static Drag drag;
static volatile bool dragging = false, bodyNear = false;

// what happened, for conviction_uncut.log
struct DragLog { std::string state; float lag; };
static DragLog dlog;
static void dragLine(const char *format, ...) {
    char b[240]; int n = snprintf(b, sizeof b, "[%.1f] ", ticks() / 1000.0);
    va_list v; va_start(v, format); vsnprintf(b + n, sizeof b - n, format, v); va_end(v);
    logLine(b);
}
static void logEnd(const char *why) {
    if (!drag.part) return;
    bool alive = rd32(drag.owner) == GUARD_VT && guardAlive(drag.owner);
    dragLine("drag end: %s, after %.1f s, %s, furthest from the hand %.2f m, Sam: %s", why, (ticks() - drag.grabbedAt) / 1000.0,
             alive ? "alive" : "dead", dlog.lag, dlog.state.c_str());
}
#include "shoulder.h"
static void letGo(const char *why) {
    logEnd(why); if (shoulder) sh_ended = true; shoulder = false; sh_throw = false; sho.since = 0; sh_put = false; sh_pick = sh_pickAsk = sh_heave = false; ghostOn = false;
    heldRag = 0;                                     // from here on the game may steer him again
    if (drag.part && drag.landedMode && rd32(drag.owner) == GUARD_VT && guardAlive(drag.owner)) setRagdoll(drag.owner, drag.landedMode, 1);
    drag.part = drag.owner = 0; drag.landedMode = 0; dragging = bodyNear = false;
}
static void forgetBodies() {
    if (shoulder) sh_ended = true;
    shoulder = sh_throw = sh_put = sh_pick = sh_pickAsk = sh_heave = sho.thrown = false; ghostOn = false; logEnd("Sam is gone (loading?)"); heldRag = 0; drag.part = drag.owner = 0; drag.landedMode = 0; drag.limp.clear(); dragging = bodyNear = false; }

// every few milliseconds; pressed = the drag key was just pressed
static void bodyStep(u32 me, const std::vector<u32> &all, bool pressed) {
    u32 now = ticks();
    for (u32 g : all) {
        std::vector<u32> p = bodyParts(g);
        if (p.empty()) { drag.limp.erase(g); continue; }
        if (!drag.limp.count(g)) drag.limp[g] = now;
        // resting bodies fall asleep within a moment, and then ignore any pull
        if (cfg.dragLiving || !guardAlive(g)) for (u32 b : p) if ((rd32(b + P_IDLE) & 0xFFFF) || (rd32(b + P_IDLE + 2) & 0xFFFF)) wr32(b + P_IDLE, 0);
    }
    V3 cm = rdv(me + G_POS), s = {cm.x / 100, cm.y / 100, cm.z / 100};
    u32 m = rd32(me + 0x728); std::string state = m ? className(rd32(m + 0x30)) : "";
    dlog.state = state;
    bool climbing = state.compare(0, 3, "Geo") == 0;
    bool busy = state.find("HumanShield") != std::string::npos || state.find("Interrogat") != std::string::npos || state == "BrutalizeEnemyState" || (climbing && !cfg.dragClimb);

    if (drag.part && (pressed || busy)) { letGo(pressed ? "button" : "Sam is busy"); return; }
    if (!drag.part) {
        u32 part = 0, owner = 0; float best = 2.0f;
        if (!busy) for (auto &k : drag.limp) {
            if (guardAlive(k.first) && (!cfg.dragLiving || !ragdollReady() || (!guardDown(k.first) && now - k.second > 1000))) continue;
            for (u32 b : bodyParts(k.first)) {
                float d = len(sub(rdv(b + P_CENTER), s));
                if (d < best && !partAsleep(b)) { best = d; part = b; owner = k.first; }
            }
        }
        bodyNear = part != 0;
        if (!pressed || !part) return;
        V3 p = rdv(part + P_CENTER);
        drag.part = part; drag.owner = owner; drag.grabbedAt = drag.lastDown = now; drag.pastCount = 0;
        drag.side = len(sub(p, handAt(me, 0))) <= len(sub(p, handAt(me, 1))) ? 0 : 1;
        drag.landedMode = 0; drag.refusedBefore = refused;
        dragging = true; dlog.lag = 0;
        dragLine("drag start: %s guard, %.2f m away, %s hand, ragdoll mode %d, Sam: %s", guardAlive(owner) ? "living" : "dead", best,
                 drag.side ? "left" : "right", rd8(rd32(owner + G_RAGDOLL) + R_MODE), state.c_str());
        if (guardAlive(owner)) {
            heldRag = rd32(owner + G_RAGDOLL);
            if (rd8(heldRag + R_MODE) != 3) { drag.landedMode = 2; setRagdoll(owner, 3, LIMP_PHYSICS); }   // he had already stiffened
        }
    }
    u32 g = drag.owner;
    if (!drag.limp.count(g) || rd32(drag.part) != RIGID_VT) { letGo("body is gone or no longer limp"); return; }
    if (guardAlive(g) && !cfg.dragLiving) { letGo("living guards were switched off"); return; }
    V3 at = rdv(drag.part + P_CENTER);
    if (!(len(sub(at, s)) < cfg.dragDistance)) { letGo("too far away"); return; }
    if (guardAlive(g)) {                             // keep him limp for as long as he is held
        if (refused != drag.refusedBefore && !drag.landedMode) drag.landedMode = refusedMode ? (int)refusedMode : 2;
        int walk = rd8(g + G_PHYSICS);
        if (drag.landedMode && (walk == 1 || walk == 2)) wr8(g + G_PHYSICS, LIMP_PHYSICS);
        float left = rdf(g + G_REVERT), full = rdf(g + G_BLEND);
        if (left > 0 && full > 0 && full < 5) wrf(g + G_REVERT, full);      // the timer for getting up
        if (guardDown(g) || left > 0 || now - drag.limp[g] < 1000) drag.lastDown = now;
        else if (now - drag.lastDown > 200) { letGo("he got up"); return; }
    } else { heldRag = 0; drag.landedMode = 0; }
    if (shoulder) { if (shoulderPull(me, g, now)) return; } else sho.since = 0;
    // follow the hand, and match its speed so that the body does not lag behind
    V3 goal = handAt(me, drag.side), move = {0, 0, 0};
    if (!drag.pastCount || now - drag.pastTime[(drag.pastCount - 1) & 15] >= 8) {
        drag.past[drag.pastCount & 15] = goal; drag.pastTime[drag.pastCount & 15] = now; drag.pastCount++;
    }
    if (drag.pastCount > 12) {
        int old = (drag.pastCount - 12) & 15; float dt = (now - drag.pastTime[old]) / 1000.0f;
        if (dt > 0.05f) { V3 d = sub(goal, drag.past[old]); move = {d.x / dt, d.y / dt, d.z / dt}; if (len(move) > 6) move = {0, 0, 0}; }
    }
    if (now - drag.grabbedAt > 1000) dlog.lag = std::max(dlog.lag, len(sub(goal, at)));
    V3 way = sub(goal, at), go = {way.x * 12 + move.x, way.y * 12 + move.y, way.z * 12 + move.z};
    float speed = len(go), cut = speed > 7 ? 7 / speed : 1;
    wrv(drag.part + P_LINEAR, {go.x * cut, go.y * cut, go.z * cut});
    wrv(drag.part + P_ANGULAR, {0, 0, 0});
}
