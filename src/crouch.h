// Blacklist's carry moves are made for a standing Sam, so nothing is lifted while he is crouched, and he is stood up again if he gets crouched during a carry.
// CharacterControl.m_bIsInCrouch = the crouch switch (Sam's stance follows it); Actor.CollisionHeight = 90 standing, 48 crouched.
static u32 q_sam[2] = {}, q_ctl[2] = {}, q_off = 0, q_mask = 0, q_high = 0, q_gun = 0; static volatile bool q_busy_[2] = {};
#define q_busy q_busy_[c_two]
 static volatile long q_stood = 0;
// CharacterControl's own "crouch on/off", 004A4E4C, thiscall (byte on): every crouch goes through it, whichever key, button or script asked (crouch look test).
// While Sam lifts or carries, only "on" is refused; standing up always works and the player's input is not touched.
static const u32 CROUCH_SET = 0x004A4E4C; typedef void(__fastcall *CrouchFn)(u32 self, void *edx, u32 on); static CrouchFn oCrouch = NULL; static volatile long q_refused = 0; static int q_hook = 0;
static void __fastcall hkCrouch(u32 self, void *edx, u32 on) { if ((on & 255) && self) for (int p = 0; p < 2; p++) if ((carrying_[p] || q_busy_[p]) && self == q_ctl[p] && q_sam[p] == (p ? (u32)g_secondSam : sam)) { q_refused = q_refused + 1; return; } oCrouch(self, edx, on); }
static void crouchHook() {
    static const unsigned char want[27] = {0x8D, 0x81, 0xFC, 0x05, 0x00, 0x00, 0x0F, 0xB6, 0x4C, 0x24, 0x04, 0xC1, 0xE1, 0x06, 0x33, 0x08, 0x83, 0xE1, 0x40, 0x31, 0x08, 0xC2, 0x04, 0x00}; unsigned char have[24];
    if (q_hook) return; q_hook = -1; if (!grab(CROUCH_SET, have, 24) || memcmp(have, want, 24)) { note("crouch: the game's crouch function looks DIFFERENT, left alone (he is only stood up again)"); return; }
    MH_STATUS s = MH_Initialize(); if (s != MH_OK && s != MH_ERROR_ALREADY_INITIALIZED) return; void *f = (void *)(uintptr_t)CROUCH_SET;
    if (MH_CreateHook(f, (void *)hkCrouch, (void **)&oCrouch) == MH_OK && MH_EnableHook(f) == MH_OK) { q_hook = 1; note("crouch: the game's crouch function is watched"); } else note("crouch: the game's crouch function could not be hooked");
}
static void crouchTell() { static bool was = false; bool now = carrying_[0] || q_busy_[0] || carrying_[1] || q_busy_[1]; if (was && !now) { note("crouch while carrying: refused %ld times, stood up again %ld times", q_refused, q_stood); q_refused = q_stood = 0; } was = now; }
static void crouchFind(int two) {                                    // watcher's thread, once for every new Sam
    u32 me = manOf(two); if (!me || q_sam[two] == me) return; u32 c = w_object(me, "Controller"), off = 0, mask = 0; if (!c) return;
    for (auto &p : w_props["CharacterControl"]) if (p.type == 'b' && lower(p.name) == "m_bisincrouch") { off = p.off; mask = p.mask; }
    for (auto &p : w_props["Actor"]) if (p.type == 'f' && lower(p.name) == "collisionheight") q_high = p.off;
    for (auto &p : w_props["EPawn"]) if (p.type == 'o' && lower(p.name) == "currentweapon") q_gun = p.off;     // empty while his hands are free
    crouchHook();
    q_ctl[two] = off ? c : 0; q_off = off; q_mask = mask; q_sam[two] = me; note("crouch: player %d, switch at +%X bit %08X, height at +%X, weapon at +%X, now %s", two + 1, off, mask, q_high, q_gun, off && rd32(c + off) & mask ? "crouched" : "standing");
}
static bool crouchSwitch(int p) { return q_ctl[p] && q_sam[p] == manOf(p) && (rd32(q_ctl[p] + q_off) & q_mask); }
static bool crouched(int p) { u32 me = manOf(p); if (!me) return false; float h = q_high ? rdf(me + q_high) : 90; return crouchSwitch(p) || (h > 20 && h < 65); }
static bool armed(int p) { u32 me = manOf(p); return q_gun && me && q_sam[p] == me && rd32(me + q_gun); }
static void crouchFrame() {                                   // game's thread
    static int count[2] = {}; int &times = count[c_two]; if (!carrying && !q_busy) { times = 0; return; }
    if (!crouchSwitch(c_two) || times >= 300) return; if (!times++) note("crouch: Sam got crouched while carrying, standing him up"); q_stood = q_stood + 1;
    u32 at = q_ctl[c_two] + q_off; wr32(at, rd32(at) & ~q_mask);
}
