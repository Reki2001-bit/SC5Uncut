#include <cassert>
#include "core.h"
#include "soften.h"
static std::map<u32, unsigned char> M;
static u32 NOW = 1000; static std::vector<u32> calls; static std::string INI;
u32 ticks() { return NOW; }
void logLine(const char *s) { printf("  log: %s\n", s); }
int rd8(u32 a) { auto i = M.find(a); return i == M.end() ? -1 : i->second; }
u32 rd32(u32 a) { u32 v = 0; for (int i = 0; i < 4; i++) { int b = rd8(a+i); if (b < 0) return 0; v |= (u32)b << (8*i); } return v; }
int rd16(u32 a) { return rd8(a) | (rd8(a+1) << 8); }
static void put(u32 a, u32 v, int n = 4) { for (int i = 0; i < n; i++) M[a+i] = (v >> (8*i)) & 255; }
bool wr32(u32 a, u32 v) { put(a, v); return true; }
bool patch8(u32 a, int v) { M[a] = v; return true; }
static void (*DURING)() = NULL;            // runs in the middle of a memory search, like pump() in the plugin
std::vector<u32> scanMem(const void *p, size_t n, bool, u32 align) {
    if (DURING) DURING();
    std::vector<u32> out;
    for (auto &kv : M) {
        if (kv.first % align) continue;
        size_t i = 0; while (i < n && rd8(kv.first + i) == ((const unsigned char *)p)[i]) i++;
        if (i == n) out.push_back(kv.first);
    }
    return out;
}
static u32 SM = 0x2000000;
void callThis(u32 f, u32 o) { calls.push_back(rd32(o + 0x2C)); put(o + 0x30, 0x3200000); }
std::string readIniText() { return INI; }
static std::string SAVED; void saveSetting(const char *n, const std::string &v) { SAVED = std::string(n) + "=" + v; }
bool shadowsReady() { return true; }
static std::vector<std::pair<int,bool> > sent;
bool wr8(u32 a, int v) { M[a] = v; return true; }
static bool READY = true; bool ragdollReady() { return READY; }
struct Asked { u32 guard; int mode, physics; }; static std::vector<Asked> asked;
void setRagdoll(u32 g, int m, int p) { asked.push_back({g, m, p}); M[rd32(g + 0x29C) + 0x2C] = m; M[g + 0x53] = p; }
void sendKey(int k, bool d) { sent.push_back({k, d}); }

static const u32 BASE = 0x1100000;
static void name(u32 i, const char *s) { u32 e = 0x1200000 + i*64; put(BASE + i*4, e); put(e, 0); put(e+4, 0); for (size_t k = 0; k <= strlen(s); k++) M[e+8+k] = s[k]; }
static void cls(u32 at, u32 nameIdx) { put(at + 0x20, nameIdx); }
static void flt(u32 a, float f) { u32 v; memcpy(&v, &f, 4); put(a, v); }

int main() {
    const char *names[] = {"None","m_bEnableH2HReal","InterrogateDropState","m_bGodMode","m_bInvincible","binvisible",
        "MovementState","InterrogateWalkState","BoolProperty","EPawn","HumanShieldThrowState"};
    for (u32 i = 0; i < 11; i++) name(i, names[i]);
    cls(0x3000000, 6); cls(0x3100000, 7); cls(0x3300000, 10); cls(0x3400000, 8); cls(0x3500000, 9); cls(0x3600000, 2); put(0x3200000 + 0x24, 0x3600000);
    put(0x3050000 + 0x24, 0x3000000); put(0x3150000 + 0x24, 0x3100000); put(0x3350000 + 0x24, 0x3300000);
    const u32 S = 0x4000000, G1 = 0x5000000, G2 = 0x6000000;
    put(S, SAM_VT); flt(S+0x94, 1); flt(S+0x98, 0); flt(S+0x9C, 0); put(S+0x728, SM); put(S+0xA28, 0); put(S+0x680, 0);
    put(SM+0x40, S); put(SM+0x30, 0x3050000); put(SM+0x2C, 0); 
    for (u32 g : {G1, G2}) { put(g, GUARD_VT); flt(g+0x94, g == G1 ? 100 : 200); flt(g+0x98, 0); flt(g+0x9C, 0); put(g+0xA54, 0x02000000); put(g+0x680, 0x1000); }
    // m_bGodMode: the only BoolProperty at offset 0x680, so bit 0
    const u32 P = 0x7000000;
    put(P+0x20, 3); put(P+0x24, 0x3400000); put(P+0x18, 0x3500000); put(P+0x3E, 0x680, 2); put(P+0x2C, 0);
    const unsigned char code[] = {0x33,0x01,0x83,0xE0,0x20,0x33,0x01};
    for (int i = 0; i < 7; i++) M[THROW_ADDR+i] = code[i];
    const unsigned char keepCode[] = {0x8B,0x80,0xD4,0,0,0,0x33,0x86,0x24,1,0,0,0x8B,0xCE,0x83,0xE0,1,0x31,0x86,0x24,1,0,0};
    M[KEEP_ADDR-8] = 0x06; M[KEEP_ADDR-7] = 0x00;
    for (int i = 0; i < 23; i++) M[KEEP_ADDR-6+i] = keepCode[i];
    M[DEFAULT_STATE_FUNC] = 0x8D; M[DEFAULT_STATE_FUNC+1] = 0x41; M[DEFAULT_STATE_FUNC+2] = 0x2C;

    loadConfig("");
    Input in; memset(&in, 0, sizeof in); in.foreground = true; in.drawing = true;
    auto run = [&](int ms = 10) { NOW += ms; return step(in); };
    auto tap = [&](int k) { in.key[k] = true; std::string s = run(); in.key[k] = false; run(); return s; };

    std::string t = run(); assert(t == "");
    assert(rd8(KEEP_ADDR) == 0x8B);                                  // holding on after a hit: one byte, only with the setting and the right code
    cfg.keepHold = false; run(); assert(rd8(KEEP_ADDR) == 0x33); cfg.keepHold = true;
    M[KEEP_ADDR+5] = 9; run(); assert(rd8(KEEP_ADDR) == 0x33); M[KEEP_ADDR+5] = 0; run(); assert(rd8(KEEP_ADDR) == 0x8B);
    t = run(1900); assert(t == ""); t = run(200); assert(t.find("MOD MADE BY") == 0 && sam == 0);   // shows before any level
    NOW += 3000; run();
    assert(sam == S && guards.size() == 2); assert(rd32(S+0xA28) == 0);
    assert(run(1200) == ""); assert(run(1000) == "[F1] / HOLD {BACK}  SHOW CONTROLS");
    assert(run(4000) == "");
    {   // split screen: whose controller is it, and player 2's one must not change player 1's prompts
        std::string ff = "[GENERAL]\r\nX = 1\r\n[SPLITSCREEN]\r\nEnable = 1   // Restores\r\nGamepadPlayer1 = 0    // Gamepad of player 1 (1-4)\r\nGamepadPlayer2 = 1\r\n[2INSTANCESPLITSCREEN]\r\nGamepadPlayer1 = 3\r\n";
        assert(firstPad(ff) == -1); assert(firstPad("") == -1); assert(firstPad("[2INSTANCESPLITSCREEN]\nGamepadPlayer1=2\n") == -1); assert(firstPad("[SPLITSCREEN]\nEnable=1\n[A]\nGamepadPlayer1=2\n") == -1);
        assert(firstPad("[SPLITSCREEN]\nGamepadPlayer1 = 2 // x\n") == 1); assert(firstPad("[SplitScreen]\nGamepadPlayer2=1\nGamepadPlayer1=4") == 3); assert(firstPad("[SPLITSCREEN]\nGamepadPlayer1=9\n") == -1);
        in.lx = 30000; run(); assert(usingPad); in.lx = 0; in.noPad = true; run(); assert(!usingPad); in.noPad = false; run(); assert(!usingPad);
        g_firstSam = 0xDEAD0000; findSam(); assert(sam == S); g_firstSam = S; findSam(); assert(sam == S); g_firstSam = 0;
    }
    // interrogate mode
    for (u32 g : {G1, G2}) put(g+0x55C, 100);
    assert(run() == "[V] INTERROGATE");
    for (u32 g : {G1, G2}) put(g+0x680, 0); assert(run() == ""); { long n = sent.size(); in.key['V'] = true; run(); in.key['V'] = false; run(300); assert(!grabOn && (long)sent.size() == n); } for (u32 g : {G1, G2}) put(g+0x680, 0x1000);      // not in the level
    for (u32 g : {G1, G2}) flt(g+0x9C, 130); assert(run() == ""); for (u32 g : {G1, G2}) flt(g+0x9C, -130); assert(run() == ""); for (u32 g : {G1, G2}) flt(g+0x9C, 60); assert(run() == "[V] INTERROGATE"); for (u32 g : {G1, G2}) flt(g+0x9C, 0);      // another floor
    flt(G1+0x94, 201); flt(G2+0x94, 290); assert(run() == ""); 
    in.key['V'] = true; run(); assert(grabOn && rd32(G1+0xA54) == 0x02000020 && rd32(G2+0xA54) == 0x02000020 && sent.empty());   // both allowed: the game picks
    in.key['V'] = false; run(60); assert(sent.size() == 1 && sent[0].first == 'C' && sent[0].second); run(80); assert(sent.size() == 2 && !sent[1].second);
    run(500); assert(grabOn); run(500); assert(!grabOn && rd32(G1+0xA54) == 0x02000000 && rd32(G2+0xA54) == 0x02000000 && calls.empty());      // nothing came of it: all taken back
    put(G1+0x55C, 0); put(G2+0x55C, 0); sent.clear(); tap('V'); run(300); assert(!grabOn && sent.empty());                     // dead ones do not count
    put(G1+0x55C, 100); put(G2+0x55C, 100); flt(G1+0x94, 100); flt(G2+0x94, 200); sent.clear(); tap('V'); run(60); run(80); assert(sent.size() == 2);
    put(SM+0x30, 0x3150000);                       // grabbed him
    assert(run() == "[V] RELEASE");
    {   // the interrogation throw: its prompt, one press = one throw, the direction from the keys held or the stick
        assert(flagged == G1); flt(G1+0x94, 200); flt(G2+0x94, 20); run(); assert(flagged == G2);        // the game took the other one
        flt(G1+0x94, 100); flt(G2+0x94, 200); flagged = G1; run(); assert(flagged == G1); interCan = true; assert(run() == "[V] RELEASE\n[X] OR [X][X] THROW / FAR THROW"); int k = cfg.throwKey.key;
        in.key[k] = true; run(); assert(interAsk == 0); run(310); assert(interAsk == 9 && !interFar); interAsk = 0; run(); assert(interAsk == 0); in.key[k] = false; run();
        auto twice = [&](int gap) { in.key[k] = true; run(); in.key[k] = false; run(gap); in.key[k] = true; run(); in.key[k] = false; run(); };
        twice(150); assert(interAsk == 1 && interFar); interAsk = 0; interFar = false; run(1000); assert(interAsk == 0);        // twice = far, and only that
        in.key['W'] = true; twice(150); assert(interAsk == 1 && interFar); interAsk = 0; twice(600); assert(interAsk == 1 && !interFar); interAsk = 0; run(1000);
        in.key['W'] = false; in.key['D'] = true; twice(150); assert(interAsk == 3 && !interFar); interAsk = 0; in.key['D'] = false; run(1000);
        struct { int key, way; } d[] = {{'W', 1}, {'D', 3}, {'S', 5}, {'A', 7}};
        for (auto &x : d) { in.key[x.key] = in.key[k] = true; run(); assert(interAsk == x.way); interAsk = 0; in.key[x.key] = in.key[k] = false; run(500); }
        in.ly = 30000; in.buttons = 0x4000; run(); assert(interAsk == 1); interAsk = 0; in.ly = 0; in.buttons = 0; run(500); in.lx = -30000; in.buttons = 0x4000; run(); assert(interAsk == 7); interAsk = 0; in.lx = 0; in.buttons = 0; run();
        in.buttons = 0x4100; run(); assert(interAsk == 0); in.buttons = 0; run();
        interCan = false; in.key[k] = true; run(); assert(interAsk == 0); in.key[k] = false; assert(run() == "[V] RELEASE");
    }
    {   // the window: the prompt in front of one, X drops him only while he is outside, and nothing lets go of him meanwhile
        size_t n = calls.size(); winState[0] = 1; assert(run() == "[V] RELEASE\n[F] HOLD OUT WINDOW"); winWall[0] = true; assert(run() == "[V] RELEASE\n[F] HOLD OVER WALL"); winWall[0] = false; tap('F'); assert(winAsk[0]); winAsk[0] = false;
        { size_t k = sent.size(); winMelee[0] = true; run(); assert(sent.size() == k + 1 && sent[k].first == 'C' && sent[k].second); run(90); run(); assert(sent.size() == k + 2 && !sent[k + 1].second); run(500); assert(sent.size() == k + 2); winMelee[0] = false; run(); sent.resize(k); } tap('X'); assert(!winDrop[0]); winState[0] = 2; assert(run() == ""); tap('X'); assert(!winDrop[0]); tap('V'); assert(calls.size() == n);
        winState[0] = 3; assert(run() == "[X] DROP"); tap('F'); assert(!winDrop[0] && !winAsk[0]); tap('X'); assert(winDrop[0]); winDrop[0] = false;
        in.buttons = 0x8000; assert(run() == "{X} DROP"); assert(!winDrop[0]); in.buttons = 0; run(); winState[0] = 1; in.key['F'] = true; run(); assert(winAsk[0]); winAsk[0] = false; winState[0] = 3; run(500); assert(!winDrop[0]); in.key['F'] = false; run(); tap('X'); assert(winDrop[0]); winDrop[0] = false; in.buttons = 0x4000; run(); assert(winDrop[0]); winDrop[0] = false; in.buttons = 0; run(); winState[0] = 0; in.key['W'] = true; run(); in.key['W'] = false; assert(run() == "[V] RELEASE");
    }
    {   // the shield: hold V, a tap still lets go (the next check); with the controller Y, unless a window has it
        size_t n = calls.size(), k = sent.size(); shieldCan[0] = true; assert(run() == "[V] RELEASE\nHOLD [V] HUMAN SHIELD"); winState[0] = 1; assert(run() == "[V] RELEASE\n[F] HOLD OUT WINDOW"); winState[0] = 0; run(); in.key['V'] = true; run(); run(300); assert(!shieldAsk[0]); run(150); assert(shieldAsk[0]); shieldAsk[0] = false; run(900); assert(!shieldAsk[0]); in.key['V'] = false; run(); assert(calls.size() == n);
        in.key['V'] = true; run(); shieldCan[0] = false; run(600); assert(!shieldAsk[0]); in.key['V'] = false; run(); assert(calls.size() == n); shieldCan[0] = true;
        in.buttons = 0x8000; run(); assert(shieldAsk[0]); shieldAsk[0] = false; in.buttons = 0; assert(run() == "{A} RELEASE\n{Y} HUMAN SHIELD"); winState[0] = 1; assert(run() == "{A} RELEASE\n{Y} HOLD OUT WINDOW"); in.buttons = 0x8000; run(); assert(!shieldAsk[0] && winAsk[0]); winAsk[0] = false; in.buttons = 0; run(); winState[0] = 0; tap('W');
        shieldCan[0] = false; assert(run() == "[V] RELEASE");
        for (int pad = 0; pad < 2; pad++) for (int shield = 0; shield < 2; shield++) {      // at a door that breaks: twice = the kick, once = let go a moment later
            auto V = [&](bool d) { if (pad) in.buttons = d ? 0x1000 : 0; else in.key['V'] = d; run(); }; auto again = [&] { put(SM+0x30, 0x3150000); calls.clear(); run(); }; V(1); V(0); run(500); again(); interAsk = 0; shieldAsk[0] = false;
            kickCan[0] = true; shieldCan[0] = shield; kickDoor[0] = false; { std::string w = run(); assert(!w.find(pad ? "{A} OR {A}{A} RELEASE / KICK" : "[V] OR [V][V] RELEASE / KICK") && w.find("DOOR") == std::string::npos); } kickDoor[0] = true; std::string s = run(), want = pad ? "{A} OR {A}{A} RELEASE / KICK THROUGH DOOR" : "[V] OR [V][V] RELEASE / KICK THROUGH DOOR"; if (shield) want += pad ? "\n{Y} HUMAN SHIELD" : "\nHOLD [V] HUMAN SHIELD"; if (s != want) fprintf(stderr, "GOT <%s>\nWANT <%s> pad %d\n", s.c_str(), want.c_str(), pad); assert(s == want);
            V(1); run(80); V(0); assert(calls.empty() && !interAsk); run(100); assert(calls.empty()); run(200); assert(calls.size() == 1 && !interAsk); again(); run(600); assert(calls.empty());
            V(1); run(60); V(0); run(80); V(1); assert(interAsk == KICK_WAY && !interFar && calls.empty()); interAsk = 0; run(900); V(0); run(600); assert(!interAsk && calls.empty() && !shieldAsk[0]);
            V(1); run(320); if (pad || !shield) assert(calls.size() == 1); else { assert(calls.empty()); run(120); assert(shieldAsk[0]); } shieldAsk[0] = false; run(600); V(0); run(600); assert(calls.size() == (pad || !shield) && !interAsk); again();
            V(1); V(0); kickCan[0] = false; run(50); V(1); assert(calls.size() == 1 && !interAsk); V(0); run(600); assert(calls.size() == 1); again();      // no door any more: let go
            V(1); V(0); assert(calls.size() == 1); again(); run(600); assert(calls.empty()); shieldCan[0] = false; tap('W'); }
        {   // with a shield: hold V (controller X) = back to interrogating him; he is marked and let go of as always
            auto had = i_flags; u32 hadMan = flagged, hadUp = grabUp, x1 = rd32(G1+0xA54), x2 = rd32(G2+0xA54); bool hadOn = grabOn; unflag(); u32 a54 = rd32(G1+0xA54); backMan[0] = G1; backCan[0] = true; assert(backLine(0, "[V] ", false) == "HOLD [V] INTERROGATE" && backLine(0, "{X} ", true) == "{X} INTERROGATE");
            backStart(0); assert(backAsk[0] && flagged == G1 && (rd32(G1+0xA54) & 0x30) == 0x20); backAsk[0] = backCan[0] = false; grabOn = false; run(); assert(grabOn && flagged == G1); unflag(); grabOn = false; assert(rd32(G1+0xA54) == a54); backStart(0); assert(!backAsk[0] && !flagged);
            i_flags = had; flagged = hadMan; grabUp = hadUp; grabOn = hadOn; put(G1+0xA54, x1); put(G2+0xA54, x2);
        }
        // near a wall: tap C = the game's hit, hold = a special move, pressed for him once the action is allowed again
        auto C = [&](bool d) { in.key['C'] = d; run(); };
        specCan[0] = true; assert(run() == "[V] RELEASE\n[C] OR [C][C] INTERROGATE / SPECIAL MOVE"); C(1); run(100); C(0); assert(!specAsk[0] && specBusy[0]); run(150); assert(!specAsk[0]); run(100); assert(specAsk[0] == 1 && !specBusy[0]); specAsk[0] = 0;
        winMelee[0] = true; run(); assert(sent.size() == k); specCan[0] = false; run(); assert(sent.size() == k + 1 && sent[k].first == 'C' && sent[k].second); run(90); assert(sent.size() == k + 2 && !sent[k + 1].second); winMelee[0] = false; run(); specCan[0] = true; run();
        C(1); C(0); run(100); C(1); assert(specAsk[0] == 2); specAsk[0] = 0; specCan[0] = false; winMelee[0] = true; run(); assert(sent.size() == k + 3 && !sent[k + 2].second); run(50); assert(sent.size() == k + 4 && sent[k + 3].second); run(90); assert(sent.size() == k + 5 && !sent[k + 4].second); winMelee[0] = false; run();
        specCan[0] = true; run(1000); assert(!specAsk[0]); C(0); run(500); assert(!specAsk[0]); C(1); run(500); assert(specAsk[0] == 1); specAsk[0] = 0; run(500); assert(!specAsk[0]); C(0); run(500); assert(!specAsk[0]);      // held: one hit
        C(1); specCan[0] = false; run(); C(0); specCan[0] = true; run(500); assert(!specAsk[0]); specCan[0] = false; run(); sent.resize(k);
    }
    tap('V'); assert(calls.size() == 1 && calls[0] == 2 && rd32(SM+0x2C) == 0 && grabOn && rd32(G1+0xA54) == 0x02000020);
    put(SM+0x30, 0x3050000);
    // controller: combo and A
    run(); assert(!grabOn && !flagged && rd32(G1+0xA54) == 0x02000000 && rd32(G2+0xA54) == 0x02000000);      // let go: C kills again at once
    sent.clear(); in.buttons = 0x208; run(); assert(grabOn); in.buttons = 0; run(60); run(80); run(1000); assert(!grabOn && sent.size() == 2); sent.clear();
    assert(run() == "{RB}+{RIGHT} INTERROGATE");
    { long n = dragPresses; in.buttons = 0x204; run(); run(); in.buttons = 0; run(); assert(dragPresses == n + 1); }
    printf("%s\n", helpText().c_str());
    in.buttons = 0x1000; run(); in.buttons = 0; run(); assert(calls.size() == 1); in.key['W'] = true; run(); in.key['W'] = false; put(G1+0x55C, 0); put(G2+0x55C, 0); run();   // A does nothing normally
    // throw
    tap('X'); assert(sent.empty() && rd8(THROW_ADDR) == 0x33);        // no shield: nothing
    put(SM+0x30, 0x3350000);
    tap('X'); assert(rd8(THROW_ADDR) == 0x8B && sent.size() == 1 && sent[0].first == 'C' && sent[0].second);
    run(100); assert(sent.size() == 2 && !sent[1].second && rd8(THROW_ADDR) == 0x8B);
    run(600); run(); assert(rd8(THROW_ADDR) == 0x33);
    assert(run() == "[X] FORCE THROW"); swTell[0] = true; assert(run() == "[X] FORCE THROW\n[H] SWAP SHOULDER"); swTell[0] = false;
    sent.clear(); in.buttons = 0x4000; run(); in.buttons = 0; run();
    assert(sent.empty() && rd8(THROW_ADDR) == 0x33);              // pad X does nothing
    in.buttons = 0x40; swTell[0] = true; assert(run() == "{LB}+{B} FORCE THROW\n{LT}+{LEFT} SWAP SHOULDER"); swTell[0] = false;
    in.buttons = 0x100; assert(run() == "{LB}+{B} FORCE THROW" && rd8(THROW_ADDR) == 0x8B && sent.empty());
    in.buttons = 0; run(); assert(rd8(THROW_ADDR) == 0x33);
    printf("%s\n", helpText().c_str());
    put(SM+0x30, 0x3050000);
    // hotkeys
    assert(tap(0x75).find("GOD MODE") == std::string::npos && (rd32(S+0x680) & 1) && helpText().find("GOD MODE: ON") != std::string::npos);
    assert(noticeText() == "GOD MODE ON"); run(2600); assert(noticeText().empty());
    tap(0x75); assert(noticeText() == "GOD MODE OFF"); run(2600); assert(noticeText().empty()); tap(0x75); assert(noticeText() == "GOD MODE ON" && (rd32(S+0x680) & 1));
    put(S+0x680, 0); put(S+0xA28, 0); put(S, 0);    // checkpoint: old Sam gone
    run(6000); put(S, SAM_VT); run(6000);
    assert(rd32(S+0x680) & 1);                      // hotkey choice survives
    assert(rd32(S+0xA28) == 0);
    assert(tap(0x74).find("RELOADED") == std::string::npos);
    assert(tap(0x70).find("CONVICTION UNCUT V1.9.0") != std::string::npos);
    assert(helpText().find("[H] / {LT}+{LEFT}  SWAP SHOULDER") != std::string::npos && cfg.swapPad.mask == 0x10004 && cfg.swap.key == 'H');
    for (int i = 0; i < 1300; i++) run();
    in.buttons = 0x20; assert(run().find("CONVICTION UNCUT V1.9.0") == std::string::npos);
    assert(run(900).find("CONVICTION UNCUT V1.9.0") == std::string::npos);
    assert(run(200).find("CONVICTION UNCUT V1.9.0") != std::string::npos);
    in.buttons = 0; assert(run().find("CONVICTION UNCUT V1.9.0") == std::string::npos);
    in.foreground = false; in.buttons = 0x100; run(); assert(rd8(THROW_ADDR) == 0x33);
    // bad ini values fall back
    loadConfig("[Keys]\r\nThrow=banana\r\nReleasePad=Y ; comment\r\n");
    assert(cfg.throwKey.key == 'X' && cfg.releasePad.mask == 0x8000);
    loadConfig(""); assert(cfg.swapOn && cfg.swap.key == 'H'); loadConfig("[ShoulderSwap]\nSwapShoulder=0\n"); assert(!cfg.swapOn && !cfg.swap.key && !cfg.swapPad.mask && helpText().find("SWAP SHOULDER") == std::string::npos); loadConfig("");
    { bool lacks = false; std::string made = completeIni("[Keyboard]\nSwapShoulderKey=J\n", lacks); assert(lacks && made.find("SwapShoulderKey=J") != std::string::npos && made.find("[ShoulderSwap]\r\nSwapShoulder=1 ") != std::string::npos); }
    loadConfig("[HUD]\nButtonStyle=bw\n"); assert(cfg.monoButtons);
    for (auto &x : std::vector<std::pair<const char *, u32>>{{"blue", 0x3A8DFF}, {"RED", 0xD00000}, {"12abEF", 0x12ABEF}, {"#12abEF", 0x12ABEF}, {"nonsense", 0x3CB043}, {"12345", 0x3CB043}, {"", 0x3CB043}}) { loadConfig(std::string("[HUD]\nPromptKeyColor=") + x.first + "   // note\n"); assert(cfg.keyColor == x.second); }
    loadConfig("[HUD]\nCameraPromptKeyColor=BLUE\n"); assert(cfg.keyColor == 0x3CB043 && cfg.camColor == 0x3A8DFF); loadConfig(""); assert(!cfg.monoButtons && cfg.keyColor == 0x3CB043 && cfg.camColor == 0x3CB043);
    // settings file: every setting is listed, old files keep their values and gain the new lines
    bool missing = false;
    std::string full = completeIni("", missing);
    assert(missing && full == DEFAULT_INI);
    completeIni(full, missing); assert(!missing);
    full = completeIni("[Keys]\nInterrogate=G ; mine\nOldSetting=1\n[Features]\nInvisible=1\n[Bodies]\nDragLiving=1\n", missing);
    assert(missing && full.find("\nInterrogateKey=G               // Grab") != std::string::npos && full.find("\nStartWithInvisible=1 ") != std::string::npos && full.find("\nDragLivingGuards=1 ") > full.find("[Experimental]") && full.find("\nInterrogate=") == std::string::npos);
    { bool again = true; assert(completeIni(full, again) == full && !again); std::map<std::string, std::string> d; parseIni(DEFAULT_INI, d); for (auto &n : OLD_NAMES) assert(d.count(n[1]) && !d.count(n[0])); }
    loadConfig("DragLivingGuards=0\nDragLiving=1\n"); assert(!cfg.dragLiving);                             // the new name wins
    assert(full.find("\nButtonIconStyle=COLOR ") != std::string::npos && full.find("OldSetting") == std::string::npos);
    loadConfig(full); assert(cfg.interrogate.key == 'G' && cfg.invisibleOn && cfg.dragLiving && cfg.helpPad.mask == 0x20 && !cfg.monoButtons);
   
    // an old settings file: kill mode is gone, RB+LEFT drags bodies
    full = completeIni("[Keys]\nInterrogatePad=RB+RIGHT\nKillPad=RB+LEFT\n", missing); loadConfig(full);
    assert(missing && full.find("KillPad") == std::string::npos && cfg.dragPad.mask == 0x204 && cfg.interrogatePad.mask == 0x208);
    loadConfig("[Bodies]\nDragDistance=0\n"); assert(cfg.dragDistance == 2);
    loadConfig(""); assert(cfg.bodyDrag && cfg.dragClimb && cfg.dragDistance == 5 && !cfg.dragLiving && cfg.scale == 1 && cfg.softness == 1 && cfg.drag.key == 'G');
    printf("%s (%d characters)\n", helpText().c_str(), (int)helpText().size()); assert(helpText().size() < 640);

    // ---- body dragging
    const u32 RAG = 0x8000000, INST = 0x8100000, LIST = 0x8200000, PART = 0x8300000;
    put(S, SAM_VT); flt(S+0x94, 1000); flt(S+0x98, 1000); flt(S+0x9C, 100); put(S+0xA4, 0); put(SM+0x30, 0x3050000);
    put(G1+0x29C, RAG); put(RAG+0x150, INST); put(RAG+0x2C, 3); put(INST, INSTANCE_VT); put(INST+8, LIST); put(INST+12, 17);
    put(G1+0x55C, 0); put(G1+0x680, 0x1000); put(G1+0x50, 0x0A000000); flt(G1+0x3C, 0); flt(G1+0x2BC, 0.6f);
    for (u32 i = 0; i < 17; i++) {
        u32 b = PART + i * 0x200; put(LIST + i*4, b); put(b, RIGID_VT); put(b+8, 1); put(b+0xA8, 0x00030004); put(b+0xAC, 0x4001);
        flt(b+0x100, 10 + 0.1f * i); flt(b+0x104, 10.6f); flt(b+0x108, 0.1f); flt(b+0x10C, 240);
        for (u32 k = 0; k < 0x20; k += 4) flt(b + 0x180 + k, 0);
    }
    std::vector<u32> all = {G1, G2};
    auto body = [&](bool press = false) { NOW += 4; bodyStep(S, all, press); };
    auto speed = [&](u32 b) { return len(rdv(b + 0x180)); };
    body(); assert(drag.limp.size() == 1 && bodyNear && !dragging && (rd32(PART+0xAA) & 0xFFFF) == 0 && rd8(PART+0xA8) == 4);
    body(true); assert(dragging && drag.owner == G1 && heldRag == 0 && asked.empty() && drag.side == 0);       // dead: no switch needed
    body(); assert(speed(drag.part) > 1 && speed(drag.part) <= 7.01f);
    // it follows Sam: a simple stand-in for the physics
    for (int i = 0; i < 1500; i++) {
        flt(S+0x94, 1000 + i * 1.6f); body(); assert(dragging);
        V3 p = rdv(drag.part + 0x100), v = rdv(drag.part + 0x180); wrv(drag.part + 0x100, {p.x + v.x * 0.004f, p.y + v.y * 0.004f, p.z + v.z * 0.004f});
    }
    printf("held within %.2f m while running\n", len(sub(rdv(drag.part + 0x100), handAt(S, 0)))); assert(len(sub(rdv(drag.part + 0x100), handAt(S, 0))) < 0.15f);
    body(true); assert(!dragging && asked.empty());
    flt(S+0x94, 1000); flt(drag.part, 0);
    for (u32 i = 0; i < 17; i++) { flt(PART + i*0x200 + 0x100, 10 + 0.1f * i); flt(PART + i*0x200 + 0x104, 10.6f); flt(PART + i*0x200 + 0x108, 0.1f); }
    {   // split screen: player 2 drags with his controller, beside player 1
        const u32 T = 0x9000000, TM = 0x9100000; put(T, SAM_VT); put(T+0x728, TM); put(TM+0x40, T); put(TM+0x30, 0x3050000); flt(T+0x94, 1000); flt(T+0x98, 1100); flt(T+0x9C, 100); put(T+0xA4, 0);
        const u32 RAG2 = 0x9200000, INST2 = 0x9300000, LIST2 = 0x9400000, PART2 = 0x9500000;      // a second body, further away
        std::vector<u32> both = {G1, G2}; auto step2 = [&](bool one, bool two) { NOW += 4; bodyStep(S, both, one); bodyStep2(T, two); };
        step2(false, false); assert(bodyNear && bodyNear2 && !dragging2);
        step2(false, true); step2(false, false); assert(dragging2 && drag2.owner == G1 && !dragging && !bodyNear);                  // his: player 1 is not offered it
        step2(true, false); assert(!dragging && dragging2);
        for (int i = 0; i < 1500; i++) { flt(T+0x94, 1000 + i * 1.6f); step2(false, false); assert(dragging2); V3 p = rdv(drag2.part + 0x100), v = rdv(drag2.part + 0x180); wrv(drag2.part + 0x100, {p.x + v.x * 0.004f, p.y + v.y * 0.004f, p.z + v.z * 0.004f}); }
        assert(len(sub(rdv(drag2.part + 0x100), handAt(T, drag2.side))) < 0.15f);
        flt(T+0x94, 1000); u32 moved = drag2.part; step2(false, true); assert(!dragging2 && !drag2.part);
        for (u32 i = 0; i < 17; i++) { flt(PART + i*0x200 + 0x100, 10 + 0.1f * i); flt(PART + i*0x200 + 0x104, 10.6f); flt(PART + i*0x200 + 0x108, 0.1f); } (void)moved;
        step2(true, false); step2(false, false); assert(dragging && !dragging2 && !bodyNear2); step2(false, true); assert(!dragging2);      // and the other way round
        u32 old1 = rd32(G2+0x29C), hp = rd32(G2+0x55C); put(G2+0x29C, RAG2); put(RAG2+0x150, INST2); put(RAG2+0x2C, 3); put(INST2, INSTANCE_VT); put(INST2+8, LIST2); put(INST2+12, 17); put(G2+0x55C, 0);
        for (u32 i = 0; i < 17; i++) { u32 b = PART2 + i * 0x200; put(LIST2 + i*4, b); put(b, RIGID_VT); put(b+8, 1); put(b+0xA8, 0x00030004); flt(b+0x100, 10 + 0.1f * i); flt(b+0x104, 11.6f); flt(b+0x108, 0.1f); flt(b+0x10C, 240); }
        step2(false, true); assert(dragging && dragging2 && drag.owner == G1 && drag2.owner == G2);                 // one each
        put(TM+0x30, 0x3350000); step2(false, false); assert(!dragging2 && dragging); put(TM+0x30, 0x3050000);      // busy hands
        cfg.dragLiving = true; put(G2+0x55C, 100); put(G2+0x680, 0x801000); step2(false, true); assert(dragging2 && heldRag2 == RAG2 && heldRag == 0);
        refusedMode2 = 2; refused2 = refused2 + 1; step2(false, false); assert(dragging2); asked.clear(); step2(false, true); assert(!dragging2 && !heldRag2 && dragging && asked.size() == 1 && asked[0].mode == 2); asked.clear();
        cfg.dragLiving = false; step2(false, true); assert(!dragging2);
        // his button and his prompt
        g_split = true; bodyNear2 = true; bool fg = in.foreground; unsigned held = in.buttons; in.foreground = true; in.buttons = 0; usingPad = false; long n1 = dragPresses, n2 = dragPresses2; in.buttons2 = 0x204; run(); run(); in.buttons2 = 0; run(); if (dragPresses2 != n2 + 1 || dragPresses != n1 || usingPad) fprintf(stderr, "player 2: %ld presses, player 1: %ld, pad %d, buttons %X\n", dragPresses2 - n2, dragPresses - n1, usingPad, in.buttons); assert(dragPresses2 == n2 + 1 && dragPresses == n1 && !usingPad);
        g_secondSam = T; { u32 h1 = rd32(G1+0x55C), h2 = rd32(G2+0x55C); put(G1+0x55C, 0); put(G2+0x55C, 0);
        assert(secondText() == "{RB}+{LEFT} DRAG BODY"); put(G1+0x55C, h1); put(G2+0x55C, h2); } dragging2 = true; assert(secondText() == "{RB}+{LEFT} LET GO"); dragging2 = false; bodyNear2 = false;
        {   // his grab, release and throws
            u32 h1 = rd32(G1+0x55C), h2 = rd32(G2+0x55C), a1 = rd32(G1+0xA54); float x1 = rdf(G1+0x94), y1 = rdf(G1+0x98), z1 = rdf(G1+0x9C); int k0 = sent.size(), c0 = calls.size(); std::vector<u32> gs = guards; guards = {G1};
            put(G1+0x55C, 0); assert(secondText() == ""); put(G1+0x55C, 100); put(G2+0x55C, 0); flt(G1+0x94, 1050); flt(G1+0x98, 1100); flt(G1+0x9C, 100); assert(secondText() == "{RB}+{RIGHT} INTERROGATE");
            in.buttons2 = 0x208; run(); assert(grabOn2 && !grabOn && !press2 && (rd32(G1+0xA54) & 0x20) && grabMan2 == G1); in.buttons2 = 0; run(60); assert(press2); run(100); assert(!press2 && (int)sent.size() == k0);
            run(1000); run(); assert(!grabOn2 && rd32(G1+0xA54) == a1);                                                         // nobody grabbed: taken back
            in.buttons2 = 0x208; run(); in.buttons2 = 0; run(60); put(TM+0x30, 0x3150000); run(100); assert(flagged2 == G1 && !flagged && secondText() == "{A} RELEASE");
            shieldCan[1] = specCan[1] = true; assert(secondText() == "{A} RELEASE\n{Y} HUMAN SHIELD\n{B} OR {B}{B} INTERROGATE / SPECIAL MOVE"); in.buttons2 = 0x8000; run(); assert(shieldAsk[1]); shieldAsk[1] = false; in.buttons2 = 0x2000; run(); in.buttons2 = 0; run(100); in.buttons2 = 0x2000; run(); run(600); assert(!specAsk[1]); in.buttons2 = 0; run(); assert(specAsk[1] == 2);
            specAsk[1] = 0; in.buttons2 = 0x2000; run(); run(100); in.buttons2 = 0; run(); assert(!specAsk[1]); run(300); assert(specAsk[1] == 1); specAsk[1] = 0; shieldCan[1] = specCan[1] = false; run();
            kickCan[1] = true; assert(secondText() == "{A} OR {A}{A} RELEASE / KICK"); kickDoor[1] = true; assert(secondText() == "{A} OR {A}{A} RELEASE / KICK THROUGH DOOR"); interAsk = interAsk2 = 0; in.buttons2 = 0x1000; run(); in.buttons2 = 0; run(100); in.buttons2 = 0x1000; run(); assert(interAsk2 == KICK_WAY && !interAsk && !interFar2); interAsk2 = 0; in.buttons2 = 0; run(600); assert(!interAsk2); kickCan[1] = false;
            interCan = true; assert(secondText() == "{A} RELEASE\n{X} OR {X}{X} THROW / FAR THROW"); interAsk = interAsk2 = 0;
            in.buttons2 = 0x4000; run(); in.buttons2 = 0; run(310); assert(interAsk2 == 9 && !interFar2 && !interAsk); interAsk2 = 0;
            in.buttons2 = 0x4000; run(); in.buttons2 = 0; run(150); in.buttons2 = 0x4000; run(); in.buttons2 = 0; run(); assert(interAsk2 == 1 && interFar2 && !interFar && !interAsk); interAsk2 = 0; interFar2 = false; run(1000);
            in.lx2 = 30000; in.buttons2 = 0x4000; run(); assert(interAsk2 == 3); in.lx2 = 0; in.buttons2 = 0; interAsk2 = 0; run(500); interCan = false;
            in.buttons2 = 0x1000; run(); in.buttons2 = 0; assert((int)calls.size() == c0 + 1 && rd32(TM+0x2C) == 0 && rd32(SM+0x30) == 0x3050000);
            put(TM+0x30, 0x3050000); run(); run(); assert(!grabOn2 && !flagged2 && rd32(G1+0xA54) == a1);
            in.buttons = 0x208; in.buttons2 = 0x208; put(S+0x728, SM); run(); in.buttons = in.buttons2 = 0; if (grabOn) assert(i_flags.size() == i_flags2.size() || i_flags2.size()); run(2000); run(1000); run(); assert(!grabOn && !grabOn2 && rd32(G1+0xA54) == a1);    // both at once
            put(TM+0x30, 0x3350000); assert(secondText() == "{LB}+{B} FORCE THROW"); in.buttons2 = 0x100; run(); assert(rd8(THROW_ADDR) == 0x8B); in.buttons2 = 0; run(); assert(rd8(THROW_ADDR) == 0x33); put(TM+0x30, 0x3050000);
            put(G1+0x55C, h1); put(G2+0x55C, h2); put(G1+0xA54, a1); flt(G1+0x94, x1); flt(G1+0x98, y1); flt(G1+0x9C, z1); guards = gs; sent.clear(); usingPad = false; in.lx = 0;
        }
        bodyNear2 = true;
        in.foreground = false; in.buttons2 = 0x204; run(); in.buttons2 = 0; run(); in.foreground = true; assert(dragPresses2 == n2 + 1);
        cfg.dragCrouched = true; assert(secondText() == ""); in.buttons2 = 0x204; run(); in.buttons2 = 0; run(); assert(dragPresses2 == n2 + 1); cfg.dragCrouched = false; g_split = false; g_secondSam = 0; assert(secondText() == ""); in.foreground = fg; in.buttons = held;
        const char *cfg = "; settings\r\n[2INSTANCESPLITSCREEN]\r\nEnable = 0\r\n\r\n[SPLITSCREEN]\r\n; Player 1 Gamepad: 0 = Keyboard and mouse, 1 = Controller 1\r\nGamepadPlayer1 = 2\r\n\r\n; Player 2 Gamepad: 0 = None\r\nGamepadPlayer2 = 3\r\n\r\n[LAN]\r\nFixLAN = 1\r\n";      // FusionFix's newer .cfg
        assert(firstPad(cfg) == 1 && secondPad(cfg) == 2);
        assert(secondPad("[SPLITSCREEN]\nGamepadPlayer1=1\nGamepadPlayer2=2") == 1 && secondPad("[SPLITSCREEN]\nEnable=1\n") == 0 && secondPad("[SPLITSCREEN]\nGamepadPlayer2=0\n") == -1);
        put(G2+0x29C, old1); put(G2+0x55C, hp); put(G2+0x680, 0x1000); letGo2("test"); body(true); assert(!dragging); drag.limp.clear(); put(RAG+0x2C, 3); M[G1+0x53] = 0; body();
    }
    // too far away
    body(true); assert(dragging); flt(S+0x94, 2000); body(); assert(!dragging && !bodyNear); flt(S+0x94, 1000);
    // asleep: cannot be grabbed
    for (u32 i = 0; i < 17; i++) flt(PART + i*0x200 + 0x10C, 0); body(true); assert(!dragging); for (u32 i = 0; i < 17; i++) flt(PART + i*0x200 + 0x10C, 240);
    // a living guard: the game wants to stiffen him, which is refused until Sam lets go
    put(G1+0x55C, 700); body(); assert(!bodyNear); put(PART+0xAC, 0x4001); body(true);          // off by default, and left alone
    assert(!dragging && heldRag == 0 && asked.empty() && rd16(PART+0xAC) == 0x4001);
    cfg.dragLiving = true; body(true); assert(dragging); cfg.dragLiving = false; body(); assert(!dragging && heldRag == 0); asked.clear(); cfg.dragLiving = true;
    body(true); assert(dragging && heldRag == RAG && asked.empty());
    refusedMode = 2; refused = refused + 1; M[G1+0x53] = 1; put(G1+0x680, 0x801000); flt(G1+0x3C, 0.3f);
    body(); assert(dragging && rd8(G1+0x53) == 10 && rdf(G1+0x3C) == 0.6f);
    for (int i = 0; i < 500; i++) body(); assert(dragging);
    body(true); assert(!dragging && heldRag == 0 && asked.size() == 1 && asked[0].mode == 2 && asked[0].physics == 1);
    // grabbed after he had stiffened: made loose first
    asked.clear(); body(true); assert(dragging && asked.size() == 1 && asked[0].mode == 3 && asked[0].physics == 10);
    body(true); assert(asked.size() == 2 && asked[1].mode == 2);
    // back on his feet: not a body
    put(G1+0x680, 0x1000); M[G1+0x53] = 1; flt(G1+0x3C, 0); NOW += 5000; body(true); assert(!dragging && !bodyNear);
    // without the switch only the dead can be dragged
    M[G1+0x53] = 10; READY = false; body(true); assert(!dragging); put(G1+0x55C, 0); body(true); assert(dragging); READY = true;
    // climbing, if switched off, and taking a human shield
    name(11, "GeoLedgeNavState"); cls(0x3600000, 11); put(0x3650000 + 0x24, 0x3600000); put(SM+0x30, 0x3650000);
    body(); assert(dragging); cfg.dragClimb = false; body(); assert(!dragging); body(true); assert(!dragging); cfg.dragClimb = true;
    put(SM+0x30, 0x3050000); body(true); assert(dragging); put(SM+0x30, 0x3350000); body(); assert(!dragging); put(SM+0x30, 0x3050000);
    // the prompts
    loadConfig(""); in.foreground = true; in.buttons = 0; run(3000); body();
    in.key['W'] = true; t = run(); in.key['W'] = false; assert(t == "[G] DRAG BODY"); body(true); assert(run() == "[G] LET GO");
    in.buttons = 0x204; t = run(); in.buttons = 0; assert(t == "{RB}+{LEFT} LET GO"); body(true);
    put(G1, 0); body(); assert(drag.limp.empty() && !bodyNear); forgetBodies();
    // settings of the old shadow plugin, and saving one setting
    std::string merged = completeIni(withShadowIni("[Keys]\nThrow=Y\nBodyLimit=15\n", "[Shadows]\n; Scale=9\nScale=4\nSoftness=0.4\nBase=1760\n"), missing); loadConfig(merged);
    assert(cfg.scale == 4 && cfg.softness == 0.4f && cfg.throwKey.key == 'Y' && !cfg.dragLiving && merged.find("BodyLimit") == std::string::npos && merged.find("Base=") == std::string::npos);
    loadConfig(withShadowIni("Scale=2\nSoftness=1\n", "Scale=4\nSoftness=0.4\n")); assert(cfg.scale == 2 && cfg.softness == 1);
    loadConfig("Scale=7\nSoftness=9\n"); assert(cfg.scale == 1 && cfg.softness == 1);
    std::string changed = withSetting(DEFAULT_INI, "ShadowSoftness", "0.4"), expect = DEFAULT_INI;
    expect.replace(expect.find("\nShadowSoftness=1  "), 19, "\nShadowSoftness=0.4");
    assert(withValue("A=1 // x=2; y\r\n", "LONGER") == "A=LONGER // x=2; y\r\n" && withValue("A=1\r\n", "2") == "A=2\r\n" && withValue("A=LONGER // x\n", "1") == "A=1      // x\n");
    { std::map<std::string, std::string> m; parseIni("[K] // a=b\nX=1 // y=2\n// Z=3\nW=4 ; q\n", m); assert(m.size() == 2 && m["X"] == "1" && m["W"] == "4"); assert(oldLayout("; ===") && !oldLayout(DEFAULT_INI)); } assert(changed == expect);
    {   // F12: the prompts off and on again, saved, and told at the bottom of the screen
        loadConfig(""); assert(cfg.hud); SAVED.clear(); tap(0x7B); assert(!cfg.hud && SAVED == "ShowPrompts=0" && noticeText() == "PROMPTS: OFF" && screenText().empty() && helpText().find("[F12]  PROMPTS: OFF") != std::string::npos);
        in.key[0x7B] = true; run(); run(900); assert(cfg.hud); in.key[0x7B] = false; run(); assert(SAVED == "ShowPrompts=1" && noticeText() == "PROMPTS: ON"); SAVED.clear(); notice.clear(); }
    // the shadow keys
    loadConfig(""); INI = ""; SAVED.clear();
    tap(0x7A); assert(SAVED == "ShadowSoftness=0.7" && noticeText() == "SHADOW SOFTNESS: 0.7"); tap(0x7A); tap(0x7A); tap(0x7A); assert(SAVED == "ShadowSoftness=0.1"); tap(0x7A); assert(cfg.softness == 1);
    {   // J K, I O, Shift + I O: changed, saved, and told at the bottom of the screen in one line
        assert(cfg.deadly == 7 && cfg.fwdUp == 1.5f && cfg.fwdAhead == 70); tap('J'); assert(cfg.deadly == 6.5f && SAVED == "DeadlyFallHeight=6.5" && noticeText() == "DEADLY HEIGHT: 6.5 M"); tap('K'); tap('K'); assert(cfg.deadly == 7.5f); in.key['K'] = true; run(); run(900); assert(cfg.deadly == 8 && noticeText() == "DEADLY HEIGHT: 8 M"); in.key['K'] = false; run(2600); assert(noticeText().empty());
        tap('O'); assert(cfg.fwdUp == 1.75f && cfg.fwdAhead == 70 && SAVED == "ForwardThrowUpSpeed=1.75" && noticeText() == "FORWARD THROW UP: 1.75"); tap('I'); tap('I'); assert(cfg.fwdUp == 1.25f); in.key[0x10] = true; tap('O'); assert(cfg.fwdAhead == 80 && cfg.fwdUp == 1.25f && SAVED == "ForwardThrowAhead=80" && noticeText() == "FORWARD THROW AHEAD: 80 PERCENT"); for (int i = 0; i < 12; i++) tap('I'); assert(cfg.fwdAhead == 0); in.key[0x10] = false; run();
        for (int i = 0; i < 20; i++) tap('J'); assert(cfg.deadly == .5f); for (int i = 0; i < 110; i++) tap('K'); assert(cfg.deadly == 50); cfg.deadly = 7; cfg.fwdUp = 1.5f; cfg.fwdAhead = 70;
        assert(helpText().find("\n[J] / [K]  DEADLY HEIGHT\n[I] / [O]  FORWARD THROW UP") != std::string::npos && helpText().size() < 1100); SAVED.clear(); notice.clear(); }
    {   // the mod's own key press is not the player's: the prompts stay the controller's
        bool had = usingPad; int c = 'C'; assert(cfg.carryThrow.key == c); usingPad = true; ownKey(c, true); in.key[c] = true; run(100); assert(usingPad); ownKey(c, false); run(50); in.key[c] = false; run(300); assert(usingPad); in.key[c] = true; run(); in.key[c] = false; run(); assert(!usingPad); usingPad = had; }
    tap(0x79); assert(shadowOriginal && noticeText() == "ORIGINAL SHADOW BLUR"); tap(0x79); assert(!shadowOriginal && noticeText() == "YOUR SHADOW BLUR");
    // the shader patch, on a made-up shader: noise = tex(s14); r2 = r1 * c4 + c5
    { char t[28 + 40 + 24] = {}; auto w = [&](int at, uint32_t v) { memcpy(t + at, &v, 4); };
      w(12, 2); w(16, 28); w(28, 68); w(32, 3 | 13u << 16); w(48, 80); w(52, 3 | 14u << 16); strcpy(t + 68, "sLightDepth"); strcpy(t + 80, "sNoise");
      Code in3 = {0xFFFF0300, 0xFFFE | (sizeof t / 4 + 1) << 16, 0x42415443}, out3; in3.resize(3 + sizeof t / 4); memcpy(&in3[3], t, sizeof t);
      for (uint32_t v : {0x03000042u, 0x800F0001u, 0x90E40000u, 0xA0E4080Eu, 0x04000004u, 0x800F0002u, 0x80E40001u, 0xA0E40004u, 0xA0E40005u, 0x0000FFFFu}) in3.push_back(v);
      assert(samplerNamed(in3, "sLightDepth") == 13 && samplerNamed(in3, "sNoise") == 14 && soften(in3, out3) && out3.size() == in3.size() + 4);
      assert(out3[out3.size() - 5] == 0x03000005 && out3[out3.size() - 2] == (0xA0000000 | SOFT_REG) && out3.back() == 0xFFFF); }
    // the drag key with body carrying: tap = drag, hold = carry
    loadConfig(""); INI = ""; helpOpen = introOn = introPending = false; memset(&in, 0, sizeof in); in.foreground = in.drawing = true; run(5000);
    static bool HAS = true, CAN = true, STILL = true, LOW = false; carryHas = [] { return HAS; }; carryCan = [] { return CAN && !shoulder; }; carryStill = [] { return STILL; }; samCrouched = [] { return LOW; };
    for (int pad = 0; pad < 3; pad++) {                                    // 2 = player 2 with his controller
        const bool two = pad == 2; volatile bool &DR = two ? dragging2 : dragging, &NE = two ? bodyNear2 : bodyNear, &TH = carryThrowHeld_[two]; volatile long &PR = two ? dragPresses2 : dragPresses;
        const bool split0 = g_split; const u32 second0 = g_secondSam; c_two = two; if (two) { usingPad = false; guards.clear(); g_split = true; g_secondSam = 0x9000000; } carryCan2 = [] { return CAN && !shoulder; }; secondCrouched = [] { return LOW; };
        auto go = [&](int ms = 10) { std::string one = run(ms); return two ? secondText() : one; };
        DR = shoulder = false; NE = true; long p0 = PR;
        auto grab = [&](bool on) { if (pad) (two ? in.buttons2 : in.buttons) = on ? 0x204 : 0; else in.key['G'] = on; };
        auto fling = [&](bool on) { if (pad) (two ? in.buttons2 : in.buttons) = on ? 0x2000 : 0; else in.key['C'] = on; };
        auto hold = [&](int ms) { grab(true); go(0); for (int i = 0; i < ms / 10; i++) go(10); };
        auto drags = [&] { long n = PR - p0; p0 = PR; return n; };
        std::string g = pad ? "{RB}+{LEFT} " : "[G] ", c = pad ? "{B} " : "[C] ";
        hold(100); assert(!drags()); grab(false); std::string t = go(); assert(drags() == 1 && !carryAsk);      // drags when let go
        assert(t == g + "DRAG BODY\n" + "HOLD " + g + "CARRY BODY");
        hold(490); assert(!carryAsk); grab(false); go(); assert(drags() == 1 && !carryAsk);                     // just under
        hold(510); assert(carryAsk && !carryAsk_[!two] && !drags()); hold(1000); carryAsk = false; go(); assert(!carryAsk); grab(false); go(); assert(!drags() && !carryAsk);   // once, and nothing on release
        DR = true; t = go(); assert(t == g + "LET GO\n" + "HOLD " + g + "CARRY BODY");
        hold(100); grab(false); go(); assert(drags() == 1);                                                     // let go
        hold(600); assert(carryAsk && !drags()); shoulder = true; sh_pick = true; carryAsk = false; hold(2000);   // lifted from the drag, key still down
        sh_pick = false; hold(1000); assert(!drags() && !sh_putAsk); grab(false); go(); assert(!drags() && !sh_putAsk);
        t = go(); assert(t == g + "PUT DOWN BODY\n" + c + "THROW BODY"); STILL = false; t = go(); assert(t == g + "LET GO\n" + c + "THROW BODY");
        hold(50); assert(drags() == 1 && !sh_putAsk); grab(false); go(); assert(!drags());                       // walking: at once, no move
        STILL = true; hold(50); assert(sh_putAsk && !drags()); sh_putAsk = false; sh_put = true; assert(go() == ""); hold(900); grab(false); go(); assert(!drags() && !carryAsk && !sh_putAsk); sh_put = false;
        fling(true); go(); assert(sh_heaveAsk && TH); sh_heaveAsk = false; go(500); assert(!sh_heaveAsk && TH); fling(false); go(); assert(!TH);
        shoulder = DR = false; fling(true); go(); assert(!sh_heaveAsk); fling(false); go();              // no body, no throw
        CAN = false; assert(go() == g + "DRAG BODY"); hold(900); assert(!carryAsk && !drags()); grab(false); go(); assert(drags() == 1); CAN = true;
        HAS = CAN = false; hold(0); assert(drags() == 1); hold(900); grab(false); go(); assert(!drags() && !carryAsk); assert(go() == g + "DRAG BODY"); HAS = CAN = true;   // no animations: as in v1.3.0
        cfg.dragCrouched = true; assert(go() == "HOLD " + g + "CARRY BODY"); hold(100); grab(false); go(); assert(!drags()); CAN = false; assert(go() == "");
        LOW = true; assert(go() == g + "DRAG BODY"); hold(100); grab(false); go(); assert(drags() == 1); DR = true; LOW = false; hold(100); grab(false); go(); assert(drags() == 1); DR = false; cfg.dragCrouched = false; CAN = true;
        if (two) { NE = DR = false; g_split = split0; g_secondSam = second0; carryCan2 = secondCrouched = NULL; } c_two = false;
    }
    in.key['W'] = true; run(); in.key['W'] = false;
    { std::string h = helpText(); assert(h.find("HOLD [G] / {RB}+{LEFT}  CARRY BODY") != std::string::npos && h.find("THROW CARRIED BODY") != std::string::npos); HAS = false; assert(helpText().find("CARRY") == std::string::npos); }
    loadConfig("BreakDoors=0\n"); assert(!cfg.breakDoors); loadConfig(""); assert(cfg.breakDoors); loadConfig("FarThrow=99\nFarThrowUp=x\n"); assert(cfg.farThrow == 25 && cfg.farUp >= 0); loadConfig(""); assert(cfg.farThrow == 8 && cfg.farUp == 4.5f);
    loadConfig("CarryHold=9\nBodyCarry=0\nDragCrouched=1\nCarryThrow=V\nCarryThrowPad=Y\n"); assert(cfg.carryHold == 2 && !cfg.bodyCarry && cfg.dragCrouched && cfg.carryThrow.key == 'V' && cfg.carryThrowPad.mask == 0x8000);
    loadConfig(""); assert(cfg.carryHold == .5f && cfg.bodyCarry && !cfg.dragCrouched && cfg.carryThrow.key == 'C' && cfg.carryThrowPad.mask == 0x2000 && cfg.invisible.key == 0x76 && cfg.h2h.key == 0x77);
    { bool miss = false; std::string full = completeIni("Drag=H\nDragLiving=1\n", miss); assert(miss && full.find("CarryBodies=1") != std::string::npos && full.find("DragBodyKey=H") != std::string::npos && full.find("DragLivingGuards=1") != std::string::npos); }
    carryHas = carryCan = carryStill = samCrouched = NULL; dragging = shoulder = bodyNear = false;
    // F1 pressed and let go during a memory search still opens the help
    loadConfig(""); INI = ""; helpOpen = introOn = introPending = false; memset(&in, 0, sizeof in); in.foreground = in.drawing = true; run();
    DURING = [] {
        DURING = NULL;
        Input k; memset(&k, 0, sizeof k); k.foreground = k.drawing = true;
        k.key[0x70] = true;  assert(quick(k).find("/ {RB}+{RIGHT}  INTERROGATE") != std::string::npos);
        k.key[0x70] = false; quick(k);
    };
    in.key[0x74] = true; run(); in.key[0x74] = false; run();   // F5 searches memory
    assert(!DURING && helpOpen);
    puts("ALL TESTS PASSED");
}
