// Game logic. No Windows calls here: the plugin (or the test) provides these.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cctype>
#include <string>
#include <vector>
#include <map>
#include <set>

typedef uint32_t u32;
u32 rd32(u32 a);                       // 0 if unreadable
int rd16(u32 a);
int rd8(u32 a);                        // -1 if unreadable
bool wr32(u32 a, u32 v);
bool patch8(u32 a, int v);             // write one byte of game code
std::vector<u32> scanMem(const void *bytes, size_t n, bool writableOnly, u32 align);
void callThis(u32 func, u32 obj);
u32 ticks();
void sendKey(int vk, bool down);    // press or release a key for the game
void logLine(const char *s);

static const u32 SAM_VT = 0x00FFF134, GUARD_VT = 0x00FFDB2C;
static const u32 THROW_ADDR = 0x007530A0, DEFAULT_STATE_FUNC = 0x004DA5D4;

struct Input { bool key[256]; unsigned buttons; int lx, ly, rx, ry; bool foreground, drawing;
    bool noPad;                         // split screen: player 1 plays with the keyboard, every controller belongs to someone else
    int lt, rt;                         // triggers, 0 to 255
    unsigned buttons2; int lx2, ly2;    // split screen: player 2's controller
};

#include "config.h"

static float rdf(u32 a) { u32 v = rd32(a); float f; memcpy(&f, &v, 4); return f; }
static std::string rdstr(u32 a) {
    std::string s;
    for (int i = 0; i < 80; i++) { int c = rd8(a + i); if (c <= 0) break; s += (char)c; }
    return s;
}
static std::string lower(std::string s) { for (auto &c : s) c = (char)tolower((unsigned char)c); return s; }
static std::vector<u32> scanValue(u32 v) { return scanMem(&v, 4, true, 4); }

// ------------------------------------------------------------------ names
static u32 nameBase = 0;
static std::map<std::string, u32> ids;     // lower-case name -> index

static std::string nameOf(u32 i) {
    if (!i || i >= 0x40000) return "";
    u32 e = rd32(nameBase + i * 4);
    return e ? rdstr(e + 8) : "";
}
static std::string className(u32 o) {
    u32 c = o > 0x1000000 ? rd32(o + 0x24) : 0;
    return c ? nameOf(rd32(c + 0x20)) : "";
}
static bool findNameBase() {
    static const char s[] = "m_bEnableH2HReal";
    for (u32 hit : scanMem(s, sizeof s, false, 1))
        for (u32 slot : scanValue(hit - 8))
            for (u32 a = slot; a > slot - 0x100000; a -= 4) {
                u32 p = rd32(a);
                if (p && rdstr(p + 8) == "None") { nameBase = a; return true; }
            }
    return false;
}
static bool loadNames() {
    static const char *want[] = {"interrogatedropstate", "m_bgodmode", "m_binvincible", "binvisible"};
    if (nameBase && rdstr(rd32(nameBase) + 8) != "None") nameBase = 0;
    if (nameBase && ids.size() == 4) return true;
    if (!nameBase && !findNameBase()) return false;
    ids.clear();
    for (u32 i = 0; i < 0x40000 && ids.size() < 4; i++) {
        u32 e = rd32(nameBase + i * 4);
        if (!e) continue;
        int first = tolower(rd8(e + 8));
        if (first != 'i' && first != 'm' && first != 'b') continue;
        std::string n = lower(rdstr(e + 8));
        for (const char *w : want) if (n == w) ids[n] = i;
    }
    return true;
}

// ------------------------------------------------------------------ objects and flags
static std::vector<u32> objects(u32 vtable) {
    std::vector<u32> out;
    for (u32 o : scanValue(vtable)) {
        float x = rdf(o + 0x94);
        if (x != 0 && std::fabs(x) < 100000) out.push_back(o);
    }
    return out;
}
static int setBits(u32 vtable, u32 offset, u32 mask, bool on) {
    std::vector<u32> list = objects(vtable);
    for (u32 o : list) {
        u32 v = rd32(o + offset);
        wr32(o + offset, on ? (v | mask) : (v & ~mask));
    }
    return (int)list.size();
}
struct Flag { u32 offset, mask; };
static std::map<std::string, Flag> flags;

// which bit a packed on/off variable uses
static bool findFlag(const std::string &name, const std::set<std::string> &owners, Flag &out) {
    auto known = flags.find(name);
    if (known != flags.end()) { out = known->second; return true; }
    if (!ids.count(name)) return false;
    for (u32 a : scanValue(ids[name])) {
        u32 p = a - 0x20, c = rd32(p + 0x24), cls = rd32(p + 0x18);
        if (!c || !cls || nameOf(rd32(c + 0x20)) != "BoolProperty" || !owners.count(nameOf(rd32(cls + 0x20)))) continue;
        int offset = rd16(p + 0x3E);
        std::set<u32> same, pointed;
        for (u32 h : scanValue(cls)) {
            u32 q = h - 0x18;
            if (rd32(q + 0x24) == c && rd16(q + 0x3E) == offset) same.insert(q);
        }
        for (u32 q : same) { u32 nx = rd32(q + 0x2C); if (same.count(nx)) pointed.insert(nx); }
        for (u32 q : same) {
            if (pointed.count(q)) continue;
            int bit = 0;
            for (u32 cur = q; same.count(cur) && bit < 32; cur = rd32(cur + 0x2C), bit++)
                if (cur == p) {
                    out.offset = (u32)offset; out.mask = 1u << bit;
                    flags[name] = out;
                    return true;
                }
        }
    }
    return false;
}

// ------------------------------------------------------------------ features
static bool h2hOn = false, godOn = false, invisibleOn = false, invincibleOn = false;

static bool setH2H(bool on) { h2hOn = on; return setBits(SAM_VT, 0xA28, 0x2, on) > 0; }
static bool setNamed(bool &state, const char *name, const std::set<std::string> &owners, bool on) {
    Flag f;
    if (!findFlag(name, owners, f)) { logLine((std::string("could not find ") + name).c_str()); return false; }
    state = on;
    return setBits(SAM_VT, f.offset, f.mask, on) > 0;
}
static bool setGod(bool on) { return setNamed(godOn, "m_bgodmode", {"EPawn"}, on); }
static bool setInvincible(bool on) { return setNamed(invincibleOn, "m_binvincible", {"EPawn"}, on); }
static bool setInvisible(bool on) {
    return setNamed(invisibleOn, "binvisible", {"ESam", "EPlayerPawn", "EPawn", "Pawn", "Actor"}, on);
}

// ------------------------------------------------------------------ interrogation
static u32 sam = 0, sm = 0;
// Split screen (FusionFix) has two players in one game. The mod belongs to player 1.
static volatile bool g_split = false;                  // two players are on the screen (tips.h)
static volatile u32 g_firstSam = 0, g_secondSam = 0;   // the two characters, once known (split.h)
static int padOf(const std::string &ini, const char *key, int none) {      // GamepadPlayer1 or 2 in FusionFix's settings: 1 to 4, 0 = keyboard. Returns 0 to 3, or -1; none = without the setting
    std::string all = "\n" + lower(ini); size_t s = all.find("\n[splitscreen]"); if (s == std::string::npos) return none;
    size_t end = all.find("\n[", s + 2), k = all.find(std::string("\n") + key, s), e = k == std::string::npos ? k : all.find('=', k);
    if (e == std::string::npos || e > end || e > all.find('\n', k + 1)) return none;
    int n = atoi(all.c_str() + e + 1); return n >= 1 && n <= 4 ? n - 1 : -1;
}
static int firstPad(const std::string &ini) { return padOf(ini, "gamepadplayer1", -1); }
static int secondPad(const std::string &ini) { return padOf(ini, "gamepadplayer2", 0); }
static std::vector<u32> guards;
static u32 flagged = 0;                                // the guard being interrogated
static std::map<u32, u32> i_flags, i_flags2;          // guards the game may interrogate for the length of one press -> their own value (2 = for player 2)
static u32 flagged2 = 0;

static void unflagOf(std::map<u32, u32> &mine, const std::map<u32, u32> &other) {      // guards the other player is about to grab stay allowed
    for (auto &f : mine) if (rd32(f.first) == GUARD_VT && !other.count(f.first)) wr32(f.first + 0xA54, f.second);
    mine.clear();
}
static void unflag() { unflagOf(i_flags, i_flags2); flagged = 0; }
static void unflag2() { unflagOf(i_flags2, i_flags); flagged2 = 0; }
static bool samValid() {
    return sam && sm && rd32(sam) == SAM_VT && rd32(sam + 0x728) == sm && rd32(sm + 0x40) == sam;
}
static void findSam() {
    sam = sm = 0;
    std::vector<u32> all = objects(SAM_VT); if (u32 f = g_firstSam) if (std::find(all.begin(), all.end(), f) != all.end()) all.insert(all.begin(), f);
    for (u32 o : all) {
        u32 m = rd32(o + 0x728);
        if (m > 0x1000000 && rd32(m + 0x40) == o && className(rd32(m + 0x30)) != "") { sam = o; sm = m; return; }
    }
}
// The functions below mean player 1 unless they are given player 2's state machine or character.
static u32 secondSm() {                                // 0 = there is no player 2
    u32 o = g_split ? g_secondSam : 0, m = o && o != sam && rd32(o) == SAM_VT ? rd32(o + 0x728) : 0;
    return m > 0x1000000 && rd32(m + 0x40) == o ? m : 0;
}
static std::string samState(u32 m = 0) { if (!m) m = sm; return m ? className(rd32(m + 0x30)) : ""; }
static bool interrogating(u32 m = 0) {
    std::string n = samState(m);
    return n.find("Interrogat") != std::string::npos || n == "BrutalizeEnemyState";
}
static float guardFar(u32 g, u32 me = 0) {
    if (!me) me = sam;
    float dx = rdf(g + 0x94) - rdf(me + 0x94), dy = rdf(g + 0x98) - rdf(me + 0x98), dz = rdf(g + 0x9C) - rdf(me + 0x9C);
    return std::sqrt(dx*dx + dy*dy + dz*dz);
}
// A living guard Sam could reach. The game also keeps guards who are not in the level (yet, or any more): alive, with a place, but without this status bit
// (Linux log of 2026-12-29: all 267 real ones had it, none of the 21 others). And nobody is grabbed through a floor.
static const u32 HERE_BIT = 0x1000;
static bool guardHere(u32 o, u32 me = 0) {
    if (rd32(o) != GUARD_VT || (int)rd32(o + 0x55C) <= 0 || !(rd32(o + 0x680) & HERE_BIT)) return false;
    return std::fabs(rdf(o + 0x9C) - rdf((me ? me : sam) + 0x9C)) < 120;
}
static u32 nearestGuard(float reach, u32 me = 0) {                 // living ones only
    u32 best = 0;
    for (u32 o : guards) if (guardHere(o, me)) { float d = guardFar(o, me); if (d < reach) { best = o; reach = d; } }
    return best;
}
// The game's own grab decides which guard it takes, so everyone in reach is allowed: nobody is killed by mistake.
static int flagNear(float reach, u32 me = 0) {
    if (me) unflag2(); else unflag();
    std::map<u32, u32> &mine = me ? i_flags2 : i_flags, &other = me ? i_flags : i_flags2;
    for (u32 o : guards) if (guardHere(o, me) && guardFar(o, me) < reach) {
        auto had = other.find(o); u32 own = had != other.end() ? had->second : rd32(o + 0xA54); mine[o] = own; wr32(o + 0xA54, (own | 0x20) & ~0x10u);
    }
    return (int)mine.size();
}
static void release(const char *by, unsigned buttons, u32 m = 0, bool any = false) {      // any = also out of another state than walking
    if (rd8(DEFAULT_STATE_FUNC) != 0x8D || rd8(DEFAULT_STATE_FUNC + 1) != 0x41 || rd8(DEFAULT_STATE_FUNC + 2) != 0x2C) {
        logLine("release: game code differs"); return;
    }
    bool there = m || samValid(); if (!m) m = sm;
    if (there && (any || samState(m) == "InterrogateWalkState") && ids.count("interrogatedropstate")) {
        u32 old = rd32(m + 0x2C);
        wr32(m + 0x2C, ids["interrogatedropstate"]);
        callThis(DEFAULT_STATE_FUNC, m);
        wr32(m + 0x2C, old);
        char msg[80];
        snprintf(msg, sizeof msg, "released by %s (controller buttons %04X)", by, buttons);
        logLine(msg);
    }
}
static bool throwCodeOk() {
    static const int rest[] = {0x01, 0x83, 0xE0, 0x20, 0x33, 0x01};
    int first = rd8(THROW_ADDR);
    if (first != 0x33 && first != 0x8B) return false;
    for (int i = 0; i < 6; i++) if (rd8(THROW_ADDR + 1 + i) != rest[i]) return false;
    return true;
}

// A hit while interrogating (BrutalizeEnemyState) copies "let go afterwards" from the game mode when it begins: set for Archer and Kestrel, clear for Sam. xor eax,[esi+124h] -> mov eax,[esi+124h] always clears it.
static const u32 KEEP_ADDR = 0x00727F18;
static bool keepCodeOk() {
    static const int before[] = {0x8B, 0x80, 0xD4, 0x00, 0x00, 0x00}, rest[] = {0x86, 0x24, 0x01, 0x00, 0x00, 0x8B, 0xCE, 0x83, 0xE0, 0x01, 0x31, 0x86, 0x24, 0x01, 0x00, 0x00};
    int first = rd8(KEEP_ADDR); if (first != 0x33 && first != 0x8B) return false;
    for (int i = 0; i < 6; i++) if (rd8(KEEP_ADDR - 6 + i) != before[i]) return false;
    for (int i = 0; i < 16; i++) if (rd8(KEEP_ADDR + 1 + i) != rest[i]) return false;
    return true;
}
static void keepHolding() {
    static int told = -1; bool ok = keepCodeOk(); int b = cfg.keepHold ? 0x8B : 0x33;
    bool set = ok && (rd8(KEEP_ADDR) == b || patch8(KEEP_ADDR, b)); int now = !ok ? 0 : !set ? 1 : cfg.keepHold ? 2 : 3;
    if (now != told) { told = now; logLine(now == 0 ? "holding on after a hit: different game code, not changed" : now == 1 ? "holding on after a hit: could not be changed" : now == 2 ? "holding on after a hit: ON" : "holding on after a hit: OFF"); }
}

#include "body.h"
#include "screen.h"
