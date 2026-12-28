// Lifting without searching the memory: Sam's move entries and the carry animations are looked up in the background once a level is loaded (and again every 30 s, in case the game added some).
// A lift checks every remembered place; if a single one does not fit any more it searches like before.
struct Known { u32 who = 0, vt = 0, total = 0, at = 0; std::vector<u32> entries; std::map<u32, u32> records; };
static Known c_known; static CRITICAL_SECTION c_lock; static volatile bool c_begun = false; static volatile int c_quick = 0; static volatile u32 c_has = 0;      // the Sam for whom everything needed is loaded
static std::vector<u32> fitting(const std::vector<u32> &all, u32 &vt) {          // the entries a carry changes
    std::set<u32> want; for (auto &k : PAIRS) want.insert(k.id); std::vector<u32> v; vt = 0;
    for (u32 e : all) { u32 id = rd32(e + 0x2C), r; if (!want.count(id) || !shape(e) || !(r = rd32(e + 0x34)) || (vt && rd32(r) != vt) || rd32(r + 0x1C) != id) continue; vt = rd32(r); v.push_back(e); } return v;
}
static bool recordOk(u32 r, u32 vt, u32 id) { u32 n = rd32(r + 4); return r && rd32(r) == vt && rd32(r + 0x18) == 0x00F3D864 && rd32(r + 0x1C) == id && n >= 1 && n < 100000; }
static std::map<u32, u32> recordsOf(u32 vt) { std::map<u32, u32> m; if (vt) for (u32 r : scanValue(vt)) { u32 id = rd32(r + 0x1C); if (!m.count(id) && recordOk(r, vt, id)) m[id] = r; } return m; }
static bool c_free() { return samValid() && !carrying_[0] && !carrying_[1] && !q_busy_[0] && !q_busy_[1] && !o_count; }
static DWORD WINAPI knowThread(LPVOID) {
    u32 seen = 0, since = 0;
    for (;; Sleep(250)) {
        if (!samValid()) { seen = 0; continue; } if (sam != seen) { seen = sam; since = GetTickCount(); }
        if (!c_free() || GetTickCount() - since < 1500) continue; EnterCriticalSection(&c_lock); bool fresh = c_known.who == sam && GetTickCount() - c_known.at < 30000; LeaveCriticalSection(&c_lock); if (fresh) continue;
        u32 t = GetTickCount(); Known k; k.who = sam; std::vector<u32> all = scanValue(ENTRY_VT); k.total = (u32)all.size(); k.entries = fitting(all, k.vt); k.records = recordsOf(k.vt); k.at = GetTickCount();
        if (!c_free() || sam != k.who) continue;                  // he was lifting meanwhile: not to be trusted
        EnterCriticalSection(&c_lock); bool news = c_known.who != k.who || c_known.entries != k.entries; bool moved = c_known.who == k.who && c_known.records != k.records; std::swap(c_known, k); { bool all = !c_known.entries.empty(); auto has = [&](u32 id) { return c_known.records.count(id) != 0; }; for (u32 e : c_known.entries) for (auto &p : PAIRS) if (p.id == rd32(e + 0x2C) && !has(target(p))) all = false; if (!has(PUTSAM) || !has(THROWSAM)) all = false; for (auto &p : PICKUPS) if (!has(p.id)) all = false; if (news) note(all ? "carrying: ready" : "carrying: its animations are NOT loaded, bodies can only be dragged"); c_has = all ? c_known.who : 0; } u32 n = (u32)c_known.entries.size(), r = (u32)c_known.records.size(), all8 = c_known.total; LeaveCriticalSection(&c_lock);
        if (news || moved) note("known: %u of %u entries, %u animations, searched in %lu ms%s", n, all8, r, GetTickCount() - t, k.who != sam ? "" : news ? ", ENTRIES CHANGED" : ", animations changed");
    }
}
static void knowStart() { if (c_begun) return; InitializeCriticalSection(&c_lock); c_begun = true; CloseHandle(CreateThread(NULL, 0, knowThread, NULL, 0, NULL)); }
static Known known() { Known k; if (!c_begun) return k; EnterCriticalSection(&c_lock); if (c_known.who == sam) k = c_known; LeaveCriticalSection(&c_lock); return k; }
static int knownTest(int spoil) {      // 0 = is it there; 1 = one entry gone, 2 = one animation elsewhere
    if (!c_begun) return -1; EnterCriticalSection(&c_lock); int n = c_known.who ? (int)c_known.entries.size() : 0;
    if (n && spoil == 1) c_known.entries[n / 2] = 0x21000000; if (n && spoil == 2) for (auto &r : c_known.records) r.second += 0x2C; if (spoil) c_known.at = GetTickCount(); LeaveCriticalSection(&c_lock); return n ? n * 10 + c_quick : 0;
}
