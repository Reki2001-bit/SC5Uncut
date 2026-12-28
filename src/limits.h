// What Sam may not do while he carries: the game's own switches, found in its level jobs .
// Runs on the game's own thread once per HUD update; everything is given back when the carry ends.
static const u32 AT_CAP = 0xBC4, AT_ACTIONS = 0x734, FN_BLOCK = 0x5ABF78, FN_ALLOW = 0x5ABDA2;
typedef void(__fastcall *ActionFn)(u32 self, void *edx, const u32 *name, u32 *value);
static ActionFn l_block = (ActionFn)(uintptr_t)FN_BLOCK, l_allow = (ActionFn)(uintptr_t)FN_ALLOW; static int l_code = 0;   // 1 = as expected, -1 = other game code
// name and command as in the game's action list; an entry only stops exactly that pair (test 11: drawing and quick cover slipped through)
static const char *const L_NAMES[][2] = {
    {"CoverNavStartState", ""}, {"CoverNavStartState", "InstantCheck"}, {"CoverToCoverMkIIState", ""}, {"CoverThrowGrenadeState", ""}, {"RollState", ""}, {"SlideOnGroundState", ""}, {"SlideOnGroundState", "Crouch"},
    {"ToggleCrouch", ""}, {"TogglePrecisionMode", ""}, {"ForceShoot", ""},
    {"WeaponUtilityState", "Equip"}, {"WeaponUtilityState", "Cycle"}, {"WeaponUtilityState", "DrawReload"}, {"WeaponUtilityState", "EquipPrimary"}, {"WeaponUtilityState", "EquipAlternate"},
    {"ReloadFireWeaponState", ""}, {"ReloadFireWeaponState", "AutoReloadTimer"}, {"ReloadFireWeaponState", "EmptyOnly"},
    {"PrepareAttackState", ""}, {"PrepareAttackState", "Execute"}, {"KillEvent", ""}, {"PreInterrogateState", ""}, {"PreInterrogateFailedState", ""}, {"ExoticInterrogationState", ""}, {"AttackDoorState", ""}, {"AttackDoorState", "DirectionalTarget"}, {"StartCarAlarmState", ""},
    {"MarkAndExecReloadState", ""}, {"MarkAndExecWeaponUtilityState", "Drop"}, {"MarkAndExecWeaponUtilityState", "Equip"},
    {"MarkExecutionIdleState", "AttackingPawn"}, {"MarkExecutionIdleState", "Pawn"}, {"MarkExecutionIdleState", "Trap"}, {"MarkExecutionIdleState", "Light"}, {"MarkExecutionIdleState", "Grenade"}, {"MarkExecutionIdleState", "Explosive"},
    {"MarkExecutionState", "AttackingPawn"}, {"MarkExecutionState", "Pawn"}, {"MarkExecutionState", "Trap"}, {"MarkExecutionState", "Light"}, {"MarkExecutionState", "Grenade"}, {"MarkExecutionState", "Explosive"},
    {"ThrowGrenadeState", ""}, {"UseStickyCamState", "Normal"}, {"UsePortableEMPState", ""}, {"UseMineDetonatorState", ""},
    {"GeoVertPipeNavStartState", ""}, {"GeoVertPipeJumpState", ""}, {"GeoLedgeJumpState", ""}, {"Geo1uJumpState", ""}, {"GeoHorPipeJumpState", ""}, {"GeoRailingJumpState", ""}, {"GeoDropToLedgeState", ""}, {"GeoDropToLedgeState", "SlideDrop"}, {"GenericJumpState", ""}};
static const char *const L_BITS[] = {"m_bPauseShooting", "m_bPauseCrouchState", "m_bDisableRoll", "m_bDisablePickUp", "m_bDisableH2H"};
struct Named { u32 ix, cmd; const char *text, *cmdText; };
static std::vector<Named> l_names; static std::vector<Prop> l_bits; static volatile bool l_ready = false;
static void limitsLoad() {                                    // once, off the game's thread
    std::map<std::string, u32> ix; for (auto &n : L_NAMES) { ix[lower(n[0])] = 0; if (n[1][0]) ix[lower(n[1])] = 0; } size_t left = ix.size();
    for (u32 i = 1; i < 0x40000 && left; i++) { u32 e = rd32(nameBase + i * 4); if (!e) continue; auto it = ix.find(lower(rdstr(e + 8))); if (it != ix.end() && !it->second) { it->second = i; left--; } }
    for (auto &n : L_NAMES) { u32 a = ix[lower(n[0])], c = n[1][0] ? ix[lower(n[1])] : 0; if (a && (c || !n[1][0])) l_names.push_back({a, c, n[0], n[1]}); else note("limits: the game has no name %s %s", n[0], n[1]); }
    for (auto b : L_BITS) { bool got = false; for (auto &p : w_props["EPlayerPawn"]) if (p.type == 'b' && lower(p.name) == lower(b)) { l_bits.push_back(p); note("limits: %s at +%X, bit %08X", b, p.off, p.mask); got = true; break; } if (!got) note("limits: %s not found", b); }
    static const unsigned char A[] = {0x55, 0x8B, 0xEC, 0x51, 0x51, 0x8B, 0x45, 0x08, 0x56, 0x8B, 0x30, 0x85, 0xF6, 0x57, 0x8B, 0xF9}, B[] = {0x8B, 0x44, 0x24, 0x04, 0x83, 0x38, 0x00, 0x56, 0x8B, 0xF1, 0x74, 0x1C, 0xFF, 0x74, 0x24, 0x0C};
    unsigned char a[16], b[16]; if (!l_code) l_code = grab(FN_BLOCK, a, 16) && grab(FN_ALLOW, b, 16) && !memcmp(a, A, 16) && !memcmp(b, B, 16) ? 1 : -1;
    note("limits: %u actions, %u switches, game code %s", (u32)l_names.size(), (u32)l_bits.size(), l_code > 0 ? "as expected" : "DIFFERENT, actions are not blocked"); l_ready = true;
}
static u32 l_sam = 0; static std::vector<Named> l_mine; static std::map<u32, u32> l_added;   // what WE switched on, for this Sam
static bool l_listed(u32 list, const Named &w) { u32 d = rd32(list + 0x60), n = rd32(list + 0x64); if (n > 500) return true; for (u32 i = 0; i < n; i++) if (rd32(d + i * 8) == w.ix && rd32(d + i * 8 + 4) == w.cmd) return true; return false; }
static bool l_listOk(u32 list) { u32 vt = rd32(list); return list > 0x10000 && vt >= 0xF29000 && vt < 0x1265000 && rd32(list + 0x64) <= 500; }
#include "crouch.h"
// Run or walk is the STRENGTH of the movement input (CharacterControl aForward/aStrafe): 1 = run, 0.5 = walk. r_size() tells whether the player wants to
// move. Sam is slowed down by his speed cap (pace() in carry.h) and strength.h; keys and stick are never touched.
static u32 r_sam = 0, r_ctl = 0, r_fwd = 0, r_side = 0; static float r_most = 0;
static float r_size() { return std::max(std::fabs(rdf(r_ctl + r_fwd)), std::fabs(rdf(r_ctl + r_side))); }
#include "strength.h"
static void runFind() {                                        // off the game's thread, after a new Sam
    r_ctl = 0; u32 c = w_object(sam, "Controller"); if (!c) return;
    for (auto &k : w_chain(c)) for (auto &p : w_props[k]) { if (lower(p.name) == "aforward") r_fwd = p.off; if (lower(p.name) == "astrafe") r_side = p.off; }
    note("run: controls %08X, input at +%X +%X", c, r_fwd, r_side); if (r_fwd && r_side) { r_sam = sam; r_ctl = c; strengthHook(); }
}
// notices when a running move begins again; true = it was far enough along, so it ends here instead of playing twice
struct Again {
    const char *what; float enough, last = 0;
    bool back(float t) {
        bool again = t < last - .1f, stop = again && last >= enough;
        if (again) note("%s: BEGAN AGAIN at %.2f s, movement input %.2f, limited to %.1f%s", what, last, r_ctl && r_sam == sam ? r_size() : -1.f, y_limit(), stop ? ", ended here" : "");
        last = t; return stop;
    }
};
static void limitsFrame() {
    if (!l_ready) return;
    if (l_sam && (!samValid() || sam != l_sam)) { l_sam = 0; l_mine.clear(); l_added.clear(); }      // another level: that Sam is gone, nothing to give back
    if (!samValid()) return;
    crouchFrame(); if (carrying && r_ctl && r_sam == sam) r_most = std::max(r_most, r_size());
    if (carrying || (l_sam && carryThrowHeld)) {      // the throw key is also the game's takedown key: nothing comes back before it is let go
        for (auto &p : l_bits) { u32 v = rd32(sam + p.off); if (!(v & p.mask)) { l_added[p.off] |= p.mask; wr32(sam + p.off, v | p.mask); } }
        if (!l_sam) {
            l_sam = sam; u32 list = rd32(sam + AT_ACTIONS);
            if (l_code > 0 && l_listOk(list)) { for (auto &n : l_names) if (lower(nameOf(n.ix)) == lower(n.text) && (!n.cmd || lower(nameOf(n.cmd)) == lower(n.cmdText)) && !l_listed(list, n)) { u32 ix = n.ix, cmd = n.cmd; l_block(list, NULL, &ix, &cmd); if (l_listed(list, n)) l_mine.push_back(n); } }
            note("limits ON: %u actions blocked", (u32)l_mine.size());
        }
    } else if (l_sam) {
        u32 list = rd32(sam + AT_ACTIONS); int back = 0;
        if (l_listOk(list)) for (auto &n : l_mine) { u32 ix = n.ix, cmd = n.cmd; l_allow(list, NULL, &ix, &cmd); back += !l_listed(list, n); }
        for (auto &a : l_added) wr32(sam + a.first, rd32(sam + a.first) & ~a.second);
        note("limits OFF: %d of %u actions allowed again; strongest movement input %.2f (1 = run, 0.5 = walk), lowered %ld times", back, (u32)l_mine.size(), r_most, y_lowered); r_most = 0; y_lowered = 0; l_sam = 0; l_mine.clear(); l_added.clear();
    }
}
static void (*l_before)() = NULL; static void (*volatile doorFrame)() = NULL;      // doors.h
static void l_each() { if (l_before) l_before(); limitsFrame(); if (doorFrame) doorFrame(); }
static void limitsHook() { void (*now)() = g_eachFrame; if (now && now != l_each) { l_before = now; g_eachFrame = l_each; note("limits: running with the game's own updates"); } }
