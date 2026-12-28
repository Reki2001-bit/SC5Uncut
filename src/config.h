// conviction_uncut.ini
static const char *DEFAULT_INI =
"; ==========================================================\r\n"
";  SPLINTER CELL: CONVICTION - UNCUT v1.5.0\r\n"
";  Edit a value, save this file, then press F5 in the game.\r\n"
";  Delete this file to get the default settings back.\r\n"
"; ==========================================================\r\n"
"\r\n"
"[Keys]\r\n"
"; KEYBOARD: any letter or number, F1 to F12, SHIFT, CTRL, ALT, SPACE, TAB, CAPSLOCK, MOUSE4, MOUSE5\r\n"
"; CONTROLLER: A, B, X, Y, LB, RB, LS, RS, BACK, START, UP, DOWN, LEFT, RIGHT\r\n"
"; Join controller buttons with + to need them together, for example RB+RIGHT\r\n"
"; Use NONE to switch a key or button off\r\n"
"\r\n"
"; Interrogate the guard in front of Sam (this presses your melee key once, see Melee below)\r\n"
"Interrogate=V\r\n"
"InterrogatePad=RB+RIGHT\r\n"
"\r\n"
"; Let go of the guard you are interrogating\r\n"
"Release=V\r\n"
"ReleasePad=A\r\n"
"\r\n"
"; Force throw, keyboard: press once while holding a human shield\r\n"
"Throw=X\r\n"
"; Your melee key in the game's own controls. Change it here if you changed it there\r\n"
"Melee=C\r\n"
"; Force throw, controller: hold this and press B\r\n"
"ThrowPad=LB\r\n"
"\r\n"
"; Drag a body: tap. Tap again to let go\r\n"
"Drag=G\r\n"
"DragPad=RB+LEFT\r\n"
"; Carry a body: hold the Drag key instead of tapping it. While carrying, tap it to put him down\r\n"
"; Throw the body you carry\r\n"
"CarryThrow=C\r\n"
"CarryThrowPad=B\r\n"
"\r\n"
"; Reload this file\r\n"
"Reload=F5\r\n"
"; Cheats and the takedown camera\r\n"
"GodModeKey=F6\r\n"
"InvisibleKey=F7\r\n"
"H2HKey=F8\r\n"
"\r\n"
"; Show the controls. On the controller, hold the button for a second\r\n"
"Help=F1\r\n"
"HelpPad=BACK\r\n"
"\r\n"
"[Features]\r\n"
"; What is on when the game starts: 1 = on, 0 = off\r\n"
"; H2H Real takedown camera from the E3 2009 prototype\r\n"
"H2HCamera=0\r\n"
"; Sam takes no damage\r\n"
"GodMode=0\r\n"
"; The game's second no-damage flag, separate from GodMode\r\n"
"Invincible=0\r\n"
"; Enemies do not see Sam\r\n"
"Invisible=0\r\n"
"\r\n"
"[Interrogation]\r\n"
"; How close a guard must be to be interrogated. Higher = further away\r\n"
"Reach=300\r\n"
"; Pressing the throw key twice throws him far. Speed ahead and up in meters per second, and how many seconds he stays limp\r\n"
"FarThrow=8\r\n"
"FarThrowUp=4.5\r\n"
"FarThrowLimp=3\r\n"
"; A guard thrown forward, near or far, breaks a closed wooden or glass door he hits: 1 = on, 0 = off\r\n"
"BreakDoors=1\r\n"
"\r\n"
"[Bodies]\r\n"
"; Body dragging: 1 = on, 0 = off (restart the game after changing it)\r\n"
"BodyDrag=1\r\n"
"; Sam lets go when the body is this many metres away, for example stuck behind a door (2 to 20)\r\n"
"DragDistance=5\r\n"
"; Can Sam climb with a body in his hand? 1 = yes, 0 = he lets go of it\r\n"
"DragClimb=1\r\n"
"; Also drag living guards you knocked down, for example by sliding into them. They get up when you let go\r\n"
"; 1 = yes, 0 = only bodies\r\n"
"DragLiving=0\r\n"
"; Drag bodies only while crouched: 1 = yes, 0 = always\r\n"
"DragCrouched=0\r\n"
"; Carry bodies on the shoulder: 1 = on, 0 = off. Needs the animations from your own Splinter Cell: Blacklist (see the README)\r\n"
"BodyCarry=1\r\n"
"; How long to hold the Drag key to carry, in seconds (0.2 to 2)\r\n"
"CarryHold=0.5\r\n"
"\r\n"
"[Lights]\r\n"
"; Mark lights and shoot them with Mark & Execute, as in the E3 2009 version: 1 = yes, 0 = only what the game allows\r\n"
"MarkLights=1\r\n"
"; Sound when a light is marked: 1 = the E3 2009 sound if you have its files (see the README), otherwise the guard sound\r\n"
"; 2 = always the guard sound, 0 = none\r\n"
"LightSound=1\r\n"
"; Volume of the E3 sound, 0 to 100. It does not follow the game's own volume setting\r\n"
"LightVolume=8\r\n"
"\r\n"
"[Shadows]\r\n"
"; The game's own look:             Scale=1   Softness=1\r\n"
"; Recommended sharp shadows:       Scale=4   Softness=0.4\r\n"
"; Highest resolution and sharpest: Scale=4   Softness=0.1\r\n"
"; For the game's soft shadows on High or Very High\r\n"
"\r\n"
"; Shadow resolution: 1 = the game's own, 2 = double, 3 = triple, 4 = four times (highest)\r\n"
"; Higher needs a faster graphics card. Restart the game after changing it\r\n"
"Scale=1\r\n"
"; Shadow edges: 1 = the game's own soft blur, lower = sharper, 0.1 = sharpest\r\n"
"; Low values can look jagged, more so with a low Scale\r\n"
"Softness=1\r\n"
"; Steps through 1, 0.7, 0.4, 0.25 and 0.1 and saves your choice\r\n"
"SoftnessKey=F11\r\n"
"; Switches between your setting and the game's own blur, to compare\r\n"
"CompareKey=F10\r\n"
"\r\n"
"[HUD]\r\n"
"; The mod's on-screen text: 1 = shown, 0 = hidden\r\n"
"Show=1\r\n"
"; Prompts like DRAG BODY: 1 = the game's own style, bottom left, 0 = the mod's old text\r\n"
"NativePrompts=1\r\n"
"; Credit and controls hint when the game starts: 1 = shown, 0 = hidden\r\n"
"Intro=1\r\n"
"; Controller button icons:\r\n"
";   COLOR = Xbox colors\r\n"
";   BW    = black and white, like the game's own prompts\r\n"
"ButtonStyle=COLOR\r\n"
"; Text position in percent. Height: 0 = top, 100 = bottom. Across: 0 = left, 50 = center, 100 = right\r\n"
"Height=94\r\n"
"Across=50\r\n"
"; Text size: 0 = automatic, or 1 (smallest) to 20 (largest)\r\n"
"Size=0\r\n"
"; Seconds the short messages (like GOD MODE ON) stay before they fade\r\n"
"LabelSeconds=1.5\r\n";

struct Bind { std::string name; int key; };                 // key 0 = none
struct Combo { std::vector<std::string> names; unsigned mask; };
struct Config {
    Bind interrogate, release, throwKey, melee, drag, reload, god, invisible, h2h, help, softer, compare, carryThrow;
    Combo interrogatePad, helpPad, releasePad, throwPad, dragPad, carryThrowPad;
    bool h2hOn, godOn, invincibleOn, invisibleOn, hud, intro, monoButtons, nativePrompts = true;
    bool bodyDrag, dragClimb, dragLiving, dragCrouched = false, bodyCarry = true; float dragDistance, carryHold = 0.5f;
    int scale; float softness;
    bool markLights = true; int lightSound = 1, lightVolume = 8;
    bool breakDoors;
    float reach, farThrow, farUp, farLimp; int height, across, size; u32 labelMs;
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
// The full settings file with the user's values in it. missing = the user's file lacked some settings.
static std::string completeIni(const std::string &user, bool &missing) {
    std::map<std::string, std::string> have;
    parseIni(user, have);
    std::string all = DEFAULT_INI, out;
    missing = false;
    for (size_t from = 0; from < all.size(); ) {
        size_t to = all.find('\n', from) + 1;
        std::string line = all.substr(from, to - from);
        size_t eq = line.find('=');
        if (line[0] != ';' && eq != std::string::npos) {
            auto it = have.find(upper(trim(line.substr(0, eq))));
            if (it == have.end()) missing = true;
            else line = line.substr(0, eq + 1) + it->second + "\r\n";
        }
        out += line;
        from = to;
    }
    return out;
}
// Up to v1.1.0 test builds the shadows were a plugin of their own: take its settings over once.
static std::string withShadowIni(const std::string &user, const std::string &shadowIni) {
    std::map<std::string, std::string> have, old;
    parseIni(user, have); parseIni(shadowIni, old);
    std::string out = user;
    for (const char *k : {"SCALE", "SOFTNESS"}) if (!have.count(k) && old.count(k)) out += std::string("\r\n") + k + "=" + old[k] + "\r\n";
    return out;
}
// The same text with one setting changed, comments and all else untouched.
static std::string withSetting(const std::string &text, const std::string &name, const std::string &value) {
    std::string out;
    for (size_t from = 0; from < text.size(); ) {
        size_t to = text.find('\n', from);
        to = to == std::string::npos ? text.size() : to + 1;
        std::string line = text.substr(from, to - from);
        size_t eq = line.find('='), end = line.find_last_not_of("\r\n");
        if (eq != std::string::npos && eq < line.find(';') && upper(trim(line.substr(0, eq))) == upper(name))
            line = line.substr(0, eq + 1) + value + line.substr(end + 1);
        out += line;
        from = to;
    }
    return out;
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
    cfg.interrogate = key("INTERROGATE"); cfg.interrogatePad = pad("INTERROGATEPAD"); cfg.helpPad = pad("HELPPAD");
    cfg.release = key("RELEASE");         cfg.releasePad = pad("RELEASEPAD");
    cfg.throwKey = key("THROW"); cfg.melee = key("MELEE");          cfg.throwPad = pad("THROWPAD");
    cfg.reload = key("RELOAD");           cfg.help = key("HELP");
    cfg.god = key("GODMODEKEY"); cfg.invisible = key("INVISIBLEKEY"); cfg.h2h = key("H2HKEY");
    cfg.h2hOn = num("H2HCAMERA") != 0;       cfg.godOn = num("GODMODE") != 0;
    cfg.invincibleOn = num("INVINCIBLE") != 0; cfg.invisibleOn = num("INVISIBLE") != 0;
    cfg.drag = key("DRAG"); cfg.dragPad = pad("DRAGPAD");
    cfg.bodyDrag = num("BODYDRAG") != 0; cfg.dragClimb = num("DRAGCLIMB") != 0;
    cfg.dragDistance = num("DRAGDISTANCE");
    if (!(cfg.dragDistance >= 2)) cfg.dragDistance = 2;
    if (cfg.dragDistance > 20) cfg.dragDistance = 20;
    cfg.dragLiving = num("DRAGLIVING") != 0; cfg.dragCrouched = num("DRAGCROUCHED") != 0; cfg.bodyCarry = num("BODYCARRY") != 0;
    auto range = [&](const char *k, float lo, float hi) { float v = num(k); return !(v >= lo) ? lo : v > hi ? hi : v; };
    cfg.breakDoors = num("BREAKDOORS") != 0;
    cfg.farThrow = range("FARTHROW", 1, 25); cfg.farUp = range("FARTHROWUP", 0, 15); cfg.farLimp = range("FARTHROWLIMP", 0.5f, 15);
    cfg.carryThrow = key("CARRYTHROW"); cfg.carryThrowPad = pad("CARRYTHROWPAD");
    float hold = num("CARRYHOLD"); if (!(hold >= 0.2f)) hold = 0.2f; cfg.carryHold = hold > 2 ? 2 : hold;
    cfg.markLights = num("MARKLIGHTS") != 0;
    int sound = (int)num("LIGHTSOUND"), volume = (int)num("LIGHTVOLUME");
    if (sound < 0 || sound > 2) { bad("LIGHTSOUND"); sound = 1; }
    cfg.lightSound = sound; cfg.lightVolume = volume < 0 ? 0 : volume > 100 ? 100 : volume;
    cfg.scale = (int)num("SCALE");
    if (cfg.scale < 1 || cfg.scale > 4) { bad("SCALE"); cfg.scale = 1; }
    float soft = num("SOFTNESS");
    if (!(soft >= 0 && soft <= 2)) { bad("SOFTNESS"); soft = 1; }
    cfg.softness = soft;                                     // the game draws with it meanwhile
    cfg.softer = key("SOFTNESSKEY"); cfg.compare = key("COMPAREKEY");
    cfg.reach = num("REACH");
    if (raw["BUTTONSTYLE"] != "COLOR" && raw["BUTTONSTYLE"] != "BW") bad("BUTTONSTYLE");
    cfg.monoButtons = raw["BUTTONSTYLE"] == "BW";
    cfg.hud = num("SHOW") != 0; cfg.nativePrompts = num("NATIVEPROMPTS") != 0; cfg.intro = num("INTRO") != 0;
    cfg.height = (int)num("HEIGHT"); cfg.across = (int)num("ACROSS"); cfg.size = (int)num("SIZE");
    cfg.labelMs = (u32)(num("LABELSECONDS") * 1000);
}
