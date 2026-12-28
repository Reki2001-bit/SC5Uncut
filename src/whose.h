// ---- whose moves: both characters use the same table of moves, but each one gets his own animations out of it
// The game fetches an entry's animation in one small function, and the move model it works for is at hand then (a register or the nearest words of the stack).
// The table itself holds the moves of whoever began to carry first (o_lead). The other one, and anybody without a body, gets his own copy of the entry.
static const u32 FETCH = 0x004CAAA1; struct View { u32 d[0x22]; };      // 0x88 bytes = one entry
static u32 o_ent[300]; static View o_orig[300], o_view[2][300]; static volatile long o_count = 0; static volatile bool o_on[2] = {}; static volatile int o_lead = -1;
static volatile u32 o_low = 0, o_high = 0, o_man[2][4] = {}; static volatile bool o_hooked = false; static volatile long o_given = 0, o_kept = 0, o_unknown = 0;
static CRITICAL_SECTION o_lock; struct Locked { Locked() { EnterCriticalSection(&o_lock); } ~Locked() { LeaveCriticalSection(&o_lock); } };      // for our own threads; never held for long, and not by the game's
static int o_find(u32 e) { long n = o_count; if (!n || e < o_low || e > o_high) return -1; for (long i = 0; i < n; i++) if (o_ent[i] == e) return (int)i; return -1; }
static int o_whose(u32 v) { if (v) for (int p = 0; p < 2; p++) for (int i = 0; i < 4; i++) if (v == o_man[p][i]) return p; return -1; }
extern "C" __attribute__((used)) u32 __cdecl o_pick(u32 entry, const u32 *regs) {          // regs: edi esi ebp esp ebx edx ecx eax, then the return address; whole numbers only, the game's floating point state stays as it is
    if (!o_count || !o_man[1][0]) return entry; int i = o_find(entry); if (i < 0) return entry; const u32 *e = (const u32 *)(uintptr_t)entry; if (e[0] != ENTRY_VT) return entry;
    int who = o_whose(regs[0]); if (who < 0) who = o_whose(regs[1]); if (who < 0) who = o_whose(regs[4]);
    const u32 *top = (const u32 *)((NT_TIB *)NtCurrentTeb())->StackBase, *p = regs + 8; for (int k = 0; k < 100 && who < 0 && p + k < top; k++) who = o_whose(p[k]);
    if (who < 0) { InterlockedIncrement(&o_unknown); return entry; }
    const View &v = o_on[who] ? o_view[who][i] : o_orig[i]; if (v.d[0x34 / 4] == e[0x34 / 4]) { InterlockedIncrement(&o_kept); return entry; }
    InterlockedIncrement(&o_given); return (u32)(uintptr_t)v.d;
}
extern "C" { u32 o_next = 0; }
__attribute__((naked)) static void o_hook() { __asm__("pushal\n movl %esp, %eax\n pushl %eax\n pushl %ecx\n cld\n call _o_pick\n addl $8, %esp\n movl %eax, 24(%esp)\n popal\n jmp *_o_next\n"); }
static void whoseHook() {
    static bool tried = false; if (tried) return; tried = true;
    static const unsigned char A[] = {0x55, 0x8B, 0xEC, 0x51, 0x51, 0x56, 0x8B, 0xF1, 0x80, 0x7E, 0x28, 0x00}; unsigned char c[sizeof A];
    if (!grab(FETCH, c, sizeof c) || memcmp(c, A, sizeof A)) { note("moves: the fetch function looks different, in split screen only one can carry and both get the carrying pose"); return; }
    MH_STATUS s = MH_Initialize(); if (s != MH_OK && s != MH_ERROR_ALREADY_INITIALIZED) return; void *next = NULL;
    if (MH_CreateHook((void *)(uintptr_t)FETCH, (void *)o_hook, &next) != MH_OK) { note("moves: the fetch function could not be hooked"); return; }
    o_next = (u32)(uintptr_t)next; MemoryBarrier(); o_hooked = MH_EnableHook((void *)(uintptr_t)FETCH) == MH_OK; note("moves: %s", o_hooked ? "in split screen everybody gets his own" : "the fetch function could not be hooked");
}
static void o_fill(volatile u32 *to, u32 who) { u32 v[4] = {}; if (who && rd32(who) == SAM_VT) { u32 mesh = rd32(who + 0x210); if (rd32(mesh) == MESH_VT) { v[1] = mesh; u32 mm = rd32(mesh + 0xC4); if (rd32(mm) == MOVE_VT) v[0] = mm; } v[2] = who; v[3] = rd32(who + 0x728); } if (!v[0]) memset(v, 0, sizeof v); for (int i = 0; i < 4; i++) to[i] = v[i]; }
static void whoseFrame() { u32 two = secondSm() ? (u32)g_secondSam : 0; bool on = samValid() && two && o_count; o_fill(o_man[0], on ? sam : 0); o_fill(o_man[1], on ? two : 0); }
static bool o_same(int i, const View &v) { return entryOk(o_ent[i], v.d[0x2C / 4]) && rd32(o_ent[i] + 0x34) == v.d[0x34 / 4]; }      // the table still holds this
static void o_write(int i, const View &v) { u32 e = o_ent[i]; for (u32 o : {0x40u, 0x44u, 0x34u, 0x2Cu}) wr32(e + o, v.d[o / 4]); }
static void o_set(View &v, u32 id, u32 ref, const u32 t[2]) { v.d[0x40 / 4] = t[0]; v.d[0x44 / 4] = t[1]; v.d[0x34 / 4] = ref; v.d[0x2C / 4] = id; }
// the number of the animation an entry stands for, for this character
static u32 o_id(u32 me, u32 e) {
    if (!o_count) return rd32(e + 0x2C); Locked l; int i = o_find(e), p = me != sam && me == g_secondSam; u32 now = rd32(e + 0x2C); if (i < 0) return now;
    if (now != o_orig[i].d[0x2C / 4] && !(o_lead >= 0 && now == o_view[o_lead][i].d[0x2C / 4])) return now;      // changed by somebody else
    return (o_on[p] ? o_view[p][i] : o_orig[i]).d[0x2C / 4];
}
// While somebody carries, the entries as they were come from here
static bool o_known(std::vector<Swap> &out) { if (!o_count) return false; for (long i = 0; i < o_count; i++) { Swap s = {}; const u32 *d = o_orig[i].d; s.entry = o_ent[i]; s.id = d[0x2C / 4]; s.ref = d[0x34 / 4]; s.time[0] = d[0x40 / 4]; s.time[1] = d[0x44 / 4]; out.push_back(s); } return true; }
// this carrier's moves come on; to and toRef are filled in, those that can be used are kept in "swaps"
static void movesOn(const std::vector<Swap> &found) {
    Locked l; const int p = c_two; swaps.clear();
    if (!o_count) { long n = 0; u32 low = ~0u, high = 0; for (auto &s : found) if (n < 300 && entryOk(s.entry, s.id) && rd32(s.entry + 0x34) == s.ref && grab(s.entry, o_orig[n].d, 0x88)) { o_set(o_orig[n], s.id, s.ref, s.time); o_ent[n++] = s.entry; low = std::min(low, s.entry); high = std::max(high, s.entry); }
        o_low = low; o_high = high; o_lead = -1; o_given = o_kept = o_unknown = 0; MemoryBarrier(); o_count = n; whoseFrame(); }
    for (long i = 0; i < o_count; i++) o_view[p][i] = o_orig[i];
    for (Swap s : found) { int i = o_find(s.entry); if (i < 0 || o_orig[i].d[0x34 / 4] != s.ref || !count(s.toRef, 1)) continue;      // the old one stays counted too, so neither can be freed early
        if (s.kind == Stand) standing(s.now, s.time); else memcpy(s.now, s.time, 8); o_set(o_view[p][i], s.to, s.toRef, s.now); swaps.push_back(s); }
    if (swaps.empty()) { if (!o_on[!p]) o_count = 0; return; }
    MemoryBarrier(); o_on[p] = true; if (o_lead < 0) { o_lead = p; for (auto &s : swaps) { int i = o_find(s.entry); o_write(i, o_view[p][i]); } }
}
static int putBack() {                                     // and off again
    Locked l; const int p = c_two, q = !p; int ok = 0; bool lead = o_lead == p; o_on[p] = false; MemoryBarrier();
    for (auto &s : swaps) { int i = o_find(s.entry); if (i < 0) continue; if (lead) { if (!o_same(i, o_view[p][i])) continue; o_write(i, o_on[q] ? o_view[q][i] : o_orig[i]); } count(s.toRef, -1); ok++; }
    if (lead) o_lead = o_on[q] ? q : -1;
    if (!o_on[q]) { o_count = 0; if (o_given + o_kept + o_unknown) note("moves: from the table %ld times, own copy %ld, not known for whom %ld", o_kept, o_given, o_unknown); }
    for (u32 x : extra) count(x, -1); extra.clear(); return ok;
}
static void idleBecomes(u32 from, u32 to, u32 ref) {
    Locked l; const int p = c_two; for (auto &s : swaps) { int i = o_find(s.entry); if (s.kind != Stand || s.to != from || i < 0 || (o_lead == p && !o_same(i, o_view[p][i])) || !count(ref, 1)) continue;
        standing(s.now, s.time); extra.push_back(s.toRef); s.toRef = ref; s.to = to; o_set(o_view[p][i], to, ref, s.now); if (o_lead == p) o_write(i, o_view[p][i]); }
}
