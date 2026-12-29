// Player 2's melee button. The mod presses player 1's melee key on the keyboard, but player 2 has only a controller: for the length of one press the
// game reads B as held on his controller, on top of what he holds himself. Nothing is taken away from his input.
typedef DWORD (WINAPI *PadRead)(DWORD, PadState *);
static PadRead p_real[8]; static volatile long p_reads[8]; static int p_hooks = 0; static volatile int p_pad = -1;
static DWORD padAdd(int k, DWORD who, PadState *s) {
    DWORD r = p_real[k](who, s);
    if (r == 0 && s && (int)who == p_pad) { InterlockedIncrement(&p_reads[k]); if ((press2 && GetTickCount() - grabAt2 < 260) || (winDown2 && GetTickCount() - winDownAt[1] < 260)) { s->buttons |= 0x2000; s->packet ^= 0x40000000; } }      // a new number, or the game may think nothing changed
    return r;
}
template <int K> static DWORD WINAPI padHook(DWORD who, PadState *s) { return padAdd(K, who, s); }
static void padHooks(int pad) {                                // once, when split screen begins
    static bool done = false; p_pad = pad; if (done || pad < 0) return; done = true;
    static const PadRead ours[8] = {padHook<0>, padHook<1>, padHook<2>, padHook<3>, padHook<4>, padHook<5>, padHook<6>, padHook<7>}; std::set<void *> seen;
    MH_STATUS st = MH_Initialize(); if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) return;
    for (const char *dll : {"xinput1_3.dll", "xinput1_4.dll", "xinput9_1_0.dll", "xinput1_2.dll", "xinput1_1.dll"}) for (int ex = 0; ex < 2; ex++) {
        HMODULE h = GetModuleHandleA(dll); void *f = h ? (void *)GetProcAddress(h, ex ? (LPCSTR)100 : "XInputGetState") : NULL;       // 100 = the same with the guide button
        if (!f || p_hooks >= 8 || !seen.insert(f).second) continue;
        if (MH_CreateHook(f, (void *)ours[p_hooks], (void **)&p_real[p_hooks]) == MH_OK && MH_EnableHook(f) == MH_OK) p_hooks++; else note("player 2: %s could not be hooked", dll);
    }
    note("player 2: controller %d, %d places where it is read", pad + 1, p_hooks);
}
