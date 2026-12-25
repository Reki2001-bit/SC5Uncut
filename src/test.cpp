#include <cassert>
#include "core.h"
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
std::vector<u32> scanMem(const void *p, size_t n, bool, u32 align) {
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
static std::vector<std::pair<int,bool> > sent;
void sendKey(int k, bool d) { sent.push_back({k, d}); }

static const u32 BASE = 0x1100000;
static void name(u32 i, const char *s) { u32 e = 0x1200000 + i*64; put(BASE + i*4, e); put(e, 0); put(e+4, 0); for (size_t k = 0; k <= strlen(s); k++) M[e+8+k] = s[k]; }
static void cls(u32 at, u32 nameIdx) { put(at + 0x20, nameIdx); }
static void flt(u32 a, float f) { u32 v; memcpy(&v, &f, 4); put(a, v); }

int main() {
    const char *names[] = {"None","m_bEnableH2HReal","InterrogateDropState","m_bGodMode","m_bInvincible","binvisible",
        "MovementState","InterrogateWalkState","BoolProperty","EPawn","HumanShieldThrowState"};
    for (u32 i = 0; i < 11; i++) name(i, names[i]);
    cls(0x3000000, 6); cls(0x3100000, 7); cls(0x3300000, 10); cls(0x3400000, 8); cls(0x3500000, 9);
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
    // interrogate mode
    t = tap('V'); assert(t == "[V] INTERROGATE MODE");
    assert(rd32(G1+0xA54) == 0x02000020 && rd32(G2+0xA54) == 0x02000000);
    assert(run(2000) == "");
    put(SM+0x30, 0x3150000);                       // grabbed him
    assert(run() == "[V] RELEASE");
    tap('V'); assert(calls.size() == 1 && calls[0] == 2 && rd32(SM+0x2C) == 0 && interMode);
    put(SM+0x30, 0x3050000);
    // controller: combo and A
    in.buttons = 0x208; t = run(); in.buttons = 0; run(); assert(t == "{RB}+{RIGHT} INTERROGATE MODE" && !interMode == false);
    in.buttons = 0x208; run(); in.buttons = 0; run(); assert(interMode);      // "on" again stays on
    in.buttons = 0x204; t = run(); in.buttons = 0; run(); assert(t == "{RB}+{LEFT} KILL MODE" && !interMode);
    printf("%s\n", helpText().c_str());
    for (int i = 0; i < 200; i++) run(); assert(rd32(G1+0xA54) == 0x02000000);
    in.buttons = 0x1000; run(); in.buttons = 0; run(); assert(calls.size() == 1);   // A does nothing normally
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
    assert(tap(0x70).find("CONVICTION UNCUT V1.0.0") != std::string::npos);
    for (int i = 0; i < 1300; i++) run();
    in.buttons = 0x20; assert(run().find("CONVICTION UNCUT V1.0.0") == std::string::npos);
    assert(run(900).find("CONVICTION UNCUT V1.0.0") == std::string::npos);
    assert(run(200).find("CONVICTION UNCUT V1.0.0") != std::string::npos);
    in.buttons = 0; assert(run().find("CONVICTION UNCUT V1.0.0") == std::string::npos);
    in.foreground = false; in.buttons = 0x100; run(); assert(rd8(THROW_ADDR) == 0x33);
    // bad ini values fall back
    loadConfig("[Keys]\r\nThrow=banana\r\nReleasePad=Y ; comment\r\n[HUD]\r\nHeight=80\r\n");
    assert(cfg.throwKey.key == 'X' && cfg.releasePad.mask == 0x8000 && cfg.height == 80);
    loadConfig("[HUD]\nButtonStyle=bw\n"); assert(cfg.monoButtons);
    loadConfig(""); assert(!cfg.monoButtons);
    puts("ALL TESTS PASSED");
}
