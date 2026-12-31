// Sam only walks while he carries, and a movement key still held must not disturb a pickup, throw or put-down (run input made those begin again).
// 007D14C6 (CharacterControl, thiscall, two float pointers) turns the stored input, aForward / aStrafe, into the direction Sam is asked to go.
// It is handed a lowered input for that moment: 0.5 while he carries, 0 while a move of ours holds him in place. The stored input itself, the keys
// and the stick stay as they are.
// > 0 while a move of ours holds Sam in place
static volatile int l_still_[2] = {};
#define l_still l_still_[c_two]
static volatile long y_lowered = 0; static int y_hook = 0;
static const u32 INPUT_WAY = 0x007D14C6; typedef void(__fastcall *WayFn)(u32 self, void *edx, float *x, float *y); static WayFn oWay = NULL;
static float y_limitOf(int p) { return l_still_[p] > 0 || (camHolds && !p) ? 0 : carrying_[p] ? .5f : 99; }
static float y_limit() { return y_limitOf(c_two); }
static void __fastcall hkWay(u32 self, void *edx, float *x, float *y) {
    int p = self && self == r_ctl[1] && r_sam[1] == g_secondSam; float m = y_limitOf(p); if (m > 50 || !self || self != r_ctl[p] || r_sam[p] != (p ? (u32)g_secondSam : sam)) { oWay(self, edx, x, y); return; }
    float &f = *(float *)(uintptr_t)(self + 0x444), &s = *(float *)(uintptr_t)(self + 0x448); const float f0 = f, s0 = s, big = std::max(std::fabs(f0), std::fabs(s0));
    if (!(big > m)) { oWay(self, edx, x, y); return; }
    f = f0 * m / big; s = s0 * m / big; oWay(self, edx, x, y); f = f0; s = s0; y_lowered = y_lowered + 1;
}
static void strengthHook() {
    static const unsigned char want[29] = {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x18, 0xD9, 0x81, 0x44, 0x04, 0, 0, 0xD9, 0x81, 0x48, 0x04, 0, 0, 0xD9, 0xF3, 0xD9, 0x5D, 0xE8, 0xD9, 0x81, 0x48, 0x04, 0, 0}; unsigned char have[29];
    if (y_hook || !(r_ctl[0] || r_ctl[1])) return; y_hook = -1;
    if (r_fwd != 0x444 || r_side != 0x448 || !grab(INPUT_WAY, have, 29) || memcmp(have, want, 29)) { note("strength: the game's input function looks DIFFERENT, left alone (only the speed cap slows him)"); return; }
    MH_STATUS st = MH_Initialize(); if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) return; void *f = (void *)(uintptr_t)INPUT_WAY;
    if (MH_CreateHook(f, (void *)hkWay, (void **)&oWay) == MH_OK && MH_EnableHook(f) == MH_OK) { y_hook = 1; note("strength: Sam walks while he carries"); } else note("strength: the game's input function could not be hooked");
}
