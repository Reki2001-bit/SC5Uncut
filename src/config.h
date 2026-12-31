#include <algorithm>
// conviction_uncut.ini
static const char *DEFAULT_INI =
"// SPLINTER CELL: CONVICTION - UNCUT v1.9.0\r\n"
"// Change a value, save this file, then press F5 in the game. Delete this file to get the defaults back.\r\n"
"\r\n"
"[Keyboard] // A-Z, 0-9, F1-F12, SHIFT, CTRL, ALT, SPACE, TAB, CAPSLOCK, MOUSE4, MOUSE5, or NONE\r\n"
"InterrogateKey=V               // Grab the guard in front of Sam to interrogate him\r\n"
"ReleaseGuardKey=V              // Let go of the guard you are interrogating\r\n"
"ThrowGuardKey=X                // Throw the guard you hold. While interrogating: press twice for a far throw\r\n"
"HoldOutWindowKey=F             // Hold the guard you are interrogating out of a window or over a low wall\r\n"
"DragBodyKey=G                  // Tap: drag a body or let go. Hold: carry it. Tap while carrying: put it down\r\n"
"ThrowBodyKey=C                 // Throw the body you carry\r\n"
"SwapShoulderKey=H              // Move the camera to Sam's other shoulder and back\r\n"
"GameMeleeKey=C                 // Your melee key in the game's own controls. Change it here if you changed it there\r\n"
"ShowControlsKey=F1             // Show the mod's keys on the screen\r\n"
"ReloadSettingsKey=F5           // Load this file again\r\n"
"GodModeKey=F6                  // God Mode on / off\r\n"
"InvisibleKey=F7                // Invisibility on / off\r\n"
"TakedownCameraKey=F8           // E3 2009 takedown camera on / off\r\n"
"ShadowCompareKey=F10           // Compare your shadows with the game's own\r\n"
"FreeCameraKey=F9               // Free camera on / off. The F1 key shows its other keys while it is on\r\n"
"FreezeWorldKey=P               // While the free camera is on: freeze the world\r\n"
"LeaveCameraKey=F2              // While the free camera is on: leave it where it is and move Sam. The same key takes the camera back. SHIFT + this key hides or shows the HUD, at any time\r\n"
"ImpactZoomKey=B                // While the free camera is on, also while you move Sam: hold for a quick zoom in, let go to zoom out\r\n"
"ShadowSoftnessKey=F11          // Step through the shadow softness: 1, 0.7, 0.4, 0.25, 0.1\r\n"
"TogglePromptsKey=F12           // Show or hide the mod's prompts. Steam also takes a screenshot with F12, change one of them if that bothers you\r\n"
"\r\n"
"[Controller] // A, B, X, Y, LB, RB, LT, RT, LS, RS, BACK, START, UP, DOWN, LEFT, RIGHT, or NONE. Join with + like RB+RIGHT. Player 2 uses these too\r\n"
"InterrogateButton=RB+RIGHT     // Grab the guard in front of Sam to interrogate him\r\n"
"ReleaseGuardButton=A           // Let go of the guard you are interrogating\r\n"
"ThrowGuardHoldButton=LB        // Hold this and press B to throw a human shield\r\n"
"HoldOutWindowButton=Y          // Hold the guard you are interrogating out of a window or over a low wall\r\n"
"DragBodyButton=RB+LEFT         // Tap: drag a body or let go. Hold: carry it\r\n"
"ThrowBodyButton=B              // Throw the body you carry\r\n"
"SwapShoulderButton=LT+LEFT     // Move the camera to Sam's other shoulder and back. While LT is held, LEFT does not change the gadget\r\n"
"ShowControlsButton=BACK        // Hold for a second to show the mod's keys\r\n"
"\r\n"
"[HUD]\r\n"
"ShowPrompts=1                  // 1 = show the mod's prompts, like DRAG BODY, 0 = hide them. In the game: F12\r\n"
"ShowStartupCredit=1            // 1 = show the credit and controls hint when the game starts, 0 = skip them\r\n"
"PromptKeyColor=GREEN           // Color of the key in the mod's prompts, like [V]. The game's own stay red. RED, GREEN, BLUE, CYAN, YELLOW, ORANGE, PURPLE, PINK, WHITE, or a color code like 3CB043\r\n"
"CameraPromptKeyColor=GREEN     // The same for the free camera's prompts\r\n"
"FreeCameraSpeed=3              // Free camera: metres per second, 0.1 to 50\r\n"
"FreeCameraLookSpeed=1          // Free camera: how fast it turns, 0.1 to 10\r\n"
"ImpactZoomStrength=1.7         // Free camera: how far the quick zoom goes in, 1.1 to 5\r\n"
"ButtonIconStyle=COLOR          // COLOR = Xbox colors on the controls screen, BW = black and white\r\n"
"\r\n"
"[StartWith] // What is already on when the game starts\r\n"
"StartWithGodMode=0             // 1 = Sam takes no damage, 0 = off\r\n"
"StartWithInvincible=0          // 1 = the game's second no-damage switch, separate from God Mode, 0 = off\r\n"
"StartWithInvisible=0           // 1 = enemies do not see Sam, 0 = off\r\n"
"StartWithTakedownCamera=0      // 1 = E3 2009 takedown camera, 0 = off\r\n"
"\r\n"
"[Guards] // The deadly height and the regular forward throw can also be changed while you play: just press the keys named below. The new value is saved here\r\n"
"InterrogateReach=300           // How close a guard must be to interrogate him. 100 = 1 metre\r\n"
"DeadlyFallHeight=7             // A guard you drop out of a window or over a wall dies if he falls this many metres or more, 0.5 to 50, 0 = never. In the game: J = lower, K = higher\r\n"
"ForwardThrowUpSpeed=1.5        // Only for the regular forward throw, not the far throw: how hard he is thrown up, in metres per second, 0 to 15. In the game: I = less, O = more\r\n"
"ForwardThrowAhead=70           // Only for the regular forward throw, not the far throw: how fast he flies ahead, in percent of the game's own throw, 0 to 300. In the game: SHIFT + I = less, SHIFT + O = more\r\n"
"FarThrowSpeed=8                // Far throw: forward speed in metres per second, 1 to 25\r\n"
"FarThrowUpSpeed=4.5            // Far throw: upward speed in metres per second, 0 to 15\r\n"
"KeepHoldingAfterHit=1          // 1 = Archer and Kestrel keep holding a guard after hitting him, like Sam, 0 = they let go, as in the original game\r\n"
"ThrowsBreakDoors=1             // 1 = guards thrown forward break wooden and glass doors, 0 = doors stay whole\r\n"
"\r\n"
"[Bodies]\r\n"
"DragBodies=1                   // 1 = bodies can be dragged, 0 = off. Restart the game after changing it\r\n"
"DragMaxDistance=5              // Sam lets go when the body is this many metres away, 2 to 20\r\n"
"CarryBodies=1                  // 1 = carry bodies on the shoulder, 0 = off. Needs your own Splinter Cell: Blacklist, see the README\r\n"
"CarryHoldSeconds=0.5           // How long to hold the drag key to carry, 0.2 to 2 seconds\r\n"
"\r\n"
"[Lights]\r\n"
"MarkLights=1                   // 1 = mark lights and shoot them with Mark & Execute, 0 = only what the game allows\r\n"
"LightMarkSound=1               // 2 = the game's guard sound, 1 = the E3 2009 sound if you have it (see the README), 0 = no sound\r\n"
"LightMarkVolume=8              // Volume of the E3 2009 sound, 0 to 100\r\n"
"\r\n"
"[ShoulderSwap]\r\n"
"SwapShoulder=1                 // 1 = on, 0 = off. It only swaps the camera side and Sam's animation, so a wonky muzzle flash is to be expected\r\n"
"\r\n"
"[Shadows] // For the game's soft shadows on High or Very High. Recommended: ShadowResolution 4, ShadowSoftness 0.4\r\n"
"ShadowResolution=1             // 1 = the game's own, 2 = double, 3 = triple, 4 = four times. Restart the game after changing it\r\n"
"ShadowSoftness=1               // 1 = the game's own blur, lower = sharper, 0.1 = sharpest\r\n"
"\r\n"
"[Experimental]\r\n"
"DragLivingGuards=0             // 1 = also drag living guards you knocked down, 0 = only dead guards\r\n"
"ClimbWhileDragging=1           // 1 = Sam keeps holding the body when he climbs, 0 = he lets go\r\n"
"DragOnlyWhileCrouched=0        // 1 = drag only while crouched, 0 = always\r\n";

// What the settings were called up to v1.5.1, so an old file keeps its values.
static const char *const OLD_NAMES[][2] = {
    {"INTERROGATE", "INTERROGATEKEY"}, {"RELEASE", "RELEASEGUARDKEY"}, {"THROW", "THROWGUARDKEY"}, {"DRAG", "DRAGBODYKEY"},
    {"CARRYTHROW", "THROWBODYKEY"}, {"MELEE", "GAMEMELEEKEY"}, {"HELP", "SHOWCONTROLSKEY"}, {"RELOAD", "RELOADSETTINGSKEY"},
    {"H2HKEY", "TAKEDOWNCAMERAKEY"}, {"COMPAREKEY", "SHADOWCOMPAREKEY"}, {"SOFTNESSKEY", "SHADOWSOFTNESSKEY"}, {"INTERROGATEPAD", "INTERROGATEBUTTON"},
    {"RELEASEPAD", "RELEASEGUARDBUTTON"}, {"THROWPAD", "THROWGUARDHOLDBUTTON"}, {"DRAGPAD", "DRAGBODYBUTTON"}, {"CARRYTHROWPAD", "THROWBODYBUTTON"},
    {"HELPPAD", "SHOWCONTROLSBUTTON"}, {"SHOW", "SHOWPROMPTS"}, {"INTRO", "SHOWSTARTUPCREDIT"}, {"BUTTONSTYLE", "BUTTONICONSTYLE"},
    {"GODMODE", "STARTWITHGODMODE"}, {"INVINCIBLE", "STARTWITHINVINCIBLE"}, {"INVISIBLE", "STARTWITHINVISIBLE"}, {"H2HCAMERA", "STARTWITHTAKEDOWNCAMERA"},
    {"REACH", "INTERROGATEREACH"}, {"FARTHROW", "FARTHROWSPEED"}, {"FARTHROWUP", "FARTHROWUPSPEED"},
    {"BREAKDOORS", "THROWSBREAKDOORS"}, {"BODYDRAG", "DRAGBODIES"}, {"DRAGDISTANCE", "DRAGMAXDISTANCE"}, {"BODYCARRY", "CARRYBODIES"},
    {"CARRYHOLD", "CARRYHOLDSECONDS"}, {"LIGHTSOUND", "LIGHTMARKSOUND"}, {"LIGHTVOLUME", "LIGHTMARKVOLUME"}, {"SCALE", "SHADOWRESOLUTION"},
    {"SOFTNESS", "SHADOWSOFTNESS"}, {"DRAGLIVING", "DRAGLIVINGGUARDS"}, {"DRAGCLIMB", "CLIMBWHILEDRAGGING"}, {"DRAGCROUCHED", "DRAGONLYWHILECROUCHED"},
};
struct Bind { std::string name; int key; };                 // key 0 = none
struct Combo { std::vector<std::string> names; unsigned mask; };
// a color by name or as six hex digits, -1 = neither
static int colorOf(const std::string &s) {
    static const struct { const char *name; int rgb; } NAMES[] = {{"RED", 0xD00000}, {"GREEN", 0x3CB043}, {"BLUE", 0x3A8DFF}, {"CYAN", 0x20D0E0}, {"YELLOW", 0xFFD000}, {"ORANGE", 0xFF8C00}, {"PURPLE", 0xA050FF}, {"PINK", 0xFF60B0}, {"WHITE", 0xFFFFFF}};
    for (auto &n : NAMES) if (s == n.name) return n.rgb;
    std::string h = !s.empty() && s[0] == '#' ? s.substr(1) : s; return h.size() == 6 && h.find_first_not_of("0123456789ABCDEFabcdef") == std::string::npos ? (int)strtoul(h.c_str(), NULL, 16) : -1;
}
struct Config {
    Bind interrogate, release, throwKey, melee, drag, reload, god, invisible, h2h, help, softer, compare, prompts, freeCam, freeze, camStay, impact, carryThrow, window, swap;
    Combo interrogatePad, helpPad, releasePad, throwPad, dragPad, carryThrowPad, windowPad, swapPad;
    bool h2hOn, godOn, invincibleOn, invisibleOn, hud, intro, monoButtons; volatile float impactZoom = 1.7f; volatile u32 keyColor = 0x3CB043, camColor = 0x3CB043;
    bool bodyDrag, dragClimb, dragLiving, dragCrouched = false, bodyCarry = true; float dragDistance, carryHold = 0.5f;
    int scale; float softness;
    bool markLights = true, swapOn = true; int lightSound = 1, lightVolume = 8;
    bool breakDoors;
    bool keepHold = true; float camSpeed = 3, lookSpeed = 1, reach, deadly, farThrow, farUp, fwdUp, fwdAhead; 
};
static Config cfg;

static std::string trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
static std::string upper(std::string s) { for (auto &c : s) c = (char)toupper((unsigned char)c); return s; }
static size_t commentAt(const std::string &line) { return std::min(line.find(';'), line.find("//")); }      // npos = none
// The same line with another value; the comment stays, and stays in its column if there is room.
static std::string withValue(const std::string &line, const std::string &value) {
    size_t eq = line.find('='), note = commentAt(line), end = line.find_last_not_of("\r\n"); std::string out = line.substr(0, eq + 1) + value;
    if (note == std::string::npos) return out + line.substr(end + 1);
    out += std::string(out.size() + 1 <= note ? note - out.size() : 1, ' ');
    return out + line.substr(note);
}
static void parseIni(const std::string &text, std::map<std::string, std::string> &into) {
    size_t from = 0;
    while (from < text.size()) {
        size_t to = text.find('\n', from);
        if (to == std::string::npos) to = text.size();
        std::string line = text.substr(from, to - from);
        from = to + 1;
        line = line.substr(0, commentAt(line));
        size_t eq = line.find('=');
        if (eq != std::string::npos) into[upper(trim(line.substr(0, eq)))] = upper(trim(line.substr(eq + 1)));
    }
}
static void takeOldNames(std::map<std::string, std::string> &m) {
    for (auto &n : OLD_NAMES) { auto it = m.find(n[0]); if (it != m.end() && !m.count(n[1])) m[n[1]] = it->second; }
}
static bool oldLayout(const std::string &text) { return text.compare(0, 2, "//") != 0; }      // comments above the settings, up to v1.6.0 test 2
// The full settings file with the user's values in it. missing = the user's file lacked some settings.
static std::string completeIni(const std::string &user, bool &missing) {
    std::map<std::string, std::string> have;
    parseIni(user, have); takeOldNames(have);
    std::string all = DEFAULT_INI, out;
    missing = false;
    for (size_t from = 0; from < all.size(); ) {
        size_t to = all.find('\n', from) + 1;
        std::string line = all.substr(from, to - from);
        size_t eq = line.find('=');
        if (eq != std::string::npos && eq < commentAt(line)) {
            auto it = have.find(upper(trim(line.substr(0, eq))));
            if (it == have.end()) missing = true;
            else line = withValue(line, it->second);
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
    for (const char *k : {"SCALE", "SOFTNESS"}) if (!have.count(k) && !have.count(std::string(k) == "SCALE" ? "SHADOWRESOLUTION" : "SHADOWSOFTNESS") && old.count(k)) out += std::string("\r\n") + k + "=" + old[k] + "\r\n";
    return out;
}
// The same text with one setting changed, comments and all else untouched.
static std::string withSetting(const std::string &text, const std::string &name, const std::string &value) {
    std::string out;
    for (size_t from = 0; from < text.size(); ) {
        size_t to = text.find('\n', from);
        to = to == std::string::npos ? text.size() : to + 1;
        std::string line = text.substr(from, to - from);
        size_t eq = line.find('=');
        if (eq != std::string::npos && eq < commentAt(line) && upper(trim(line.substr(0, eq))) == upper(name))
            line = withValue(line, value);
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
        {"START",0x10},{"BACK",0x20},{"LS",0x40},{"RS",0x80},{"LB",0x100},{"RB",0x200},{"LT",0x10000},{"RT",0x20000},
        {"A",0x1000},{"B",0x2000},{"X",0x4000},{"Y",0x8000}};
    auto it = bits.find(n);
    return it == bits.end() ? 0 : it->second;
}
static void loadConfig(const std::string &userText) {
    std::map<std::string, std::string> defs, raw;
    parseIni(DEFAULT_INI, defs);
    parseIni(userText, raw); takeOldNames(raw);
    for (auto &d : defs) if (!raw.count(d.first)) raw[d.first] = d.second;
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
    cfg.interrogate = key("INTERROGATEKEY"); cfg.interrogatePad = pad("INTERROGATEBUTTON"); cfg.helpPad = pad("SHOWCONTROLSBUTTON");
    cfg.release = key("RELEASEGUARDKEY");         cfg.releasePad = pad("RELEASEGUARDBUTTON");
    cfg.throwKey = key("THROWGUARDKEY"); cfg.melee = key("GAMEMELEEKEY");          cfg.throwPad = pad("THROWGUARDHOLDBUTTON");
   
    cfg.window = key("HOLDOUTWINDOWKEY"); cfg.windowPad = pad("HOLDOUTWINDOWBUTTON"); cfg.reload = key("RELOADSETTINGSKEY");           cfg.help = key("SHOWCONTROLSKEY");
    cfg.god = key("GODMODEKEY"); cfg.invisible = key("INVISIBLEKEY"); cfg.h2h = key("TAKEDOWNCAMERAKEY");
    cfg.h2hOn = num("STARTWITHTAKEDOWNCAMERA") != 0;       cfg.godOn = num("STARTWITHGODMODE") != 0;
    cfg.invincibleOn = num("STARTWITHINVINCIBLE") != 0; cfg.invisibleOn = num("STARTWITHINVISIBLE") != 0;
    cfg.drag = key("DRAGBODYKEY"); cfg.dragPad = pad("DRAGBODYBUTTON");
    cfg.bodyDrag = num("DRAGBODIES") != 0; cfg.dragClimb = num("CLIMBWHILEDRAGGING") != 0;
    cfg.dragDistance = num("DRAGMAXDISTANCE");
    if (!(cfg.dragDistance >= 2)) cfg.dragDistance = 2;
    if (cfg.dragDistance > 20) cfg.dragDistance = 20;
    cfg.dragLiving = num("DRAGLIVINGGUARDS") != 0; cfg.dragCrouched = num("DRAGONLYWHILECROUCHED") != 0; cfg.bodyCarry = num("CARRYBODIES") != 0;
    auto range = [&](const char *k, float lo, float hi) { float v = num(k); return !(v >= lo) ? lo : v > hi ? hi : v; };
    cfg.breakDoors = num("THROWSBREAKDOORS") != 0; cfg.keepHold = num("KEEPHOLDINGAFTERHIT") != 0;
    cfg.deadly = range("DEADLYFALLHEIGHT", 0, 50); cfg.fwdUp = range("FORWARDTHROWUPSPEED", 0, 15); cfg.fwdAhead = range("FORWARDTHROWAHEAD", 0, 300); cfg.farThrow = range("FARTHROWSPEED", 1, 25); cfg.farUp = range("FARTHROWUPSPEED", 0, 15);
    cfg.swap = key("SWAPSHOULDERKEY"); cfg.swapPad = pad("SWAPSHOULDERBUTTON"); cfg.swapOn = num("SWAPSHOULDER") != 0; if (!cfg.swapOn) { cfg.swap = Bind(); cfg.swap.key = 0; cfg.swapPad = Combo(); cfg.swapPad.mask = 0; }      // off: no key, no prompt, nothing blocked
    cfg.carryThrow = key("THROWBODYKEY"); cfg.carryThrowPad = pad("THROWBODYBUTTON");
    float hold = num("CARRYHOLDSECONDS"); if (!(hold >= 0.2f)) hold = 0.2f; cfg.carryHold = hold > 2 ? 2 : hold;
    cfg.markLights = num("MARKLIGHTS") != 0;
    int sound = (int)num("LIGHTMARKSOUND"), volume = (int)num("LIGHTMARKVOLUME");
    if (sound < 0 || sound > 2) { bad("LIGHTMARKSOUND"); sound = 1; }
    cfg.lightSound = sound; cfg.lightVolume = volume < 0 ? 0 : volume > 100 ? 100 : volume;
    cfg.scale = (int)num("SHADOWRESOLUTION");
    if (cfg.scale < 1 || cfg.scale > 4) { bad("SHADOWRESOLUTION"); cfg.scale = 1; }
    float soft = num("SHADOWSOFTNESS");
    if (!(soft >= 0 && soft <= 2)) { bad("SHADOWSOFTNESS"); soft = 1; }
    cfg.softness = soft;                                     // the game draws with it meanwhile
    cfg.softer = key("SHADOWSOFTNESSKEY"); cfg.compare = key("SHADOWCOMPAREKEY"); cfg.prompts = key("TOGGLEPROMPTSKEY"); cfg.freeCam = key("FREECAMERAKEY"); cfg.freeze = key("FREEZEWORLDKEY"); cfg.camStay = key("LEAVECAMERAKEY"); cfg.impact = key("IMPACTZOOMKEY"); cfg.impactZoom = range("IMPACTZOOMSTRENGTH", 1.1f, 5); cfg.camSpeed = range("FREECAMERASPEED", .1f, 50); cfg.lookSpeed = range("FREECAMERALOOKSPEED", .1f, 10);
    cfg.reach = num("INTERROGATEREACH");
    if (raw["BUTTONICONSTYLE"] != "COLOR" && raw["BUTTONICONSTYLE"] != "BW") bad("BUTTONICONSTYLE");
    cfg.monoButtons = raw["BUTTONICONSTYLE"] == "BW";
    if (colorOf(raw["PROMPTKEYCOLOR"]) < 0) bad("PROMPTKEYCOLOR");
    cfg.keyColor = colorOf(raw["PROMPTKEYCOLOR"]); if (colorOf(raw["CAMERAPROMPTKEYCOLOR"]) < 0) bad("CAMERAPROMPTKEYCOLOR"); cfg.camColor = colorOf(raw["CAMERAPROMPTKEYCOLOR"]);
    cfg.hud = num("SHOWPROMPTS") != 0; cfg.intro = num("SHOWSTARTUPCREDIT") != 0;
}
