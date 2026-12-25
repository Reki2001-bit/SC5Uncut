// conviction_mods.ini
static const char *DEFAULT_INI =
"; Conviction mods. Edit, save, then press the reload key (F5).\r\n"
"\r\n[Keys]\r\n"
"; keyboard: a letter, a number, F1-F12, SHIFT, CTRL, ALT, SPACE, TAB, CAPSLOCK, MOUSE4, MOUSE5, NONE\r\n"
"; controller: A, B, X, Y, LB, RB, LS, RS, BACK, START, UP, DOWN, LEFT, RIGHT, NONE\r\n"
"; join controller buttons with + to require all of them, e.g. LB+RB\r\n"
"Interrogate=V\r\n; controller: one combination turns interrogate mode on, the other back to kill mode\r\n"
"; (set KillPad=NONE to make InterrogatePad switch both ways)\r\n"
"InterrogatePad=RB+RIGHT\r\nKillPad=RB+LEFT\r\nRelease=V\r\nReleasePad=A\r\n"
"; Force throw, keyboard: one press of Throw while holding a human shield (Melee = your in-game melee key).\r\n"
"; Force throw, controller: hold ThrowPad and press B (the game's melee button).\r\n"
"Throw=X\r\nMelee=C\r\nThrowPad=LB\r\n"
"Reload=F5\r\nGodModeKey=F6\r\nInvisibleKey=F7\r\nH2HKey=F8\r\nHelp=F1\r\n; controller: hold this for a second to see the controls\r\nHelpPad=BACK\r\n"
"\r\n[Features]\r\n; 1 = on, 0 = off\r\nH2HCamera=0\r\nGodMode=0\r\nInvincible=0\r\nInvisible=0\r\n"
"\r\n[Interrogation]\r\n; how close a guard must be\r\nReach=300\r\n"
"\r\n[HUD]\r\nShow=1\r\n; credit and a short controls hint when the game starts\r\nIntro=1\r\n"
"; position in percent: Height higher = lower, Across 50 = centred\r\nHeight=94\r\nAcross=50\r\n"
"; text size, 0 = automatic\r\nSize=0\r\n; controller button icons: COLOR or BW (black and white, like the game)\r\nButtonStyle=COLOR\r\n; how long the mode label stays before fading\r\nLabelSeconds=1.5\r\n";

struct Bind { std::string name; int key; };                 // key 0 = none
struct Combo { std::vector<std::string> names; unsigned mask; };
struct Config {
    Bind interrogate, release, throwKey, melee, reload, god, invisible, h2h, help;
    Combo interrogatePad, killPad, helpPad, releasePad, throwPad;
    bool h2hOn, godOn, invincibleOn, invisibleOn, hud, intro, monoButtons;
    float reach; int height, across, size; u32 labelMs;
};
static Config cfg;

static std::string trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
static std::string upper(std::string s) { for (auto &c : s) c = (char)toupper((unsigned char)c); return s; }
static void parseIni(const std::string &text, std::map<std::string, std::string> &into) {
    size_t from = 0;
    while (from < text.size()) {
        size_t to = text.find('\n', from);
        if (to == std::string::npos) to = text.size();
        std::string line = text.substr(from, to - from);
        from = to + 1;
        line = line.substr(0, line.find(';'));
        size_t eq = line.find('=');
        if (eq != std::string::npos) into[upper(trim(line.substr(0, eq)))] = upper(trim(line.substr(eq + 1)));
    }
}
static int keyCode(const std::string &n) {                   // -1 = not a key name
    if (n == "NONE") return 0;
    if (n.size() == 1 && isalnum((unsigned char)n[0])) return n[0];
    if (n.size() >= 2 && n[0] == 'F') { int f = atoi(n.c_str() + 1); if (f >= 1 && f <= 12) return 0x6F + f; }
    static const std::map<std::string, int> other = {{"SHIFT",0x10},{"CTRL",0x11},{"ALT",0x12},
        {"CAPSLOCK",0x14},{"SPACE",0x20},{"TAB",0x09},{"MOUSE4",0x05},{"MOUSE5",0x06}};
    auto it = other.find(n);
    return it == other.end() ? -1 : it->second;
}
static unsigned padBit(const std::string &n) {
    static const std::map<std::string, unsigned> bits = {{"UP",1},{"DOWN",2},{"LEFT",4},{"RIGHT",8},
        {"START",0x10},{"BACK",0x20},{"LS",0x40},{"RS",0x80},{"LB",0x100},{"RB",0x200},
        {"A",0x1000},{"B",0x2000},{"X",0x4000},{"Y",0x8000}};
    auto it = bits.find(n);
    return it == bits.end() ? 0 : it->second;
}
static void loadConfig(const std::string &userText) {
    std::map<std::string, std::string> defs, raw;
    parseIni(DEFAULT_INI, defs);
    raw = defs;
    parseIni(userText, raw);
    auto bad = [&](const std::string &k) {
        logLine(("ini: bad value for " + k + " (" + raw[k] + ")").c_str());
        raw[k] = defs[k];
    };
    auto key = [&](const char *k) {
        if (keyCode(raw[k]) < 0) bad(k);
        return Bind{raw[k], keyCode(raw[k])};
    };
    auto pad = [&](const char *k) {
        for (int attempt = 0; attempt < 2; attempt++) {
            Combo c; c.mask = 0; bool ok = true;
            if (raw[k] == "NONE") return c;
            size_t from = 0;
            while (from <= raw[k].size()) {
                size_t to = raw[k].find('+', from);
                if (to == std::string::npos) to = raw[k].size();
                std::string n = trim(raw[k].substr(from, to - from));
                if (!padBit(n)) { ok = false; break; }
                c.names.push_back(n); c.mask |= padBit(n);
                from = to + 1;
            }
            if (ok) return c;
            bad(k);
        }
        return Combo{{}, 0};
    };
    auto num = [&](const char *k) {
        char *end = NULL;
        float v = strtof(raw[k].c_str(), &end);
        if (raw[k].empty() || *end) { bad(k); v = strtof(raw[k].c_str(), NULL); }
        return v;
    };
    cfg.interrogate = key("INTERROGATE"); cfg.interrogatePad = pad("INTERROGATEPAD"); cfg.killPad = pad("KILLPAD"); cfg.helpPad = pad("HELPPAD");
    cfg.release = key("RELEASE");         cfg.releasePad = pad("RELEASEPAD");
    cfg.throwKey = key("THROW"); cfg.melee = key("MELEE");          cfg.throwPad = pad("THROWPAD");
    cfg.reload = key("RELOAD");           cfg.help = key("HELP");
    cfg.god = key("GODMODEKEY"); cfg.invisible = key("INVISIBLEKEY"); cfg.h2h = key("H2HKEY");
    cfg.h2hOn = num("H2HCAMERA") != 0;       cfg.godOn = num("GODMODE") != 0;
    cfg.invincibleOn = num("INVINCIBLE") != 0; cfg.invisibleOn = num("INVISIBLE") != 0;
    cfg.reach = num("REACH");
    if (raw["BUTTONSTYLE"] != "COLOR" && raw["BUTTONSTYLE"] != "BW") bad("BUTTONSTYLE");
    cfg.monoButtons = raw["BUTTONSTYLE"] == "BW";
    cfg.hud = num("SHOW") != 0; cfg.intro = num("INTRO") != 0;
    cfg.height = (int)num("HEIGHT"); cfg.across = (int)num("ACROSS"); cfg.size = (int)num("SIZE");
    cfg.labelMs = (u32)(num("LABELSECONDS") * 1000);
}
