// Which of the two characters in split screen is player 1's? The panel whose tips we use belongs to a HUD (+38), and that knows its player (+BC).
// Not proven what exactly sits at +BC, so it has to match exactly one of the characters, by his controls or by their player; otherwise nothing changes.
static u32 splitOwner(u32 panel, const std::vector<u32> &all, bool say) {
    u32 hud = rd32(panel + 0x38), of = hud ? rd32(hud + 0xBC) : 0, found = 0; int n = 0;
    for (u32 o : all) {
        u32 c = w_object(o, "Controller"), p = c ? w_object(c, "Player") : 0;
        if (say) note("split screen: character %08X, controls %08X, player %08X; the panel's owner is %08X%s", o, c, p, of, o == sam ? "  <- ours" : "");
        if (of && (of == o || of == c || of == p)) { found = o; n++; }
    }
    return n == 1 ? found : 0;
}
static void splitStep() {
    static u32 at = 0, told = 0; if (!g_split || !w_ready || !samValid() || GetTickCount() - at < 1000) return; at = GetTickCount();
    if (isSam(g_firstSam) || grabOn || dragging || carrying || carryBusy || carryAsk || onShoulder() || interrogating()) return;
    static int tries = 0; if (told != sam) tries = 0; if (tries >= 5) return; tries++;
    std::vector<u32> all; for (u32 o : objects(SAM_VT)) if (isSam(o)) all.push_back(o);
    if (all.size() < 2) return;
    u32 f = splitOwner(g_panel, all, told != sam); told = sam; if (!f) return;
    g_firstSam = f; if (f == sam) { note("split screen: ours is player 1"); return; }
    note("split screen: changing to player 1's character %08X", f); reload(true); told = sam;
}
