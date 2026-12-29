// What to show on screen, and the main loop step.
std::string readIniText();                 // provided by the plugin / test
void saveSetting(const char *name, const std::string &value);
bool shadowsReady();
static volatile bool shadowOriginal = false;   // the game's own shadow blur, to compare

static bool usingPad = false, helpOpen = false, introPending = true, introOn = false;
static u32 drawingSince = 0, helpAt = 0, introAt = 0, lastTry = 0;
static u32 grabAt = 0, grabUp = 0; static int grabKey = 0; static volatile bool grabOn = false; static volatile u32 grabMan = 0;       // V: one interrogation grab, from the press until it is over
static std::map<std::string, bool> overrides;     // hotkey choices
static bool down[256];
static bool wasMode = false, wasRelKey = false, wasRelPad = false, wasThrow = false;
static bool wasPadOn = false;
static u32 helpPadSince = 0;            // when the controller help button went down
static bool helpPadShown = false;
static u32 forceAt = 0;                 // a one-press force throw is in progress
static int forceKey = 0;

static void say(const std::string &s) { logLine(s.c_str()); }       // the controls screen shows what is on
static std::string notice; static u32 noticeAt = 0;        // a short message on the screen, beside the game-style prompts
static std::string noticeText() { if (!notice.empty() && ticks() - noticeAt < 2500) return notice; return ""; }
static const char *volatile sayLater = NULL;               // a message from another thread
static bool keyHeld(const Input &in, int k) { return k > 0 && k < 256 && in.key[k]; }
static bool padHeld(const Input &in, const Combo &c) { return c.mask && (in.buttons & c.mask) == c.mask; }

static bool want(const char *name, bool fromIni) {
    auto it = overrides.find(name);
    return it != overrides.end() ? it->second : fromIni;
}
static void reload(bool keepToggles) {
    lastTry = ticks();
    if (grabKey) sendKey(grabKey, false);
    grabKey = 0; grabAt = 0; grabOn = false;
    if (!keepToggles) overrides.clear();
    loadConfig(readIniText());
    unflag();
    sam = sm = 0; guards.clear();
    if (!loadNames()) return;
    findSam();
    if (!sam) return;                                  // menu or loading screen
    guards = objects(GUARD_VT);
    setH2H(want("h2h", cfg.h2hOn));
    bool god = want("god", cfg.godOn), hidden = want("invisible", cfg.invisibleOn);
    if (god || godOn) setGod(god);
    if (cfg.invincibleOn || invincibleOn) setInvincible(cfg.invincibleOn);
    if (hidden || invisibleOn) setInvisible(hidden);
    char msg[80];
    snprintf(msg, sizeof msg, "reloaded: Sam found, %d guards", (int)guards.size());
    logLine(msg);
}
static void toggle(const char *name, bool current, bool (*apply)(bool), const char *label) {
    bool on = !current;
    if (samValid() && apply(on)) {
        overrides[name] = on;
        notice = std::string(label) + (on ? " ON" : " OFF");
    } else notice = std::string(label) + ": NOT IN A LEVEL";
    noticeAt = ticks(); say(notice);
}

// Body carrying (carry.h) fills these in. Without it, or without its animations, the drag key works at once, as it always did.
static bool (*volatile carryHas)() = NULL, (*volatile carryCan)() = NULL, (*volatile carryStill)() = NULL, (*volatile samCrouched)() = NULL;
static volatile bool interCan = false, interFar = false; static volatile int interAsk = 0; static const Combo INTER_PAD = {{"X"}, 0x4000};   // the throw while interrogating: 9 no direction (the prototype's backward), 1 forward, 3 right, 5 back (retail's), 7 left
// Holding him out of a window (window.h), for each player: 1 = in front of one, 2 = the move runs, 3 = he is outside and can be dropped, 4 = dropped
static volatile int winState[2] = {}; static volatile bool winDrop[2] = {}, winAsk[2] = {}, winMelee[2] = {}, winWall[2] = {}, winDown2 = false; static volatile u32 winDownAt[2] = {};      // winMelee: his melee button is to be pressed
static void winPress(bool &was, bool held, int p) { if (held && !was && winState[p] == 3) winDrop[p] = true; was = held; }
static void winKey(bool &was, bool held, int p) { if (held && !was && winState[p] == 1) winAsk[p] = true; was = held; }
static std::string winLine(int p, const std::string &keys) { return winState[p] == 1 && !keys.empty() ? "\n" + keys + (winWall[p] ? "HOLD OVER WALL" : "HOLD OUT WINDOW") : ""; }
static const float ASK_NEAR = 200;                    // the prompt shows this close to a living guard
// wants to carry, is lifting, and holds the throw button
static volatile bool carryAsk_[2] = {};
#define carryAsk carryAsk_[c_two]
static volatile bool carryBusy_[2] = {};
#define carryBusy carryBusy_[c_two]
static volatile bool carryThrowHeld_[2] = {};
#define carryThrowHeld carryThrowHeld_[c_two]
static bool says(bool (*f)()) { return f && f(); }
static bool mayDrag() { return !cfg.dragCrouched || dragging || says(samCrouched); }
static bool onShoulder() { return shoulder_[0] && dragging; }
static bool onShoulder2() { return shoulder_[1] && dragging2; }
static bool carryMoves() { return sh_put || sh_heave || sh_pick || sh_pickAsk || sho.thrown || carryBusy || carryAsk; }
static bool lifting(bool two) { return carryAsk_[two] || carryBusy_[two]; }
static bool (*volatile secondCrouched)() = NULL, (*volatile carryCan2)() = NULL;
static bool mayDrag2() { return !cfg.dragCrouched || dragging2 || says(secondCrouched); }
// The drag key: tapped = drag or let go, held = carry. Carrying: put him down, or drop him while walking.
struct Grip { u32 since; bool was, used; };
static void gripStep(Grip &g, bool held, bool two) {
    As as(two); u32 now = ticks(); auto press = [&] { if (two) dragPresses2 = dragPresses2 + 1; else dragPresses = dragPresses + 1; }; auto may = [&] { return two ? mayDrag2() : mayDrag(); };
    if (held && !g.was) {
        g.since = now; g.used = false;
        if (two ? onShoulder2() : onShoulder()) {
            g.used = true;
            if (sh_pick || sh_pickAsk) press();
            else if (!carryMoves()) { if (says(carryStill)) sh_putAsk = true; else press(); }
        } else if (lifting(two)) g.used = true;
        else if (!says(carryHas)) { g.used = true; if (may()) press(); }
    }
    if (held && !g.used && now - g.since >= (u32)(cfg.carryHold * 1000) && says(two ? carryCan2 : carryCan)) { g.used = true; carryAsk = true; }
    if (!held && g.was && !g.used && may()) press();
    g.was = held;
}
static void grip(bool held) { static Grip g; gripStep(g, held, false); }
static void grip2(bool held) { static Grip g; gripStep(g, held, true); }      // player 2 in split screen
static void carryThrow(bool held, bool two) {
    static bool was[2] = {}; As as(two); carryThrowHeld = held;          // the game's own moves stay blocked until it is let go
    if (held && !was[two] && (two ? onShoulder2() : onShoulder()) && !carryMoves()) sh_heaveAsk = true;
    was[two] = held;
}

static std::string tag(const Bind &k, const Combo &c) {
    if (usingPad && !c.names.empty()) {
        std::string s;
        for (size_t i = 0; i < c.names.size(); i++) s += (i ? "+{" : "{") + c.names[i] + "}";
        return s + " ";
    }
    return k.key ? "[" + k.name + "] " : "";
}
// ---- player 2 in split screen, with his controller
static volatile bool grabOn2 = false, interFar2 = false, press2 = false; static volatile u32 grabMan2 = 0; static u32 grabAt2 = 0; static volatile int interAsk2 = 0;      // press2: his B button is held for him (pads.h)
static bool interrogating2() { u32 m = secondSm(); return m && interrogating(m); }
static std::string padTag(const Combo &c) { std::string s; for (size_t i = 0; i < c.names.size(); i++) s += (i ? "+{" : "{") + c.names[i] + "}"; return s.empty() ? s : s + " "; }
static std::string twiceText(const std::string &let, const std::string &t, bool can) { return let + "RELEASE" + (can && !let.empty() && !t.empty() ? "\n" + t + "OR " + t.substr(0, t.size() - 1) + t + "THROW / FAR THROW" : ""); }
static std::string secondText() {                          // for his own half of the screen
    As two(true); u32 m = cfg.hud ? secondSm() : 0; if (!m) return ""; std::string st = samState(m);
    if (st.find("HumanShield") != std::string::npos) { std::string t = padTag(cfg.throwPad); return t.empty() ? "" : t.substr(0, t.size() - 1) + "+{B} FORCE THROW"; }
    if (winState[1] > 1) return winState[1] == 3 ? padTag(INTER_PAD) + "DROP" : "";
    if (interrogating(m)) { std::string let = padTag(cfg.releasePad); return st == "InterrogateDropState" || let.empty() ? "" : twiceText(let, padTag(INTER_PAD), st == "InterrogateWalkState" && interCan) + winLine(1, padTag(cfg.windowPad)); }
    std::string grab = cfg.bodyDrag ? padTag(cfg.dragPad) : ""; std::string fling = padTag(cfg.carryThrowPad), lift = !grab.empty() && says(carryCan2) ? "HOLD " + grab + "CARRY BODY" : "";
    if (onShoulder2()) return carryMoves() || grab.empty() ? "" : grab + (says(carryStill) ? "PUT DOWN BODY" : "LET GO") + (fling.empty() ? "" : "\n" + fling + "THROW BODY");
    if (dragging2) return grab.empty() ? "" : grab + "LET GO" + (lift.empty() ? "" : "\n" + lift);
    if (lifting(true)) return "";
    std::string ask = !grabOn2 && nearestGuard(ASK_NEAR, g_secondSam) ? padTag(cfg.interrogatePad) : ""; if (!ask.empty()) ask += "INTERROGATE";
    if (!grab.empty() && bodyNear2 && (mayDrag2() || !lift.empty())) { if (!mayDrag2()) return lift; if (lift.empty()) lift = ask; return grab + "DRAG BODY" + (lift.empty() ? "" : "\n" + lift); }
    return ask;
}
// The throw button while interrogating. Pressed twice = the far throw. Alone, it waits a moment for the second press; with a direction the throw has
// begun, and its first second is long enough
struct ThrowPress { bool was; u32 lone, ahead; };
static void throwPress(ThrowPress &p, bool held, bool walks, int x, int y, volatile int &ask, volatile bool &isFar) {
    u32 at = ticks();
    if (held && !p.was && interCan) {
        if (p.lone && walks) { p.lone = 0; isFar = true; ask = 1; }
        else if (p.ahead && at - p.ahead <= 400) { p.ahead = 0; isFar = true; }
        else if (walks) {
            int way = x > 0 ? 3 : x < 0 ? 7 : y > 0 ? 1 : y < 0 ? 5 : 9;
            isFar = false; p.lone = p.ahead = 0;
            if (way == 9) p.lone = at ? at : 1; else { ask = way; if (way == 1) p.ahead = at ? at : 1; }
        }
    }
    if (p.lone && (!walks || at - p.lone > 300)) { p.lone = 0; if (walks) ask = 9; }
    p.was = held;
}
static void stickWay(int lx, int ly, int &x, int &y) { if (abs(lx) > abs(ly)) x = (lx > 12000) - (lx < -12000); else y = (ly > 12000) - (ly < -12000); }
static void second(const Input &in) {                      // main thread, every step
    static bool wasGrab = false, wasLet = false; static u32 up = 0; static ThrowPress tp; u32 m = nameBase ? secondSm() : 0, me = g_secondSam;
    auto pad = [&](const Combo &c) { return c.mask && (in.buttons2 & c.mask) == c.mask; };
    if (!m) { if (grabOn2) { unflag2(); grabOn2 = false; } press2 = false; wasGrab = wasLet = false; tp = ThrowPress(); return; }
    std::string st = samState(m); bool ask = pad(cfg.interrogatePad), busy = interrogating(m), walks = st == "InterrogateWalkState";
    if (ask && !wasGrab && !grabOn2 && !busy && !dragging2 && !lifting(true) && st.find("HumanShield") == std::string::npos) {
        guards = objects(GUARD_VT); int n = flagNear(cfg.reach, me);
        if (n) { grabMan2 = nearestGuard(cfg.reach, me); grabAt2 = ticks(); up = 0; grabOn2 = true; }
        logLine(("player 2, interrogate: " + std::to_string(n) + " guards in reach, he is in: " + st).c_str());
    }
    wasGrab = ask;
    if (grabOn2) {
        u32 t = ticks() - grabAt2; press2 = t >= 60 && t < 160; if (t >= 160 && !up) up = ticks();
        if (busy && (!flagged2 || (walks && guardFar(flagged2, me) > 60))) { u32 g = nearestGuard(cfg.reach, me); if (g && (!flagged2 || guardFar(g, me) < 60)) flagged2 = g; }
        if (!busy && up && (flagged2 || ticks() - up > 900)) {
            if (!flagged2) logLine(("player 2, interrogate: the game did not grab anyone, he is in: " + st).c_str());
            unflag2(); grabOn2 = false;
        }
    }
    int x = 0, y = 0; stickWay(in.lx2, in.ly2, x, y);
    throwPress(tp, (in.buttons2 & 0x30F) == 0 && pad(INTER_PAD), interCan && walks, x, y, interAsk2, interFar2); static bool wasDrop = false; winPress(wasDrop, pad(INTER_PAD), 1);
    static bool wasOut = false, pressed = false; winKey(wasOut, !(in.buttons2 & 0x300 & ~cfg.windowPad.mask) && pad(cfg.windowPad), 1);
    if (winMelee[1] && !pressed) { pressed = true; winDownAt[1] = ticks(); winDown2 = true; } if (winDown2 && ticks() - winDownAt[1] >= 100) winDown2 = false; if (!winMelee[1] && !winDown2) pressed = false;
    bool let = pad(cfg.releasePad); if (let && !wasLet && winState[1] < 2) release("player 2", in.buttons2, m); wasLet = let;
}
static std::string helpText() {
    std::string out = "SPLINTER CELL: CONVICTION UNCUT V1.7.1\n ";
    auto row = [&](const Bind &k, const Combo *c, const char *what, const char *how = "") {
        std::string s = k.key ? "[" + k.name + "]" : "";
        if (c && !c->names.empty()) {
            if (!s.empty()) s += " / ";
            for (size_t i = 0; i < c->names.size(); i++) s += (i ? "+{" : "{") + c->names[i] + "}";
        }
        if (!s.empty()) out += "\n" + (how + s) + "  " + what;
    };
    row(cfg.interrogate, &cfg.interrogatePad, "INTERROGATE");
    row(cfg.release, &cfg.releasePad, "RELEASE TARGET");
    Combo throwIcons = cfg.throwPad;
    if (!throwIcons.names.empty()) throwIcons.names.push_back("B");     // B = melee
    row(cfg.throwKey, &throwIcons, "FORCE THROW HUMAN SHIELD");
    if (interCan) row(cfg.throwKey, &INTER_PAD, "THROW TARGET (TWICE = FAR)");
    if (winState[0] == 1) row(cfg.window, &cfg.windowPad, winWall[0] ? "HOLD OVER WALL" : "HOLD OUT WINDOW");
    if (cfg.bodyDrag) {
        bool carry = says(carryHas); row(cfg.drag, &cfg.dragPad, "DRAG BODY / LET GO");
        if (carry) { row(cfg.drag, &cfg.dragPad, "CARRY BODY", "HOLD "); row(cfg.carryThrow, &cfg.carryThrowPad, "THROW CARRIED BODY"); }
    }
    row(cfg.god, NULL, godOn ? "GOD MODE: ON" : "GOD MODE: OFF");
    row(cfg.invisible, NULL, invisibleOn ? "INVISIBLE: ON" : "INVISIBLE: OFF");
    row(cfg.h2h, NULL, h2hOn ? "TAKEDOWN CAMERA: ON" : "TAKEDOWN CAMERA: OFF");
    if (shadowsReady()) { row(cfg.softer, NULL, "SHADOW SOFTNESS"); row(cfg.compare, NULL, "ORIGINAL SHADOW BLUR"); }
    row(cfg.reload, NULL, "RELOAD MOD");
    std::string keys = cfg.help.key ? "[" + cfg.help.name + "]" : "";
    if (!cfg.helpPad.names.empty()) {
        keys += keys.empty() ? "HOLD " : " / HOLD ";
        for (size_t i = 0; i < cfg.helpPad.names.size(); i++) keys += (i ? "+{" : "{") + cfg.helpPad.names[i] + "}";
    }
    if (!keys.empty()) out += "\n" + keys + "  SHOW / HIDE THIS HELP";
    return out;
}
static std::string screenText() {
    u32 now = ticks();
    if (helpPadShown) return helpText();
    if (introOn) {
        u32 t = now - introAt;
        if (t < 4000) return "MOD MADE BY: SPLINTER CELL VIDEO GAME SERIES";
        if (t < 4500) return "";                              // credit fades out
        if (t < 8500) {
            std::string keys = cfg.help.key ? "[" + cfg.help.name + "]" : "";
            if (!cfg.helpPad.names.empty()) {
                keys += keys.empty() ? "HOLD " : " / HOLD ";
                for (size_t i = 0; i < cfg.helpPad.names.size(); i++) keys += (i ? "+{" : "{") + cfg.helpPad.names[i] + "}";
            }
            if (!keys.empty()) return keys + "  SHOW CONTROLS";
        }
        introOn = false;
    }
    if (helpOpen) {
        if (now - helpAt < 12000) return helpText();
        helpOpen = false;
    }
    if (!cfg.hud) return "";                              // no prompts
    if (samValid() && samState().find("HumanShield") != std::string::npos) {
        std::string t = tag(cfg.throwKey, cfg.throwPad);
        if (t.empty()) return "";
        if (usingPad && !cfg.throwPad.names.empty()) t = t.substr(0, t.size() - 1) + "+{B} ";
        return t + "FORCE THROW";
    }
    if (samValid() && winState[0] > 1) { std::string t = tag(cfg.throwKey, INTER_PAD); return winState[0] == 3 && !t.empty() ? t + "DROP" : ""; }
    if (samValid() && interrogating()) {
        if (samState() == "InterrogateDropState") return "";        // already letting go or throwing
        bool walk = samState() == "InterrogateWalkState"; std::string let = tag(cfg.release, cfg.releasePad), t = tag(cfg.throwKey, INTER_PAD);
        return twiceText(let, t, walk && interCan) + (let.empty() ? "" : winLine(0, tag(cfg.window, cfg.windowPad)));
    }
    std::string grab = tag(cfg.drag, cfg.dragPad), fling = tag(cfg.carryThrow, cfg.carryThrowPad), lift = !grab.empty() && says(carryCan) ? "HOLD " + grab + "CARRY BODY" : "";
    if (onShoulder()) return carryMoves() ? "" : grab + (says(carryStill) ? "PUT DOWN BODY" : "LET GO") + (fling.empty() ? "" : "\n" + fling + "THROW BODY");
    if (dragging) return grab + "LET GO" + (lift.empty() ? "" : "\n" + lift);
    if (!samValid() || lifting(false)) return "";
    std::string ask = !grabOn && nearestGuard(ASK_NEAR) ? tag(cfg.interrogate, cfg.interrogatePad) : ""; if (!ask.empty()) ask += "INTERROGATE";
    if (bodyNear && (mayDrag() || !lift.empty())) {
        if (!mayDrag()) return lift;
        if (lift.empty()) lift = ask;                         // two lines at most
        return grab + "DRAG BODY" + (lift.empty() ? "" : "\n" + lift);
    }
    return ask;
}

static bool tap(const Input &in, const Bind &b) {
    bool now = keyHeld(in, b.key), fresh = b.key && now && !down[b.key & 255];
    if (b.key) down[b.key & 255] = now;
    return fresh;
}
// The keys that need no memory search, and the text. Also called during a search, so it must never start one.
static std::string quick(Input &in) {
    if (!in.foreground) { memset(in.key, 0, sizeof in.key); in.buttons = in.buttons2 = 0; in.lx2 = in.ly2 = in.lx = in.ly = in.rx = in.ry = 0; }

    // which device was used last, so prompts show the right buttons
    if (in.noPad) usingPad = false;
    else if (in.buttons || abs(in.lx) > 16000 || abs(in.ly) > 16000 || abs(in.rx) > 16000 || abs(in.ry) > 16000) usingPad = true;
    else for (int k : {0x57, 0x41, 0x53, 0x44, 0x20, 0x01, 0x02, cfg.interrogate.key, cfg.release.key, cfg.throwKey.key, cfg.window.key, cfg.drag.key, cfg.carryThrow.key})
        if (keyHeld(in, k)) { usingPad = false; break; }

    if (const char *later = sayLater) { sayLater = NULL; say(later); }
    auto tapped = [&](const Bind &b) { return tap(in, b); };

    // the intro plays once, a few seconds after the game starts drawing
    if (in.drawing && !drawingSince) drawingSince = ticks();
    if (introPending && cfg.intro && in.foreground && drawingSince && ticks() - drawingSince >= 2000) {
        introOn = true; introAt = ticks(); introPending = false;
    }
    if (tapped(cfg.help)) {
        if (introOn || helpOpen) introOn = helpOpen = false;
        else { helpOpen = true; helpAt = ticks(); }
    }
    if (padHeld(in, cfg.helpPad)) {
        if (!helpPadSince) helpPadSince = ticks();
        if (ticks() - helpPadSince >= 1000) { helpPadShown = true; introOn = helpOpen = false; }
    } else { helpPadSince = 0; helpPadShown = false; }        // let go: it fades out
    bool soften = tapped(cfg.softer), compare = tapped(cfg.compare);
    if (soften && shadowsReady()) {
        float next = 1;
        for (float x : {0.7f, 0.4f, 0.25f, 0.1f}) if (x < cfg.softness - 0.001f) { next = x; break; }
        cfg.softness = next; shadowOriginal = false;
        char b[16]; snprintf(b, sizeof b, "%g", (double)next);
        saveSetting("ShadowSoftness", b); say(std::string("SHADOW SOFTNESS ") + b);
    }
    if (compare && shadowsReady()) { shadowOriginal = !shadowOriginal; say(shadowOriginal ? "ORIGINAL SHADOW BLUR" : "YOUR SHADOW BLUR"); }

    if (cfg.bodyDrag) {
        grip(keyHeld(in, cfg.drag.key) || padHeld(in, cfg.dragPad));
        grip2(cfg.dragPad.mask && (in.buttons2 & cfg.dragPad.mask) == cfg.dragPad.mask);
        carryThrow(keyHeld(in, cfg.carryThrow.key) || padHeld(in, cfg.carryThrowPad), false);
        carryThrow(cfg.carryThrowPad.mask && (in.buttons2 & cfg.carryThrowPad.mask) == cfg.carryThrowPad.mask, true);
    }
    return screenText();
}

// call about every 10 ms; returns the on-screen text
static std::string step(const Input &raw) {
    Input in = raw;
    quick(in);
    auto tapped = [&](const Bind &b) { return tap(in, b); };
    if (tapped(cfg.reload)) { reload(false); say("MOD RELOADED"); }
    else if (!samValid() && ticks() - lastTry > 5000) reload(true);   // checkpoint or new level

    if (tapped(cfg.god)) toggle("god", godOn, setGod, "GOD MODE");
    if (tapped(cfg.invisible)) toggle("invisible", invisibleOn, setInvisible, "INVISIBLE");
    if (tapped(cfg.h2h)) toggle("h2h", h2hOn, setH2H, "TAKEDOWN CAMERA");

    // one press of the throw key: arm the throw and press melee for the player
    bool throwNow = keyHeld(in, cfg.throwKey.key);
    if (throwNow && !wasThrow && !forceAt && cfg.melee.key) {
        std::string st = samValid() ? samState() : "";
        logLine(("force throw key, Sam is in: " + (st.empty() ? std::string("?") : st)).c_str());
        if (st.find("HumanShield") != std::string::npos && throwCodeOk()) {
            forceAt = ticks(); forceKey = cfg.melee.key;
            patch8(THROW_ADDR, 0x8B);
            sendKey(forceKey, true);
        }
    }
    wasThrow = throwNow;
    if (forceAt && forceKey && ticks() - forceAt >= 80) { sendKey(forceKey, false); forceKey = 0; }
    if (forceAt && ticks() - forceAt >= 600) forceAt = 0;

    static ThrowPress mine; int x = keyHeld(in, 'D') - keyHeld(in, 'A'), y = keyHeld(in, 'W') - keyHeld(in, 'S'); if (!x && !y) stickWay(in.lx, in.ly, x, y);
    throwPress(mine, keyHeld(in, cfg.throwKey.key) || ((in.buttons & 0x30F) == 0 && padHeld(in, INTER_PAD)), interCan && samValid() && samState() == "InterrogateWalkState", x, y, interAsk, interFar); static bool wasDrop = false; winPress(wasDrop, keyHeld(in, cfg.throwKey.key) || padHeld(in, INTER_PAD), 0);
    static bool wasOut = false, winDone = false; static int winDown = 0; winKey(wasOut, keyHeld(in, cfg.window.key) || (!(in.buttons & 0x300 & ~cfg.windowPad.mask) && padHeld(in, cfg.windowPad)), 0);
    if (winMelee[0] && !winDone && !grabKey && cfg.melee.key) { winDone = true; winDown = cfg.melee.key; winDownAt[0] = ticks(); sendKey(winDown, true); }
    if (winDown && ticks() - winDownAt[0] >= 80) { sendKey(winDown, false); winDown = 0; } if (!winMelee[0] && !winDown) winDone = false;
    second(in);
    keepHolding();
    if (throwCodeOk()) {
        int b = forceAt || padHeld(in, cfg.throwPad) || (g_split && cfg.throwPad.mask && (in.buttons2 & cfg.throwPad.mask) == cfg.throwPad.mask) ? 0x8B : 0x33;
        if (rd8(THROW_ADDR) != b) patch8(THROW_ADDR, b);
    }
    if (nameBase) {
        // V: let the game interrogate instead of kill, press the melee key once for the player, and take it all back afterwards
        bool ask = keyHeld(in, cfg.interrogate.key), askPad = padHeld(in, cfg.interrogatePad);
        bool pressed = (ask && !wasMode) || (askPad && !wasPadOn); wasMode = ask; wasPadOn = askPad;
        std::string st = samValid() ? samState() : "";
        if (pressed && !grabOn && !forceAt && cfg.melee.key && !st.empty() && !interrogating() && !dragging && !onShoulder() && !lifting(false) && st.find("HumanShield") == std::string::npos) {
            guards = objects(GUARD_VT);                        // guards may have arrived since
            int n = flagNear(cfg.reach); if (n) { grabMan = nearestGuard(cfg.reach); grabAt = ticks(); grabUp = 0; grabOn = true; }
            logLine(("interrogate key, " + std::to_string(n) + " guards in reach, Sam is in: " + st).c_str());
        }
        if (grabOn) {
            u32 t = ticks() - grabAt; bool in_ = !st.empty() && interrogating();
            if (!grabUp && !grabKey && t >= 60) { grabKey = cfg.melee.key; sendKey(grabKey, true); }
            if (grabKey && t >= 140) { sendKey(grabKey, false); grabKey = 0; grabUp = ticks(); }
            // The game may take another guard than the nearest one. Once Sam holds him, he stands where Sam stands.
            bool holds = st == "InterrogateWalkState";
            if (in_ && (!flagged || (holds && guardFar(flagged) > 60))) { u32 g = nearestGuard(cfg.reach); if (g && (!flagged || guardFar(g) < 60)) flagged = g; }
            if (!in_ && !grabKey && grabUp && (flagged || ticks() - grabUp > 900 || st.empty())) {
                if (!flagged) logLine(("interrogate: the game did not grab anyone, Sam is in: " + st).c_str());
                unflag(); grabOn = false;
            }
        }
        bool relKey = keyHeld(in, cfg.release.key), relPad = padHeld(in, cfg.releasePad);
        if (winState[0] > 1) {} else if (relKey && !wasRelKey) release("keyboard", in.buttons);
        else if (relPad && !wasRelPad) release("controller", in.buttons);
        wasRelKey = relKey; wasRelPad = relPad;
    }
    return screenText();
}
