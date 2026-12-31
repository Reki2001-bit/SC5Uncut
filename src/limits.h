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
static void l_check() {
    static const unsigned char A[] = {0x55, 0x8B, 0xEC, 0x51, 0x51, 0x8B, 0x45, 0x08, 0x56, 0x8B, 0x30, 0x85, 0xF6, 0x57, 0x8B, 0xF9}, B[] = {0x8B, 0x44, 0x24, 0x04, 0x83, 0x38, 0x00, 0x56, 0x8B, 0xF1, 0x74, 0x1C, 0xFF, 0x74, 0x24, 0x0C};
    unsigned char a[16], b[16]; if (!l_code) l_code = grab(FN_BLOCK, a, 16) && grab(FN_ALLOW, b, 16) && !memcmp(a, A, 16) && !memcmp(b, B, 16) ? 1 : -1;
}
static void limitsLoad() {                                    // once, off the game's thread
    std::map<std::string, u32> ix; for (auto &n : L_NAMES) { ix[lower(n[0])] = 0; if (n[1][0]) ix[lower(n[1])] = 0; } size_t left = ix.size();
    for (u32 i = 1; i < 0x40000 && left; i++) { u32 e = rd32(nameBase + i * 4); if (!e) continue; auto it = ix.find(lower(rdstr(e + 8))); if (it != ix.end() && !it->second) { it->second = i; left--; } }
    for (auto &n : L_NAMES) { u32 a = ix[lower(n[0])], c = n[1][0] ? ix[lower(n[1])] : 0; if (a && (c || !n[1][0])) l_names.push_back({a, c, n[0], n[1]}); else note("limits: the game has no name %s %s", n[0], n[1]); }
    for (auto b : L_BITS) { bool got = false; for (auto &p : w_props["EPlayerPawn"]) if (p.type == 'b' && lower(p.name) == lower(b)) { l_bits.push_back(p); note("limits: %s at +%X, bit %08X", b, p.off, p.mask); got = true; break; } if (!got) note("limits: %s not found", b); }
    l_check();
    note("limits: %u actions, %u switches, game code %s", (u32)l_names.size(), (u32)l_bits.size(), l_code > 0 ? "as expected" : "DIFFERENT, actions are not blocked"); l_ready = true;
}
// what WE switched on, for this Sam
static u32 l_sam_[2] = {};
#define l_sam l_sam_[c_two]
static std::vector<Named> l_mine_[2] = {};
#define l_mine l_mine_[c_two]
static std::map<u32, u32> l_added_[2] = {};
#define l_added l_added_[c_two]
static bool l_listed(u32 list, const Named &w) { u32 d = rd32(list + 0x60), n = rd32(list + 0x64); if (n > 500) return true; for (u32 i = 0; i < n; i++) if (rd32(d + i * 8) == w.ix && rd32(d + i * 8 + 4) == w.cmd) return true; return false; }
static bool l_listOk(u32 list) { u32 vt = rd32(list); return list > 0x10000 && vt >= 0xF29000 && vt < 0x1265000 && rd32(list + 0x64) <= 500; }
#include "crouch.h"
// Run or walk is the STRENGTH of the movement input (CharacterControl aForward/aStrafe): 1 = run, 0.5 = walk. r_size() tells whether the player wants to
// move. Sam is slowed down by his speed cap (pace() in carry.h) and strength.h; keys and stick are never touched.
static u32 r_sam[2] = {}, r_ctl[2] = {}, r_fwd = 0, r_side = 0;
static float r_most_[2] = {};
#define r_most r_most_[c_two]
static bool r_ok() { return r_ctl[c_two] && r_sam[c_two] == cMe(); }
static float r_size() { return std::max(std::fabs(rdf(r_ctl[c_two] + r_fwd)), std::fabs(rdf(r_ctl[c_two] + r_side))); }
#include "strength.h"
static void runFind(int two) {                                        // off the game's thread, after a new Sam
    u32 me = manOf(two); if (!me || r_sam[two] == me) return; r_ctl[two] = 0; u32 c = w_object(me, "Controller"); if (!c) return;
    for (auto &k : w_chain(c)) for (auto &p : w_props[k]) { if (lower(p.name) == "aforward") r_fwd = p.off; if (lower(p.name) == "astrafe") r_side = p.off; }
    note("run: player %d, controls %08X, input at +%X +%X", two + 1, c, r_fwd, r_side); if (r_fwd && r_side) { r_ctl[two] = c; r_sam[two] = me; strengthHook(); }
}
// notices when a running move begins again; true = it was far enough along, so it ends here instead of playing twice
struct Again {
    const char *what; float enough, last = 0;
    bool back(float t) {
        bool again = t < last - .1f, stop = again && last >= enough;
        if (again) note("%s: BEGAN AGAIN at %.2f s, movement input %.2f, limited to %.1f%s", what, last, r_ok() ? r_size() : -1.f, y_limit(), stop ? ", ended here" : "");
        last = t; return stop;
    }
};
static void limitsFor() {
    if (l_sam && (!cValid() || cMe() != l_sam)) { l_sam = 0; l_mine.clear(); l_added.clear(); }      // another level: that Sam is gone, nothing to give back
    if (!cValid()) return;
    const u32 me = cMe(); crouchFrame(); if (carrying && r_ok()) r_most = std::max(r_most, r_size());
    if (carrying || (camHolds && !c_two) || (l_sam && carryThrowHeld)) {      // the throw key is also the game's takedown key: nothing comes back before it is let go
        for (auto &p : l_bits) { u32 v = rd32(me + p.off); if (!(v & p.mask)) { l_added[p.off] |= p.mask; wr32(me + p.off, v | p.mask); } }
        if (!l_sam) {
            l_sam = me; u32 list = rd32(me + AT_ACTIONS);
            if (l_code > 0 && l_listOk(list)) { for (auto &n : l_names) if (lower(nameOf(n.ix)) == lower(n.text) && (!n.cmd || lower(nameOf(n.cmd)) == lower(n.cmdText)) && !l_listed(list, n)) { u32 ix = n.ix, cmd = n.cmd; l_block(list, NULL, &ix, &cmd); if (l_listed(list, n)) l_mine.push_back(n); } }
            note("limits ON: player %d, %u actions blocked", c_two + 1, (u32)l_mine.size());
        }
    } else if (l_sam) {
        u32 list = rd32(me + AT_ACTIONS); int back = 0;
        if (l_listOk(list)) for (auto &n : l_mine) { u32 ix = n.ix, cmd = n.cmd; l_allow(list, NULL, &ix, &cmd); back += !l_listed(list, n); }
        for (auto &a : l_added) wr32(me + a.first, rd32(me + a.first) & ~a.second);
        note("limits OFF: %d of %u actions allowed again; strongest movement input %.2f (1 = run, 0.5 = walk), lowered %ld times", back, (u32)l_mine.size(), r_most, y_lowered); r_most = 0; y_lowered = 0; l_sam = 0; l_mine.clear(); l_added.clear();
    }
}
static void limitsFrame() { if (l_ready) for (int p = 0; p < 2; p++) { As as(p); limitsFor(); } }
static void (*l_before)() = NULL; static void (*volatile doorFrame)() = NULL, (*volatile moveFrame)() = NULL, (*volatile windowFrame)() = NULL, (*volatile camFrame)() = NULL, (*volatile sideFrame)() = NULL;      // doors.h
static void l_each() { if (l_before) l_before(); limitsFrame(); if (doorFrame) doorFrame(); if (moveFrame) moveFrame(); if (windowFrame) windowFrame(); if (camFrame) camFrame(); if (sideFrame) sideFrame(); }
static void limitsHook() { void (*now)() = g_eachFrame; if (now && now != l_each) { l_before = now; g_eachFrame = l_each; note("limits: running with the game's own updates"); } }
