// What to show on screen, and the main loop step.
std::string readIniText();                 // provided by the plugin / test
void saveSetting(const char *name, const std::string &value);
bool shadowsReady();
static volatile bool shadowOriginal = false;   // the game's own shadow blur, to compare

static bool usingPad = false, helpOpen = false, introPending = true, introOn = false;
static u32 drawingSince = 0, helpAt = 0, introAt = 0, toastAt = 0, lastTry = 0;
static u32 grabAt = 0, grabUp = 0; static int grabKey = 0; static volatile bool grabOn = false; static volatile u32 grabMan = 0;       // V: one interrogation grab, from the press until it is over
static std::string toast;
static std::map<std::string, bool> overrides;     // hotkey choices
static bool down[256];
static bool wasMode = false, wasRelKey = false, wasRelPad = false, wasThrow = false;
static volatile long dragPresses = 0;      // the body thread picks these up
static bool wasPadOn = false;
static u32 helpPadSince = 0;            // when the controller help button went down
static bool helpPadShown = false;
static u32 forceAt = 0;                 // a one-press force throw is in progress
static int forceKey = 0;

static void say(const std::string &s) { toast = s; toastAt = ticks(); }
static const char *volatile sayLater = NULL;               // a message from another thread, shown by the main one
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
        say(std::string(label) + (on ? " ON" : " OFF"));
    } else say(std::string(label) + ": NOT IN A LEVEL");
}

// Body carrying (carry.h) fills these in. Without it, or without its animations, the drag key works at once, as it always did.
static bool (*volatile carryHas)() = NULL, (*volatile carryCan)() = NULL, (*volatile carryStill)() = NULL, (*volatile samCrouched)() = NULL;
static volatile bool interCan = false, interFar = false; static volatile int interAsk = 0; static const Combo INTER_PAD = {{"X"}, 0x4000};   // the throw while interrogating: 9 no direction (the prototype's backward), 1 forward, 3 right, 5 back (retail's), 7 left
static const float ASK_NEAR = 200;                    // the prompt shows this close to a living guard
static volatile bool carryAsk = false, carryBusy = false, carryThrowHeld = false;
static bool says(bool (*f)()) { return f && f(); }
static bool mayDrag() { return !cfg.dragCrouched || dragging || says(samCrouched); }
static bool onShoulder() { return shoulder && dragging; }
static bool carryMoves() { return sh_put || sh_heave || sh_pick || sh_pickAsk || sho.thrown || carryBusy || carryAsk; }
// The drag key: tapped = drag or let go, held = carry. Carrying: put him down, or drop him while walking.
static void grip(bool held) {
    static u32 since = 0; static bool was = false, used = false; u32 now = ticks();
    if (held && !was) {
        since = now; used = false;
        if (onShoulder()) {
            used = true;
            if (sh_pick || sh_pickAsk) dragPresses = dragPresses + 1;
            else if (!carryMoves()) { if (says(carryStill)) sh_putAsk = true; else dragPresses = dragPresses + 1; }
        } else if (carryBusy || carryAsk) used = true;
        else if (!says(carryHas)) { used = true; if (mayDrag()) dragPresses = dragPresses + 1; }
    }
    if (held && !used && now - since >= (u32)(cfg.carryHold * 1000) && says(carryCan)) { used = true; carryAsk = true; }
    if (!held && was && !used && mayDrag()) dragPresses = dragPresses + 1;
    was = held;
}
static void carryThrow(bool held) {
    static bool was = false; carryThrowHeld = held;          // the game's own moves stay blocked until it is let go
    if (held && !was && onShoulder() && !carryMoves()) sh_heaveAsk = true;
    was = held;
}

static std::string tag(const Bind &k, const Combo &c) {
    if (usingPad && !c.names.empty()) {
        std::string s;
        for (size_t i = 0; i < c.names.size(); i++) s += (i ? "+{" : "{") + c.names[i] + "}";
        return s + " ";
    }
    return k.key ? "[" + k.name + "] " : "";
}
static std::string helpText() {
    std::string out = "SPLINTER CELL: CONVICTION UNCUT V1.5.1\n ";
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
    if (cfg.bodyDrag) {
        bool carry = says(carryHas); row(cfg.drag, &cfg.dragPad, "DRAG BODY / LET GO");
        if (carry) { row(cfg.drag, &cfg.dragPad, "CARRY BODY", "HOLD "); row(cfg.carryThrow, &cfg.carryThrowPad, "THROW CARRIED BODY"); }
    }
    row(cfg.god, NULL, "GOD MODE");
    row(cfg.invisible, NULL, "INVISIBLE");
    row(cfg.h2h, NULL, "H2H TAKEDOWN CAMERA");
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
    if (!toast.empty() && now - toastAt < cfg.labelMs) return toast;
    if (samValid() && samState().find("HumanShield") != std::string::npos) {
        std::string t = tag(cfg.throwKey, cfg.throwPad);
        if (t.empty()) return "";
        if (usingPad && !cfg.throwPad.names.empty()) t = t.substr(0, t.size() - 1) + "+{B} ";
        return t + "FORCE THROW";
    }
    if (samValid() && interrogating()) {
        if (samState() == "InterrogateDropState") return "";        // already letting go or throwing
        bool walk = samState() == "InterrogateWalkState"; std::string let = tag(cfg.release, cfg.releasePad), t = tag(cfg.throwKey, INTER_PAD);
        return let + "RELEASE" + (walk && interCan && !let.empty() && !t.empty() ? "\n" + t.substr(0, t.size() - 1) + t + "FAR THROW\n" + t + "THROW" : "");
    }
    std::string grab = tag(cfg.drag, cfg.dragPad), fling = tag(cfg.carryThrow, cfg.carryThrowPad), lift = !grab.empty() && says(carryCan) ? "HOLD " + grab + "CARRY BODY" : "";
    if (onShoulder()) return carryMoves() ? "" : grab + (says(carryStill) ? "PUT DOWN BODY" : "LET GO") + (fling.empty() ? "" : "\n" + fling + "THROW BODY");
    if (dragging) return grab + "LET GO" + (lift.empty() ? "" : "\n" + lift);
    if (!samValid() || carryBusy || carryAsk) return "";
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
    if (!in.foreground) { memset(in.key, 0, sizeof in.key); in.buttons = 0; in.lx = in.ly = in.rx = in.ry = 0; }

    // which device was used last, so prompts show the right buttons
    if (in.noPad) usingPad = false;
    else if (in.buttons || abs(in.lx) > 16000 || abs(in.ly) > 16000 || abs(in.rx) > 16000 || abs(in.ry) > 16000) usingPad = true;
    else for (int k : {0x57, 0x41, 0x53, 0x44, 0x20, 0x01, 0x02, cfg.interrogate.key, cfg.release.key, cfg.throwKey.key, cfg.drag.key, cfg.carryThrow.key})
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
        saveSetting("Softness", b); say(std::string("SHADOW SOFTNESS ") + b);
    }
    if (compare && shadowsReady()) { shadowOriginal = !shadowOriginal; say(shadowOriginal ? "ORIGINAL SHADOW BLUR" : "YOUR SHADOW BLUR"); }

    if (cfg.bodyDrag) {
        grip(keyHeld(in, cfg.drag.key) || padHeld(in, cfg.dragPad));
        carryThrow(keyHeld(in, cfg.carryThrow.key) || padHeld(in, cfg.carryThrowPad));
    }
    return cfg.hud ? screenText() : "";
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
    if (tapped(cfg.h2h)) toggle("h2h", h2hOn, setH2H, "H2H CAMERA");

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

    static bool wasInter = false; bool inter = keyHeld(in, cfg.throwKey.key) || (in.buttons & 0x30F) == 0 && padHeld(in, INTER_PAD);
    // pressed twice = the far throw. Alone, the key waits a moment for the second press; with W the throw has begun, and its first second is long enough
    static u32 lone = 0, ahead = 0; u32 at = ticks(); bool walks = interCan && samValid() && samState() == "InterrogateWalkState";
    if (inter && !wasInter && interCan) {
        if (lone && walks) { lone = 0; interFar = true; interAsk = 1; }
        else if (ahead && at - ahead <= 400) { ahead = 0; interFar = true; }
        else if (walks) {
            int x = keyHeld(in, 'D') - keyHeld(in, 'A'), y = keyHeld(in, 'W') - keyHeld(in, 'S');
            if (!x && !y) { if (abs(in.lx) > abs(in.ly)) x = (in.lx > 12000) - (in.lx < -12000); else y = (in.ly > 12000) - (in.ly < -12000); }
            int way = x > 0 ? 3 : x < 0 ? 7 : y > 0 ? 1 : y < 0 ? 5 : 9;
            interFar = false; lone = ahead = 0;
            if (way == 9) lone = at ? at : 1; else { interAsk = way; if (way == 1) ahead = at ? at : 1; }
        }
    }
    if (lone && (!walks || at - lone > 300)) { lone = 0; if (walks) interAsk = 9; }
    wasInter = inter;
    if (throwCodeOk()) {
        int b = forceAt || padHeld(in, cfg.throwPad) ? 0x8B : 0x33;
        if (rd8(THROW_ADDR) != b) patch8(THROW_ADDR, b);
    }
    if (nameBase) {
        // V: let the game interrogate instead of kill, press the melee key once for the player, and take it all back afterwards
        bool ask = keyHeld(in, cfg.interrogate.key), askPad = padHeld(in, cfg.interrogatePad);
        bool pressed = (ask && !wasMode) || (askPad && !wasPadOn); wasMode = ask; wasPadOn = askPad;
        std::string st = samValid() ? samState() : "";
        if (pressed && !grabOn && !forceAt && cfg.melee.key && !st.empty() && !interrogating() && !dragging && !onShoulder() && !carryBusy && !carryAsk && st.find("HumanShield") == std::string::npos) {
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
        if (relKey && !wasRelKey) release("keyboard", in.buttons);
        else if (relPad && !wasRelPad) release("controller", in.buttons);
        wasRelKey = relKey; wasRelPad = relPad;
    }
    return cfg.hud ? screenText() : "";
}
