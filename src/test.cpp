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
    for (u32 g : {G1, G2}) { put(g, GUARD_VT); flt(g+0x94, g == G1 ? 100 : 200); flt(g+0x98, 0); flt(g+0x9C, 0); put(g+0xA54, 0x02000000); }
    // m_bGodMode: the only BoolProperty at offset 0x680, so bit 0
    const u32 P = 0x7000000;
    put(P+0x20, 3); put(P+0x24, 0x3400000); put(P+0x18, 0x3500000); put(P+0x3E, 0x680, 2); put(P+0x2C, 0);
    const unsigned char code[] = {0x33,0x01,0x83,0xE0,0x20,0x33,0x01};
    for (int i = 0; i < 7; i++) M[THROW_ADDR+i] = code[i];
    M[DEFAULT_STATE_FUNC] = 0x8D; M[DEFAULT_STATE_FUNC+1] = 0x41; M[DEFAULT_STATE_FUNC+2] = 0x2C;

    loadConfig("");
    Input in; memset(&in, 0, sizeof in); in.foreground = true; in.drawing = true;
    auto run = [&](int ms = 10) { NOW += ms; return step(in); };
    auto tap = [&](int k) { in.key[k] = true; std::string s = run(); in.key[k] = false; run(); return s; };

    std::string t = run(); assert(t == "");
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
    assert(run() == "[V] INTERROGATE"); flt(G1+0x94, 201); flt(G2+0x94, 290); assert(run() == ""); 
    in.key['V'] = true; run(); assert(grabOn && rd32(G1+0xA54) == 0x02000020 && rd32(G2+0xA54) == 0x02000020 && sent.empty());   // both allowed: the game picks
    in.key['V'] = false; run(60); assert(sent.size() == 1 && sent[0].first == 'C' && sent[0].second); run(80); assert(sent.size() == 2 && !sent[1].second);
    run(500); assert(grabOn); run(500); assert(!grabOn && rd32(G1+0xA54) == 0x02000000 && rd32(G2+0xA54) == 0x02000000 && calls.empty());      // nothing came of it: all taken back
    put(G1+0x55C, 0); put(G2+0x55C, 0); sent.clear(); tap('V'); run(300); assert(!grabOn && sent.empty());                     // dead ones do not count
    put(G1+0x55C, 100); put(G2+0x55C, 100); flt(G1+0x94, 100); flt(G2+0x94, 200); sent.clear(); tap('V'); run(60); run(80); assert(sent.size() == 2);
    put(SM+0x30, 0x3150000);                       // grabbed him
    assert(run() == "[V] RELEASE");
    {   // the interrogation throw: its prompt, one press = one throw, the direction from the keys held or the stick
        assert(flagged == G1); flt(G1+0x94, 200); flt(G2+0x94, 20); run(); assert(flagged == G2);        // the game took the other one
        flt(G1+0x94, 100); flt(G2+0x94, 200); flagged = G1; run(); assert(flagged == G1); interCan = true; assert(run() == "[V] RELEASE\n[X][X] FAR THROW\n[X] THROW"); int k = cfg.throwKey.key;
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
    assert(run() == "[X] FORCE THROW");
    sent.clear(); in.buttons = 0x4000; run(); in.buttons = 0; run();
    assert(sent.empty() && rd8(THROW_ADDR) == 0x33);              // pad X does nothing
    in.buttons = 0x100; assert(run() == "{LB}+{B} FORCE THROW" && rd8(THROW_ADDR) == 0x8B && sent.empty());
    in.buttons = 0; run(); assert(rd8(THROW_ADDR) == 0x33);
    printf("%s\n", helpText().c_str());
    put(SM+0x30, 0x3050000);
    // hotkeys
    assert(tap(0x75) == "GOD MODE ON" && (rd32(S+0x680) & 1));
    put(S+0x680, 0); put(S+0xA28, 0); put(S, 0);    // checkpoint: old Sam gone
    run(6000); put(S, SAM_VT); run(6000);
    assert(rd32(S+0x680) & 1);                      // hotkey choice survives
    assert(rd32(S+0xA28) == 0);
    assert(tap(0x74) == "MOD RELOADED");
    assert(tap(0x70).find("CONVICTION UNCUT V1.5.1") != std::string::npos);
    for (int i = 0; i < 1300; i++) run();
    in.buttons = 0x20; assert(run().find("CONVICTION UNCUT V1.5.1") == std::string::npos);
    assert(run(900).find("CONVICTION UNCUT V1.5.1") == std::string::npos);
    assert(run(200).find("CONVICTION UNCUT V1.5.1") != std::string::npos);
    in.buttons = 0; assert(run().find("CONVICTION UNCUT V1.5.1") == std::string::npos);
    in.foreground = false; in.buttons = 0x100; run(); assert(rd8(THROW_ADDR) == 0x33);
    // bad ini values fall back
    loadConfig("[Keys]\r\nThrow=banana\r\nReleasePad=Y ; comment\r\n[HUD]\r\nHeight=80\r\n");
    assert(cfg.throwKey.key == 'X' && cfg.releasePad.mask == 0x8000 && cfg.height == 80);
    loadConfig("[HUD]\nButtonStyle=bw\n"); assert(cfg.monoButtons);
    loadConfig(""); assert(!cfg.monoButtons);
    // settings file: every setting is listed, old files keep their values and gain the new lines
    bool missing = false;
    std::string full = completeIni("", missing);
    assert(missing && full == DEFAULT_INI);
    completeIni(full, missing); assert(!missing);
    full = completeIni("[Keys]\nInterrogate=G ; mine\nOldSetting=1\n[HUD]\nHeight=70\n", missing);
    assert(missing && full.find("\nInterrogate=G\r\n") != std::string::npos && full.find("\nHeight=70\r\n") != std::string::npos);
    assert(full.find("\nButtonStyle=COLOR\r\n") != std::string::npos && full.find("OldSetting") == std::string::npos);
    loadConfig(full); assert(cfg.interrogate.key == 'G' && cfg.height == 70 && cfg.helpPad.mask == 0x20 && !cfg.monoButtons);
   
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
    put(G1+0x55C, 0); put(G1+0x680, 0); put(G1+0x50, 0x0A000000); flt(G1+0x3C, 0); flt(G1+0x2BC, 0.6f);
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
    // too far away
    body(true); assert(dragging); flt(S+0x94, 2000); body(); assert(!dragging && !bodyNear); flt(S+0x94, 1000);
    // asleep: cannot be grabbed
    for (u32 i = 0; i < 17; i++) flt(PART + i*0x200 + 0x10C, 0); body(true); assert(!dragging); for (u32 i = 0; i < 17; i++) flt(PART + i*0x200 + 0x10C, 240);
    // a living guard: the game wants to stiffen him, which is refused until Sam lets go
    put(G1+0x55C, 700); body(); assert(!bodyNear); put(PART+0xAC, 0x4001); body(true);          // off by default, and left alone
    assert(!dragging && heldRag == 0 && asked.empty() && rd16(PART+0xAC) == 0x4001);
    cfg.dragLiving = true; body(true); assert(dragging); cfg.dragLiving = false; body(); assert(!dragging && heldRag == 0); asked.clear(); cfg.dragLiving = true;
    body(true); assert(dragging && heldRag == RAG && asked.empty());
    refusedMode = 2; refused = refused + 1; M[G1+0x53] = 1; put(G1+0x680, 0x800000); flt(G1+0x3C, 0.3f);
    body(); assert(dragging && rd8(G1+0x53) == 10 && rdf(G1+0x3C) == 0.6f);
    for (int i = 0; i < 500; i++) body(); assert(dragging);
    body(true); assert(!dragging && heldRag == 0 && asked.size() == 1 && asked[0].mode == 2 && asked[0].physics == 1);
    // grabbed after he had stiffened: made loose first
    asked.clear(); body(true); assert(dragging && asked.size() == 1 && asked[0].mode == 3 && asked[0].physics == 10);
    body(true); assert(asked.size() == 2 && asked[1].mode == 2);
    // back on his feet: not a body
    put(G1+0x680, 0); M[G1+0x53] = 1; flt(G1+0x3C, 0); NOW += 5000; body(true); assert(!dragging && !bodyNear);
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
    std::string changed = withSetting(DEFAULT_INI, "Softness", "0.4"), expect = DEFAULT_INI;
    expect.replace(expect.find("\nSoftness=1\r\n"), 13, "\nSoftness=0.4\r\n"); assert(changed == expect);
    // the shadow keys
    loadConfig(""); INI = ""; SAVED.clear();
    assert(tap(0x7A) == "SHADOW SOFTNESS 0.7" && SAVED == "Softness=0.7"); tap(0x7A); tap(0x7A); tap(0x7A); assert(SAVED == "Softness=0.1"); tap(0x7A); assert(cfg.softness == 1);
    assert(tap(0x79) == "ORIGINAL SHADOW BLUR" && shadowOriginal); tap(0x79); assert(!shadowOriginal);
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
    for (int pad = 0; pad < 2; pad++) {
        dragging = shoulder = false; bodyNear = true; long p0 = dragPresses;
        auto grab = [&](bool on) { if (pad) in.buttons = on ? 0x204 : 0; else in.key['G'] = on; };
        auto fling = [&](bool on) { if (pad) in.buttons = on ? 0x2000 : 0; else in.key['C'] = on; };
        auto hold = [&](int ms) { grab(true); run(0); for (int i = 0; i < ms / 10; i++) run(10); };
        auto drags = [&] { long n = dragPresses - p0; p0 = dragPresses; return n; };
        std::string g = pad ? "{RB}+{LEFT} " : "[G] ", c = pad ? "{B} " : "[C] ";
        hold(100); assert(!drags()); grab(false); std::string t = run(); assert(drags() == 1 && !carryAsk);      // drags when let go
        assert(t == g + "DRAG BODY\n" + "HOLD " + g + "CARRY BODY");
        hold(490); assert(!carryAsk); grab(false); run(); assert(drags() == 1 && !carryAsk);                     // just under
        hold(510); assert(carryAsk && !drags()); hold(1000); carryAsk = false; run(); assert(!carryAsk); grab(false); run(); assert(!drags() && !carryAsk);   // once, and nothing on release
        dragging = true; t = run(); assert(t == g + "LET GO\n" + "HOLD " + g + "CARRY BODY");
        hold(100); grab(false); run(); assert(drags() == 1);                                                     // let go
        hold(600); assert(carryAsk && !drags()); shoulder = true; sh_pick = true; carryAsk = false; hold(2000);   // lifted from the drag, key still down
        sh_pick = false; hold(1000); assert(!drags() && !sh_putAsk); grab(false); run(); assert(!drags() && !sh_putAsk);
        t = run(); assert(t == g + "PUT DOWN BODY\n" + c + "THROW BODY"); STILL = false; t = run(); assert(t == g + "LET GO\n" + c + "THROW BODY");
        hold(50); assert(drags() == 1 && !sh_putAsk); grab(false); run(); assert(!drags());                       // walking: at once, no move
        STILL = true; hold(50); assert(sh_putAsk && !drags()); sh_putAsk = false; sh_put = true; assert(run() == ""); hold(900); grab(false); run(); assert(!drags() && !carryAsk && !sh_putAsk); sh_put = false;
        fling(true); run(); assert(sh_heaveAsk && carryThrowHeld); sh_heaveAsk = false; run(500); assert(!sh_heaveAsk && carryThrowHeld); fling(false); run(); assert(!carryThrowHeld);
        shoulder = dragging = false; fling(true); run(); assert(!sh_heaveAsk); fling(false); run();              // no body, no throw
        CAN = false; assert(run() == g + "DRAG BODY"); hold(900); assert(!carryAsk && !drags()); grab(false); run(); assert(drags() == 1); CAN = true;
        HAS = CAN = false; hold(0); assert(drags() == 1); hold(900); grab(false); run(); assert(!drags() && !carryAsk); assert(run() == g + "DRAG BODY"); HAS = CAN = true;   // no animations: as in v1.3.0
        cfg.dragCrouched = true; assert(run() == "HOLD " + g + "CARRY BODY"); hold(100); grab(false); run(); assert(!drags()); CAN = false; assert(run() == "");
        LOW = true; assert(run() == g + "DRAG BODY"); hold(100); grab(false); run(); assert(drags() == 1); dragging = true; LOW = false; hold(100); grab(false); run(); assert(drags() == 1); dragging = false; cfg.dragCrouched = false; CAN = true;
    }
    in.key['W'] = true; run(); in.key['W'] = false;
    { std::string h = helpText(); assert(h.find("HOLD [G] / {RB}+{LEFT}  CARRY BODY") != std::string::npos && h.find("THROW CARRIED BODY") != std::string::npos); HAS = false; assert(helpText().find("CARRY") == std::string::npos); }
    loadConfig("BreakDoors=0\n"); assert(!cfg.breakDoors); loadConfig(""); assert(cfg.breakDoors); loadConfig("FarThrow=99\nFarThrowUp=x\nFarThrowLimp=0\n"); assert(cfg.farThrow == 25 && cfg.farUp >= 0 && cfg.farLimp == .5f); loadConfig(""); assert(cfg.farThrow == 8 && cfg.farUp == 4.5f && cfg.farLimp == 3);
    loadConfig("CarryHold=9\nBodyCarry=0\nDragCrouched=1\nCarryThrow=V\nCarryThrowPad=Y\n"); assert(cfg.carryHold == 2 && !cfg.bodyCarry && cfg.dragCrouched && cfg.carryThrow.key == 'V' && cfg.carryThrowPad.mask == 0x8000);
    loadConfig(""); assert(cfg.carryHold == .5f && cfg.bodyCarry && !cfg.dragCrouched && cfg.carryThrow.key == 'C' && cfg.carryThrowPad.mask == 0x2000 && cfg.invisible.key == 0x76 && cfg.h2h.key == 0x77);
    { bool miss = false; std::string full = completeIni("Drag=H\nDragLiving=1\n", miss); assert(miss && full.find("BodyCarry=1") != std::string::npos && full.find("Drag=H") != std::string::npos && full.find("DragLiving=1") != std::string::npos); }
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
