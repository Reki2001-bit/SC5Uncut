// Blacklist's carry moves are made for a standing Sam, so nothing is lifted while he is crouched, and he is stood up again if he gets crouched during a carry.
// CharacterControl.m_bIsInCrouch = the crouch switch (Sam's stance follows it); Actor.CollisionHeight = 90 standing, 48 crouched.
static u32 q_sam = 0, q_ctl = 0, q_off = 0, q_mask = 0, q_high = 0, q_gun = 0; static volatile bool q_busy = false; static volatile long q_stood = 0;
// CharacterControl's own "crouch on/off", 004A4E4C, thiscall (byte on): every crouch goes through it, whichever key, button or script asked (crouch look test).
// While Sam lifts or carries, only "on" is refused; standing up always works and the player's input is not touched.
static const u32 CROUCH_SET = 0x004A4E4C; typedef void(__fastcall *CrouchFn)(u32 self, void *edx, u32 on); static CrouchFn oCrouch = NULL; static volatile long q_refused = 0; static int q_hook = 0;
static void __fastcall hkCrouch(u32 self, void *edx, u32 on) { if ((on & 255) && (carrying || q_busy) && self == q_ctl && q_sam == sam) { q_refused = q_refused + 1; return; } oCrouch(self, edx, on); }
static void crouchHook() {
    static const unsigned char want[27] = {0x8D, 0x81, 0xFC, 0x05, 0x00, 0x00, 0x0F, 0xB6, 0x4C, 0x24, 0x04, 0xC1, 0xE1, 0x06, 0x33, 0x08, 0x83, 0xE1, 0x40, 0x31, 0x08, 0xC2, 0x04, 0x00}; unsigned char have[24];
    if (q_hook) return; q_hook = -1; if (!grab(CROUCH_SET, have, 24) || memcmp(have, want, 24)) { note("crouch: the game's crouch function looks DIFFERENT, left alone (he is only stood up again)"); return; }
    MH_STATUS s = MH_Initialize(); if (s != MH_OK && s != MH_ERROR_ALREADY_INITIALIZED) return; void *f = (void *)(uintptr_t)CROUCH_SET;
    if (MH_CreateHook(f, (void *)hkCrouch, (void **)&oCrouch) == MH_OK && MH_EnableHook(f) == MH_OK) { q_hook = 1; note("crouch: the game's crouch function is watched"); } else note("crouch: the game's crouch function could not be hooked");
}
static void crouchTell() { static bool was = false; bool now = carrying || q_busy; if (was && !now) { note("crouch while carrying: refused %ld times, stood up again %ld times", q_refused, q_stood); q_refused = q_stood = 0; } was = now; }
static void crouchFind() {                                    // watcher's thread, once for every new Sam
    if (!samValid() || q_sam == sam) return; u32 c = w_object(sam, "Controller"), off = 0, mask = 0; if (!c) return;
    for (auto &p : w_props["CharacterControl"]) if (p.type == 'b' && lower(p.name) == "m_bisincrouch") { off = p.off; mask = p.mask; }
    for (auto &p : w_props["Actor"]) if (p.type == 'f' && lower(p.name) == "collisionheight") q_high = p.off;
    for (auto &p : w_props["EPawn"]) if (p.type == 'o' && lower(p.name) == "currentweapon") q_gun = p.off;     // empty while his hands are free
    crouchHook();
    q_ctl = off ? c : 0; q_off = off; q_mask = mask; q_sam = sam; note("crouch: switch at +%X bit %08X, height at +%X, weapon at +%X, now %s", off, mask, q_high, q_gun, off && rd32(c + off) & mask ? "crouched" : "standing");
}
static bool crouchSwitch() { return q_ctl && q_sam == sam && samValid() && (rd32(q_ctl + q_off) & q_mask); }
static bool crouched() { if (!samValid()) return false; float h = q_high ? rdf(sam + q_high) : 90; return crouchSwitch() || (h > 20 && h < 65); }
static bool armed() { return q_gun && q_sam == sam && samValid() && rd32(sam + q_gun); }
static void crouchFrame() {                                   // game's thread
    static int times = 0; if (!carrying && !q_busy) { times = 0; return; }
    if (!crouchSwitch() || times >= 300) return; if (!times++) note("crouch: Sam got crouched while carrying, standing him up"); q_stood = q_stood + 1;
    wr32(q_ctl + q_off, rd32(q_ctl + q_off) & ~q_mask);
}
