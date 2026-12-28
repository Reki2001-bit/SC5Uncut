// Who is who in split screen: a panel belongs to a HUD (+38), which knows its player (+BC); that is "Player" of the character's controls.
// Seen in the game 2026-12-28. If it does not fit exactly one character each, nothing changes and only player 1 has the mod.
static u32 splitOwner(u32 panel, const std::vector<u32> &all) {
    u32 hud = rd32(panel + 0x38), of = hud ? rd32(hud + 0xBC) : 0, found = 0; int n = 0;
    for (u32 o : all) { u32 c = w_object(o, "Controller"), p = c ? w_object(c, "Player") : 0; if (of && of == p) { found = o; n++; } }
    return n == 1 ? found : 0;
}
static bool lowTwo() { u32 o = g_secondSam; if (!o || !q_high) return false; float h = rdf(o + q_high); return h > 20 && h < 65; }
static void splitStep() {
    static u32 at = 0; static int tries = 0; static bool told = false;
    if (!g_split) { tries = 0; told = false; return; }
    if (!w_ready || !samValid() || GetTickCount() - at < (tries < 5 ? 1000u : 10000u)) return;
    bool one = isSam(g_firstSam), two = isSam(g_secondSam) && g_secondSam != g_firstSam; if (one && two) { tries = 0; return; }
    if (grabOn || dragging || carrying_[0] || carrying_[1] || lifting(false) || lifting(true) || onShoulder() || onShoulder2() || interrogating()) return;          // not in the middle of something: this is a search
    if (dragging2 || grabOn2 || interrogating2()) return;
    at = GetTickCount(); tries++; secondCrouched = lowTwo;
    std::vector<u32> all; for (u32 o : objects(SAM_VT)) if (isSam(o)) all.push_back(o);
    u32 a = splitOwner(g_panel, all), b = g_panel2 ? splitOwner(g_panel2, all) : 0;
    if (!told || (a && b && a != b)) { told = true; note("split screen: %u characters, player 1 is %08X, player 2 is %08X, the mod had %08X", (u32)all.size(), a, b, sam); }
    if (!a || a == b) return;
    g_firstSam = a; if (b) { g_secondSam = b; padHooks(g_otherPad); }
    if (a != sam) { note("split screen: changing to player 1's character %08X", a); reload(true); }
}
