// Free camera. The game asks its camera object (ECamera) for its place once per picture: CharacterControl.PlayerCalcView calls m_camera.Update(), the game's numbered
// function 1001, then copies ECamera.Location and .Rotation. We stand in for number 1001 in the game's table: its own work first, then our place.
// Meanwhile player 1 stands still (bStopInput, movement strength 0, blocked actions), the HUD is in the game's cinematic mode (what its HideHUD command does), and the
// world can be frozen (LevelInfo.Pauser; bPlayersOnly does nothing any more). Saved positions are flown through on a smooth path.
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
static volatile bool fcOn = false; static volatile int fcWorld = 0;      // 0 = the world goes on, 1 = paused (Pauser)
struct FcMove { volatile float ahead, side, up, speed, turn, tilt, roll, zoom; }; static FcMove fcMove = {};
static u32 fcSam = 0, fcCtl = 0, fcCam = 0, fcLevel = 0, fcWho = 0; static float fcAt[3], fcVel[3], fcYaw, fcPitch, fcYawV, fcPitchV; static volatile bool fcSet = false;
static volatile long fcPictures = 0; static float fcMouseMost = 0;
static bool fcProp(const char *cls, const char *name, Prop &p) { auto k = w_props.find(cls); if (k != w_props.end()) for (auto &x : k->second) if (lower(x.name) == lower(name)) { p = x; return true; } return false; }
static Prop fcLoc, fcRot, fcStop, fcPause, fcFov; static bool fcBits[3] = {};      // found: stop, pause, field of view
struct FcBit { u32 at = 0, mask = 0; void on(u32 o, const Prop &p) { u32 v = rd32(o + p.off); if (at || !o || (v & p.mask)) return; wr32(o + p.off, v | p.mask); at = o + p.off; mask = p.mask; } void off(bool there) { if (at && there) wr32(at, rd32(at) & ~mask); at = 0; } };
static FcBit fcStopBit; static u32 fcPausedAt = 0;

// ---- the mouse, read by ourselves: the game's own look may stand still with its input
// Only while the camera is on: taking the mouse ends the raw mouse input of others in this process (FusionFix's RawInputMouse), so that is registered again afterwards.
static IDirectInputDevice8A *fcMouse = NULL; static volatile bool fcMouseOk = false; static CRITICAL_SECTION fcMouseLock; static RAWINPUTDEVICE fcRaw; static bool fcHadRaw = false;
static bool fcRawNow(RAWINPUTDEVICE &out) { RAWINPUTDEVICE d[16]; UINT n = 16; n = GetRegisteredRawInputDevices(d, &n, sizeof d[0]); if (n != (UINT)-1) for (UINT i = 0; i < n && i < 16; i++) if (d[i].usUsagePage == 1 && d[i].usUsage == 2) { out = d[i]; return true; } return false; }
static bool fcMouseMine = false;
static void fcMouseOpen() {
    fcMouseMine = true;
    static const GUID SYSMOUSE = {0x6F1D2B60, 0xD5A0, 0x11CF, {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0, 0}}, IID8A = {0xBF798030, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0}};
    static const GUID X = {0xA36D02E0, 0xC9F3, 0x11CF, {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0, 0}}, Y = {0xA36D02E1, 0xC9F3, 0x11CF, {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0, 0}}, Z = {0xA36D02E2, 0xC9F3, 0x11CF, {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0, 0}};
    static DIOBJECTDATAFORMAT o[7] = {{&X, 0, DIDFT_AXIS | DIDFT_ANYINSTANCE, 0}, {&Y, 4, DIDFT_AXIS | DIDFT_ANYINSTANCE, 0}, {&Z, 8, 0x80000000 | DIDFT_AXIS | DIDFT_ANYINSTANCE, 0}, {NULL, 12, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}, {NULL, 13, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}, {NULL, 14, 0x80000000 | DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}, {NULL, 15, 0x80000000 | DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}};
    static const DIDATAFORMAT form = {sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_RELAXIS, 16, 7, o}; static IDirectInput8A *di = NULL; static bool tried = false; HRESULT r = S_OK;
    if (!tried) { tried = true; InitializeCriticalSection(&fcMouseLock); typedef HRESULT(WINAPI * Make)(HINSTANCE, DWORD, REFIID, void **, IUnknown *); HMODULE m = LoadLibraryA("dinput8.dll"); Make make = m ? (Make)(void *)GetProcAddress(m, "DirectInput8Create") : NULL; if (!make || FAILED(make(g_self, 0x800, IID8A, (void **)&di, NULL))) di = NULL; }
    EnterCriticalSection(&fcMouseLock); fcHadRaw = fcRawNow(fcRaw); fcMouse = NULL; r = di ? di->CreateDevice(SYSMOUSE, &fcMouse, NULL) : E_FAIL;
    if (SUCCEEDED(r)) r = fcMouse->SetDataFormat(&form); if (SUCCEEDED(r)) r = fcMouse->SetCooperativeLevel(GetForegroundWindow(), DISCL_BACKGROUND | DISCL_NONEXCLUSIVE); if (SUCCEEDED(r)) r = fcMouse->Acquire();
    fcMouseOk = SUCCEEDED(r); LeaveCriticalSection(&fcMouseLock); note("free camera: mouse %s (%08X), raw input before: %s, flags %X, window %p", fcMouseOk ? "ready" : "NOT there, arrow keys only", (u32)r, fcHadRaw ? "yes" : "no", (u32)fcRaw.dwFlags, (void *)fcRaw.hwndTarget);
}
static void fcMouseClose() {
    if (!fcMouseMine) return; fcMouseMine = false;
    EnterCriticalSection(&fcMouseLock); fcMouseOk = false; if (fcMouse) { fcMouse->Unacquire(); fcMouse->Release(); fcMouse = NULL; }
    RAWINPUTDEVICE now = {}; bool still = fcRawNow(now), back = true; if (fcHadRaw) back = RegisterRawInputDevices(&fcRaw, 1, sizeof fcRaw); DWORD e = back ? 0 : GetLastError(); LeaveCriticalSection(&fcMouseLock);
    note("free camera: mouse given back, raw input was %s, window %p; registered again: %s %lu", still ? "there" : "GONE", (void *)now.hwndTarget, !fcHadRaw ? "not needed" : back ? "yes" : "FAILED", e);
}
static bool fcMouseMoved(float &x, float &y, float &wheel) {
    if (!fcMouseOk) return false; EnterCriticalSection(&fcMouseLock); long d[4] = {}; HRESULT r = fcMouseOk && fcMouse ? fcMouse->GetDeviceState(16, d) : E_FAIL; if (FAILED(r) && fcMouse) fcMouse->Acquire(); LeaveCriticalSection(&fcMouseLock); if (FAILED(r)) return false;
    x = (float)d[0]; y = (float)d[1]; wheel = d[2] / 120.f; fcMouseMost = std::max(fcMouseMost, std::max(std::fabs(x), std::fabs(y))); return true;
}

// ---- the saved positions and the way through them. A pose: place, direction, up / down, tilt, field of view
struct FcPose { float v[7]; int at; };                    // at = its time on the timeline, in tenths of a second
static float fcRoll = 0, fcRollV = 0, fcFovNow = 0, fcFovWant = 0, fcFovWas = 0; static std::vector<FcPose> fcPath; static volatile int fcCount = 0, fcAsk = 0, fcCur = 0, fcOnKey = 0, fcLong = 0; static volatile bool fcPlaying = false;      // fcCur = the time on the timeline, fcOnKey = which keyframe is there (0 = none), fcLong = first to last
 static double fcTime = 0;
struct FcWay {
    std::vector<float> t; std::vector<FcPose> p, m; float total = 0;
    float speed(size_t i) const { float d = 0; for (int q = 0; q < 3; q++) d += (p[i + 1].v[q] - p[i].v[q]) * (p[i + 1].v[q] - p[i].v[q]); return std::sqrt(d) / (t[i + 1] - t[i]); }
    bool still(size_t i) const { return !memcmp(p[i].v, p[i + 1].v, sizeof p[i].v); }      // the same spot saved again: the camera waits there
    FcWay(const std::vector<FcPose> &path) : p(path) {
        size_t n = p.size(); if (n < 2) return; for (size_t i = 1; i < n; i++) { if (still(i - 1)) p[i].v[3] = p[i - 1].v[3]; else p[i].v[3] += 65536 * std::floor((p[i - 1].v[3] - p[i].v[3]) / 65536 + .5f); if (i + 1 < n && !memcmp(path[i].v, path[i + 1].v, sizeof path[i].v)) memcpy(p[i + 1].v, p[i].v, sizeof p[i].v); }      // turns the short way round
        for (auto &x : p) t.push_back((x.at - p[0].at) / 10.f); total = t.back(); m.resize(n);
        for (int k = 0; k < 7; k++) for (size_t i = 0; i < n; i++) {
            if ((i && still(i - 1)) || (i + 1 < n && still(i))) { m[i].v[k] = 0; continue; }      // comes to rest before a wait and starts from rest after it
            auto slope = [&](size_t j) { return (p[j + 1].v[k] - p[j].v[k]) / (t[j + 1] - t[j]); }; if (!i || i + 1 == n) { m[i].v[k] = slope(i ? i - 1 : 0); continue; }
            float a = slope(i - 1), b = slope(i), h = t[i] - t[i - 1], g = t[i + 1] - t[i], s = (a * g + b * h) / (h + g); if (k < 3) { float most = 3 * std::min(speed(i - 1), speed(i)), have = 0; for (int q = 0; q < 3; q++) { float c = (((p[i].v[q] - p[i - 1].v[q]) / h) * g + ((p[i + 1].v[q] - p[i].v[q]) / g) * h) / (h + g); have += c * c; } have = std::sqrt(have); if (have > most) s *= most / have; }      // a slow stretch beside a fast one: no swinging past
            else s = a * b <= 0 ? 0 : (s > 0 ? 1 : -1) * std::min(std::fabs(s), 3 * std::min(std::fabs(a), std::fabs(b))); m[i].v[k] = s;      // directions and zoom never swing past a saved value
        }
    }
    FcPose at(float time) const {                             // begins and ends softly
        float r = std::min(1.f, total / 3), a = still(0) ? 0 : r, z = still(p.size() - 2) ? 0 : r, v = total / (total - (a + z) / 2), x = std::min(total, std::max(0.f, time)); x = x < a ? v * x * x / (2 * a) : x > total - z ? total - v * (total - x) * (total - x) / (2 * z) : v * (x - a / 2);
        size_t i = 0; while (i + 2 < t.size() && x > t[i + 1]) i++; float h = t[i + 1] - t[i], u = std::min(1.f, std::max(0.f, (x - t[i]) / h)), u2 = u * u, u3 = u2 * u; FcPose o;
        for (int k = 0; k < 7; k++) o.v[k] = (2 * u3 - 3 * u2 + 1) * p[i].v[k] + (u3 - 2 * u2 + u) * h * m[i].v[k] + (3 * u2 - 2 * u3) * p[i + 1].v[k] + (u3 - u2) * h * m[i + 1].v[k]; return o;
    }
};
static FcPose fcNow() { return {{fcAt[0], fcAt[1], fcAt[2], fcYaw, fcPitch, fcRoll, fcFovNow}, fcCur}; }
static bool fcSameAs(const FcPose &a, const FcPose &b) { for (int k = 0; k < 7; k++) { float d = a.v[k] - b.v[k]; if (k == 3) d -= 65536 * std::floor(d / 65536 + .5f); if (std::fabs(d) > (k < 3 ? 5 : k < 6 ? 91 : .5f)) return false; } return true; }      // within 5 cm, half a degree
static void fcTake(const FcPose &p) { for (int i = 0; i < 3; i++) { fcAt[i] = p.v[i]; fcVel[i] = 0; } fcYaw = p.v[3]; fcPitch = p.v[4]; fcRoll = p.v[5]; fcFovNow = fcFovWant = p.v[6]; fcYawV = fcPitchV = fcRollV = 0; }
// ---- shots: nine sets of keyframes for every map, kept in conviction_uncut_shots.txt, so they are there again after a checkpoint or a restart
static std::map<std::string, std::vector<FcPose>> fcShots; static std::string fcMap, fcPathMap; static volatile int fcShot = 1, fcAskShot = 1; static volatile u32 fcChanged = 0;      // fcShots is under g_lock, its keys are "map number"
static std::string fcShotKey(int n) { return fcMap + " " + std::to_string(n); }
static std::string fcMapName() {                              // the outermost object around the level is its map file
    u32 o = fcLevel; for (int i = 0; i < 8 && o; i++) { u32 up = rd32(o + 0x18); if (up < 0x10000 || !readable(up, 0x28)) break; o = up; } std::string n = o ? nameOf(rd32(o + 0x20)) : "", out;
    for (char c : n) if (isalnum((unsigned char)c) || c == '_' || c == '-' || c == '.') out += c; return out.empty() ? "ANY" : out.substr(0, 60);
}
static int fcShotSize(int n) { EnterCriticalSection(&g_lock); auto i = fcShots.find(fcShotKey(n)); int k = i == fcShots.end() ? 0 : (int)i->second.size(); LeaveCriticalSection(&g_lock); return k; }
static void fcShotsRead() {
    static const std::string path = g_dir + "conviction_uncut_shots.txt"; FILE *f = fopen(path.c_str(), "r"); if (!f) return; char line[400]; int n = 0; EnterCriticalSection(&g_lock); fcShots.clear();
    while (fgets(line, sizeof line, f)) {
        char map[64]; int shot; float at, v[7]; if (line[0] == '#' || sscanf(line, "%63s %d %f %f %f %f %f %f %f %f", map, &shot, &at, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6) != 10) continue; bool good = shot > 0 && shot < 10 && at >= 0 && at <= 600; for (float x : v) if (!(std::fabs(x) < 1e7f)) good = false; if (!good) continue;
        FcPose p; for (int k = 0; k < 7; k++) p.v[k] = k > 2 && k < 6 ? v[k] * (65536 / 360.f) : v[k]; p.v[4] = std::min(16000.f, std::max(-16000.f, p.v[4])); p.v[5] = std::min(16384.f, std::max(-16384.f, p.v[5])); p.v[6] = std::min(130.f, std::max(5.f, p.v[6])); p.at = (int)(at * 10 + .5f);
        auto &all = fcShots[std::string(map) + " " + std::to_string(shot)]; size_t i = 0; while (i < all.size() && all[i].at < p.at) i++; if (all.size() < 200 && !(i < all.size() && all[i].at == p.at)) { all.insert(all.begin() + i, p); n++; }
    }
    LeaveCriticalSection(&g_lock); fclose(f); note("free camera: %d keyframes read from the shots file", n);
}
static void fcShotsWrite() {                                  // a new file first, then in place of the old one
    std::string out = "# Uncut: camera shots. Map, shot 1 to 9, time in seconds, place x y z, direction, up / down, tilt (degrees), field of view\n"; char line[300]; EnterCriticalSection(&g_lock);
    for (auto &s : fcShots) for (auto &p : s.second) { snprintf(line, sizeof line, "%s %.1f %.3f %.3f %.3f %.4f %.4f %.4f %.3f\n", s.first.c_str(), p.at / 10., p.v[0], p.v[1], p.v[2], p.v[3] * (360 / 65536.), p.v[4] * (360 / 65536.), p.v[5] * (360 / 65536.), p.v[6]); out += line; }
    LeaveCriticalSection(&g_lock); std::string path = g_dir + "conviction_uncut_shots.txt", fresh = path + ".new"; FILE *f = fopen(fresh.c_str(), "wb"); bool ok = f && fwrite(out.data(), 1, out.size(), f) == out.size(); if (f && fclose(f)) ok = false;
    if (!ok || !MoveFileExA(fresh.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) { note("free camera: the shots could NOT be saved"); tell("SHOTS COULD NOT BE SAVED"); }
}
enum { FC_SAVE = 1, FC_DROP, FC_CLEAR, FC_PLAY, FC_LEVEL, FC_PREV, FC_NEXT, FC_SHOT, FC_COPY, FC_UNDO, FC_FIRST };
struct FcOld { int shot, cur; std::vector<FcPose> path; }; static std::vector<FcOld> fcOld; static volatile int fcOlds = 0, fcVersion = 1;      // what the keyframes were before each change; fcVersion: the way has changed
// ---- looking at someone, riding along with him, the shake of a hand and the quick zoom
static volatile u32 fcMan = 0; static volatile bool fcRide = false, fcAimNew = false, fcAimSnap = false, fcPunch = false; static volatile int fcShake = 0; static float fcAimYaw, fcAimPitch, fcOffYaw = 0, fcOffPitch = 0, fcPunchNow = 0; static double fcClock = 0;
static float fcTurn(float d) { return d - 65536 * std::floor(d / 65536 + .5f); }      // the short way round
static bool fcSpot(u32 o, float *p, float &yaw) {             // where someone's chest is and which way he faces; a limp one is where his body lies
    u32 v = o ? rd32(o) : 0; if (v != GUARD_VT && v != SAM_VT) return false; for (int i = 0; i < 3; i++) p[i] = rdf(o + 0x94 + i * 4); p[2] += 35; yaw = (float)(rd32(o + 0xA4) & 0xFFFF);
    if (v == GUARD_VT && guardDown(o)) { V3 sum = {0, 0, 0}; int n = 0; for (u32 b : bodyParts(o)) { V3 c = rdv(b + P_CENTER); if (std::fabs(c.x) + std::fabs(c.y) + std::fabs(c.z) < 1e5f) { sum.x += c.x; sum.y += c.y; sum.z += c.z; n++; } } if (n) { p[0] = sum.x / n * 100; p[1] = sum.y / n * 100; p[2] = sum.z / n * 100; } }
    for (int i = 0; i < 3; i++) if (!(std::fabs(p[i]) < 1e7f)) return false; return true;
}
static void fcFollow(float dt, float turned, float tilted) {  // turned, tilted = what the mouse did in this picture: moves him out of the middle
    static float at[3], face = 0; static u32 on = 0; float p[3], yaw;
    if (!fcRide || fcPlaying) on = 0;
    else { u32 o = fcMan ? (u32)fcMan : fcSam; if (!fcSpot(o, p, yaw)) on = 0; else if (on != o) { on = o; memcpy(at, p, sizeof at); face = yaw; } else {
        float k = 1 - std::exp(-dt / .1f), d = fcTurn(yaw - face) * (1 - std::exp(-dt / .4f)), a = d * (6.2831853f / 65536), x = fcAt[0] - at[0], y = fcAt[1] - at[1], z = fcAt[2] - at[2]; for (int i = 0; i < 3; i++) at[i] += (p[i] - at[i]) * k; face += d;
        fcAt[0] = at[0] + x * std::cos(a) - y * std::sin(a); fcAt[1] = at[1] + x * std::sin(a) + y * std::cos(a); fcAt[2] = at[2] + z; fcYaw = std::fmod(fcYaw + d, 65536.f); fcAimYaw += d; } }
    u32 man = fcMan; if (!man) return; if (!fcSpot(man, p, yaw)) { fcMan = 0; note("free camera: he is gone, looks at nobody"); return; }
    if (fcAimNew) { fcAimNew = false; fcAimYaw = fcYaw; fcAimPitch = fcPitch; fcOffYaw = fcOffPitch = 0; } else { float most = fcFovNow > 1 ? fcFovNow * 80 : 6000; fcOffYaw = std::min(most, std::max(-most, fcOffYaw + turned)); fcOffPitch = std::min(most * .6f, std::max(-most * .6f, fcOffPitch + tilted)); }
    float x = p[0] - fcAt[0], y = p[1] - fcAt[1], z = p[2] - fcAt[2], flat = std::sqrt(x * x + y * y); if (flat > 15) { const float K = 65536 / 6.2831853f; float k = fcAimSnap ? 1 : 1 - std::exp(-dt / .15f); fcAimYaw = std::fmod(fcAimYaw + fcTurn(std::atan2(y, x) * K - fcAimYaw) * k, 65536.f); fcAimPitch += (std::atan2(z, flat) * K - fcAimPitch) * k; }      // right above him the direction means nothing
    fcAimSnap = false; fcYaw = fcAimYaw + fcOffYaw; fcPitch = std::min(16000.f, std::max(-16000.f, fcAimPitch + fcOffPitch));
}
// what goes to the game on top of the camera's own place: never saved in a keyframe
static void fcOnTop(float dt, float *place, float *turn, float &fov) {
    fcClock += dt; fcPunchNow += ((fcPunch ? 1.f : 0.f) - fcPunchNow) * (1 - std::exp(-dt / (fcPunch ? .045f : .16f))); if (!fcPunch && fcPunchNow < .001f) fcPunchNow = 0; fov = fcFovNow / (1 + (cfg.impactZoom - 1) * fcPunchNow);
    static const float HOW[4] = {0, .22f, .55f, 1.2f}; static float now = 0; float want = HOW[fcShake & 3]; now += (want - now) * (1 - std::exp(-dt / .3f)); if (!want && now < .002f) now = 0; for (int i = 0; i < 3; i++) { place[i] = fcAt[i]; turn[i] = 0; } if (now <= 0) return;
    auto wave = [&](double seed) { double t = fcClock; return (float)(std::sin(t * 4.1 + seed) * .5 + std::sin(t * 7.3 + seed * 2.7) * .3 + std::sin(t * 1.7 + seed * 5.1) * .6 + std::sin(t * 13.7 + seed * 1.3) * .1); };
    float size = now * 182.04f * std::min(1.f, std::max(.25f, fov / 90)); turn[0] = wave(1) * size; turn[1] = wave(12) * size; turn[2] = wave(27) * size * .5f; for (int i = 0; i < 3; i++) place[i] += wave(40 + i * 9) * now * 1.2f;
}
// ---- the way through the level: dots, close together where the camera is slow, a bigger one for every keyframe
struct FcDot { float p[3]; int kind; }; static std::vector<FcDot> fcDots; static float fcEye[7]; static volatile bool fcSee = false;      // both under g_lock; kind 1 = keyframe, 2 = the one at this time
static void fcDotsNow(const float *place, const float *turn, float fov) {      // the game's thread
    static int made = 0, cur = -1; bool see = camHolds && !fcPlaying && !hudOff && cfg.hud && !g_split && fcPath.size() > 1; std::vector<FcDot> d; bool fresh = see && (made != fcVersion || cur != fcCur);
    if (fresh) { made = fcVersion; cur = fcCur; FcWay w(fcPath); int n = std::min(600, std::max(20, (int)(w.total * 12))); for (int i = 0; i <= n; i++) { FcPose p = w.at(w.total * i / n); if (d.empty() || std::fabs(p.v[0] - d.back().p[0]) + std::fabs(p.v[1] - d.back().p[1]) + std::fabs(p.v[2] - d.back().p[2]) > 1) d.push_back({{p.v[0], p.v[1], p.v[2]}, 0}); } for (auto &k : fcPath) d.push_back({{k.v[0], k.v[1], k.v[2]}, k.at == fcCur ? 2 : 1}); }
    EnterCriticalSection(&g_lock); if (fresh) fcDots.swap(d); for (int i = 0; i < 3; i++) { fcEye[i] = place[i]; } fcEye[3] = fcYaw + turn[1]; fcEye[4] = fcPitch + turn[0]; fcEye[5] = fcRoll + turn[2]; fcEye[6] = fov; fcSee = see; LeaveCriticalSection(&g_lock);
}
static bool fcProject(const float *e, const float *p, float w, float h, float &x, float &y, float &far_) {      // e = place, direction, up / down, tilt, field of view from left to right
    const float K = 6.2831853f / 65536; float cy = std::cos(e[3] * K), sy = std::sin(e[3] * K), cp = std::cos(e[4] * K), sp = std::sin(e[4] * K), cr = std::cos(e[5] * K), sr = std::sin(e[5] * K), a = p[0] - e[0], b = p[1] - e[1], c = p[2] - e[2];
    far_ = a * cp * cy + b * cp * sy + c * sp; if (far_ < 5) return false; float r = -a * sy + b * cy, u = -a * sp * cy - b * sp * sy + c * cp, k = w / 2 / std::tan(e[6] * (3.14159265f / 360)) / far_; x = w / 2 + (r * cr - u * sr) * k; y = h / 2 - (u * cr + r * sr) * k; return x > -50 && y > -50 && x < w + 50 && y < h + 50;
}
static int fcTriangles(float w, float h, std::vector<Vtx> &out) {      // how many dots can be seen
    std::vector<FcDot> dots; float e[7]; EnterCriticalSection(&g_lock); bool see = fcSee && fcOn; if (see) { dots = fcDots; memcpy(e, fcEye, sizeof e); } LeaveCriticalSection(&g_lock); if (!see || !(e[6] > 1 && e[6] < 170)) return 0; int n = 0;
    for (auto &d : dots) {
        float x, y, f; if (!fcProject(e, d.p, w, h, x, y, f)) continue; n++; float s = std::min(d.kind ? 7.f : 3.5f, std::max(d.kind ? 3.5f : 1.2f, (d.kind ? 900 : 450) / f)) * h / 720; DWORD c = d.kind == 2 ? 0xFFFFFFFF : (d.kind ? 0xF0000000 : 0xA0000000) | (cfg.camColor & 0xFFFFFF);
        Vtx q[4] = {{x, y - s, 0, 1, c, 0, 0}, {x + s, y, 0, 1, c, 0, 0}, {x, y + s, 0, 1, c, 0, 0}, {x - s, y, 0, 1, c, 0, 0}}; for (int i : {0, 1, 2, 0, 2, 3}) out.push_back(q[i]);
    }
    return n;
}
static void fcDraw(IDirect3DDevice9 *dev, IDirect3DSurface9 *bb) {
    if (!fcSee || !fcOn) return; D3DSURFACE_DESC d; if (FAILED(bb->GetDesc(&d))) return; std::vector<Vtx> t; if (!fcTriangles((float)d.Width, (float)d.Height, t)) return;
    static IDirect3DTexture9 *white = NULL; static IDirect3DDevice9 *of = NULL; if (!white || of != dev) {
        white = NULL; if (FAILED(dev->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &white, NULL)) && FAILED(dev->CreateTexture(1, 1, 1, D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &white, NULL))) { white = NULL; return; }
        D3DLOCKED_RECT r; if (FAILED(white->LockRect(0, &r, NULL, 0))) { white->Release(); white = NULL; return; } *(DWORD *)r.pBits = 0xFFFFFFFF; white->UnlockRect(0); of = dev; note("free camera: the way is drawn, %d corners", (int)t.size()); }
    g_drawing = true; g_inDraw = true; drawQuad(dev, bb, white, 0, 0, 1, 1, 255, t.data(), (int)t.size() / 3); g_inDraw = false;
}
static void fcCount1() { int on = 0; for (size_t i = 0; i < fcPath.size(); i++) if (fcPath[i].at == fcCur) on = (int)i + 1; fcOnKey = on; fcLong = fcPath.empty() ? 0 : fcPath.back().at - fcPath[0].at; fcCount = (int)fcPath.size(); }
static void fcKeep() { EnterCriticalSection(&g_lock); if (fcPath.empty()) fcShots.erase(fcShotKey(fcShot)); else fcShots[fcShotKey(fcShot)] = fcPath; LeaveCriticalSection(&g_lock); fcChanged = ticks() | 1; }
static void fcOpen(int n) { fcShot = n; EnterCriticalSection(&g_lock); auto i = fcShots.find(fcShotKey(n)); if (i == fcShots.end()) fcPath.clear(); else fcPath = i->second; LeaveCriticalSection(&g_lock); fcCur = fcPath.empty() ? 0 : fcPath[0].at; fcCount1(); fcVersion = fcVersion + 1; note("free camera: shot %d on %s, %d keyframes", n, fcMap.c_str(), fcCount); }
static void fcDo(int ask) {                                   // the game's thread
    size_t i = 0; while (i < fcPath.size() && fcPath[i].at < fcCur) i++; const bool on = i < fcPath.size() && fcPath[i].at == fcCur;      // i = the keyframe at this time, or the first one after it
    if (ask == FC_UNDO) { if (fcOld.empty()) return; FcOld o = fcOld.back(); fcOld.pop_back(); fcOlds = (int)fcOld.size(); fcShot = o.shot; fcPath = o.path; fcCur = o.cur; fcVersion = fcVersion + 1; fcCount1(); fcKeep(); note("free camera: undone, shot %d has %d keyframes", fcShot, fcCount); return; }
    if (ask == FC_SAVE || (ask == FC_DROP && on) || (ask == FC_CLEAR && !fcPath.empty()) || ask == FC_COPY) { FcOld o = {fcShot, fcCur, fcPath}; if (ask == FC_COPY) { o.shot = fcAskShot; o.path.clear(); } fcOld.push_back(o); if (fcOld.size() > 50) fcOld.erase(fcOld.begin()); fcOlds = (int)fcOld.size(); fcVersion = fcVersion + 1; }
    if (ask == FC_FIRST && !fcPath.empty()) { fcCur = fcPath[0].at; fcTake(fcPath[0]); } if (ask == FC_FIRST || ask == FC_PREV || ask == FC_NEXT || ask == FC_PLAY) fcAimSnap = true;
    if (ask == FC_SAVE && (on || fcPath.size() < 200)) {
        FcPose p = fcNow(); size_t after = on ? i + 1 : i; if (i && fcSameAs(p, fcPath[i - 1])) memcpy(p.v, fcPath[i - 1].v, sizeof p.v); else if (after < fcPath.size() && fcSameAs(p, fcPath[after])) memcpy(p.v, fcPath[after].v, sizeof p.v);      // the same view as its neighbour: exactly the same, so the camera stands still between them
        if (on) fcPath[i] = p; else fcPath.insert(fcPath.begin() + i, p); note("free camera: keyframe %d %s at %.1f s", (int)i + 1, on ? "replaced" : "set", p.at / 10.);
    }
    if (ask == FC_DROP && on) fcPath.erase(fcPath.begin() + i); if (ask == FC_CLEAR) fcPath.clear();
    if (ask == FC_PREV && i) { i--; fcCur = fcPath[i].at; fcTake(fcPath[i]); } if (ask == FC_NEXT && i + on < fcPath.size()) { i += on; fcCur = fcPath[i].at; fcTake(fcPath[i]); }
    if (ask == FC_PLAY) { fcPlaying = !fcPlaying && fcPath.size() > 1; if (fcPlaying) { fcTime = 0; note("free camera: plays %d keyframes, %.1f s", (int)fcPath.size(), (fcPath.back().at - fcPath[0].at) / 10.); } } if (ask == FC_LEVEL) { fcRoll = fcRollV = fcOffYaw = fcOffPitch = 0; fcFovWant = fcFovWas; } if (ask == FC_COPY) { fcShot = fcAskShot; note("free camera: copied to shot %d", fcShot); } if (ask == FC_SHOT) fcOpen(fcAskShot); else fcCount1(); if (ask == FC_SAVE || ask == FC_DROP || ask == FC_CLEAR || ask == FC_COPY) fcKeep();
}

// ---- one picture: where the camera goes. Units: 100 = 1 metre, 65536 = a full turn, tilt up is positive. dt in seconds
static void fcStep(float dt, float mx, float my) {
    const float K = 65536 / 6.2831853f; float soft = 1 - std::exp(-dt / .12f), look = 1 - std::exp(-dt / .04f);
    float zoomed = std::min(1.f, fcFovNow / std::max(20.f, fcFovWas)), yawV = zoomed * mx * 14 * cfg.lookSpeed / std::max(dt, .001f) + fcMove.turn * zoomed * 22000 * cfg.lookSpeed, pitchV = -zoomed * my * 14 * cfg.lookSpeed / std::max(dt, .001f) + fcMove.tilt * zoomed * 16000 * cfg.lookSpeed;
    fcYawV += (yawV - fcYawV) * look; fcPitchV += (pitchV - fcPitchV) * look; fcYaw = std::fmod(fcYaw + fcYawV * dt, 65536.f); fcPitch = std::min(16000.f, std::max(-16000.f, fcPitch + fcPitchV * dt));
    fcRollV += (fcMove.roll * 5500 - fcRollV) * soft; fcRoll = std::min(16384.f, std::max(-16384.f, fcRoll + fcRollV * dt)); fcFovWant = std::min(130.f, std::max(5.f, fcFovWant * std::exp(-fcMove.zoom * dt * .6f))); fcFovNow += (fcFovWant - fcFovNow) * soft;
    float y = fcYaw / K, p = fcPitch / K, v = cfg.camSpeed * 100 * fcMove.speed, a = fcMove.ahead * v, s = fcMove.side * v, u = fcMove.up * v;
    float want[3] = {a * std::cos(p) * std::cos(y) - s * std::sin(y), a * std::cos(p) * std::sin(y) + s * std::cos(y), a * std::sin(p) + u};
    for (int i = 0; i < 3; i++) { fcVel[i] += (want[i] - fcVel[i]) * soft; fcAt[i] += fcVel[i] * dt; }
}
// ---- the HUD, hidden or shown with SHIFT + F2 (hudOff): what the game's HideHUD command does (008AA550): its event 42 = eMenuEvent_ChangeHud (on / off, 6 = eHudMode_Cinematic)
static const u32 FC_HIDE = 0x8AA550; static volatile bool fcHidden = false; static volatile u32 fcHudAt = 0;
static void fcHudNow(bool hide) {
    static int code = 0; static u32 fn = 0; static const unsigned char want[17] = {0x56, 0x8B, 0xF1, 0x8B, 0x46, 0x38, 0x6A, 0, 0x6A, 6, 0x83, 0xE0, 1, 0x50, 0x6A, 0x42, 0xE8}; unsigned char have[21];
    if (!code) { code = grab(FC_HIDE, have, 21) && !memcmp(have, want, 17) ? 1 : -1; if (code > 0) { memcpy(&fn, have + 17, 4); fn += FC_HIDE + 21; } note("free camera: the game's HUD command %s", code > 0 ? "found" : "looks DIFFERENT, the HUD stays"); }
    fcHidden = hide; if (code > 0) { ((int(__cdecl *)(int, int, int, int))(uintptr_t)fn)(0x42, hide, 6, 0); note("free camera: HUD %s", hide ? "hidden" : "back"); }
}
static void fcHudStep(bool late) {                            // with the HUD's own update if that still runs, else with the picture
    bool want = hudOff; if (want == fcHidden) { fcHudAt = 0; return; } if (!fcHudAt) fcHudAt = GetTickCount() | 1; u32 t = GetTickCount() - fcHudAt; if (t < 30u || (late && t < 300)) return; fcHudAt = 0; fcHudNow(want);
}
static void fcFrame() { fcHudStep(false); }
static void swBefore(u32 cam); static void swAfter(u32 cam);      // sides.h
typedef void(__fastcall *FcExec)(u32 self, void *edx, void *frame, void *result); static FcExec oFcUpdate = NULL; static u32 fcSlot = 0;
static void __fastcall hkFcUpdate(u32 self, void *edx, void *frame, void *result) {      // the game's thread, once per picture and player
    swBefore(self); oFcUpdate(self, edx, frame, result); swAfter(self); if (hudOff != fcHidden) fcHudStep(true); if (!fcOn || self != fcCam) return; const u32 fov = fcBits[2] ? fcCtl + fcFov.off : 0;
    static LARGE_INTEGER was; LARGE_INTEGER now, f; QueryPerformanceCounter(&now); QueryPerformanceFrequency(&f); float dt = std::min(.1f, (float)((double)(now.QuadPart - was.QuadPart) / f.QuadPart)); was = now; float x = 0, y = 0, wheel = 0; fcMouseMoved(x, y, wheel);
    if (!fcSet) {      // begin where the game's camera is
        for (int i = 0; i < 3; i++) { fcAt[i] = rdf(self + fcLoc.off + i * 4); fcVel[i] = 0; } fcPitch = (float)(short)rd32(self + fcRot.off); fcYaw = (float)(rd32(self + fcRot.off + 4) & 0xFFFF); fcYawV = fcPitchV = fcRoll = fcRollV = 0; fcMouseMost = 0; fcPictures = 0; fcPlaying = false; fcAsk = 0;
        fcFovWas = fov ? rdf(fov) : 0; if (!(fcFovWas > 1 && fcFovWas < 170)) fcFovWas = 0; fcFovNow = fcFovWant = fcFovWas; if (fcPathMap != fcMap) { fcPathMap = fcMap; fcOld.clear(); fcOlds = 0; fcOpen(fcShot); } note("free camera: field of view %.1f at +%X", fov ? rdf(fov) : 0.f, fcFov.off); fcSet = true;
    } else {
        if (int a = fcAsk) { fcAsk = 0; fcDo(a); } float turned = 0, tilted = 0;
        if (fcPlaying) { FcWay way(fcPath); fcTime += dt; fcTake(way.at((float)fcTime)); fcCur = fcPath[0].at + (int)(std::min((float)fcTime, way.total) * 10 + .01f); fcCount1(); if (fcTime >= way.total) { fcPlaying = false; fcYaw = std::fmod(fcYaw, 65536.f); } }
        else { fcFovWant *= std::exp(-wheel * .08f); float a = fcYaw, b = fcPitch; fcStep(dt, x, y); turned = fcTurn(fcYaw - a); tilted = fcPitch - b; fcCount1(); }
        fcFollow(dt, turned, tilted);
    }
    float place[3], turn[3], zoom; fcOnTop(dt, place, turn, zoom); fcDotsNow(place, turn, zoom);
    for (int i = 0; i < 3; i++) wrf(self + fcLoc.off + i * 4, place[i]); wr32(self + fcRot.off, (u32)((int)(fcPitch + turn[0]) & 0xFFFF)); wr32(self + fcRot.off + 4, (u32)((int)(fcYaw + turn[1]) & 0xFFFF)); wr32(self + fcRot.off + 8, (u32)((int)(fcRoll + turn[2]) & 0xFFFF));
    if (fcFovWas) wrf(fov, zoom); fcPictures = fcPictures + 1;
}

// ---- finding all that, once, off the game's thread
static const char *const FC_FUNCS[5] = {"Setup", "Update", "ReloadSettings", "ApplyDebugProfile", "NotifyAudio"};      // numbers 1000 to 1004, only together are they sure to be the right ones
static void fcFind() {
    u32 fn[5] = {}; for (int i = 0; i < 5; i++) { u32 ix = nameIndex(FC_FUNCS[i]); if (ix) for (u32 a : scanValue(ix)) { u32 o = a - 0x20; if (className(o) == "Function" && nameOf(peek(peek(o + 0x18) + 0x20)) == "ECamera") { fn[i] = o; break; } } }
    note("free camera: functions %08X %08X %08X %08X %08X", fn[0], fn[1], fn[2], fn[3], fn[4]); for (u32 f : fn) if (!f) return;
    for (u32 off = 0x28; off < 0x120 && !fcSlot; off += 4) {
        u32 p[5]; bool ok = true; for (int i = 0; i < 5; i++) { p[i] = peek(fn[i] + off); ok &= p[i] >= 0x401000 && p[i] < 0xF29000; } if (!ok || p[0] == p[1]) continue;
        for (u32 a = 0x1265000; a < 0x14A8000 && !fcSlot; a += 4) { if (!(a & 0xFFF) && !readable(a, 0x1000)) { a += 0xFFC; continue; } if (*(volatile u32 *)(uintptr_t)a != p[0]) continue; u32 t[5]; if (grab(a, t, 20) && !memcmp(t, p, 20)) fcSlot = a + 4; }
        note("free camera: code at +%X: %08X %08X, table place %08X", off, p[0], p[1], fcSlot);
    }
}
// The game's own slow motion: only notes its code (the level command SlowMotion and the cheat menu's "Game speed"), so that it can be used in the next version.
static void fcSlowNotes() {
#ifdef WRITE_LOG
    std::vector<std::pair<u32, u32>> todo = {{0x4D6354, 0x90}, {0x4D63DB, 0x100}, {0x723A37, 0x40}, {0x7D3476, 0x40}}; std::vector<unsigned char> b(0x10100); int found = 0;
    for (u32 a = 0x401000; a < 0xF28000; a += 0x10000) { u32 n = std::min(0x10003u, 0xF28000 - a); if (!grab(a, b.data(), n)) continue; for (u32 i = 0; i + 4 <= n; i++) if (b[i] == 0x3C && b[i + 1] == 0xD4 && b[i + 2] == 0x40 && b[i + 3] == 1 && found < 4) { found++; note("slow motion: the speed command is used at %08X", a + i); todo.push_back({a + i - 0x20, 0x120}); } }
    std::set<u32> seen; size_t first = todo.size(), second = 0;
    for (size_t k = 0; k < todo.size() && k < 48; k++) {
        if (k == first) second = todo.size(); u32 a = todo[k].first, n = todo[k].second; unsigned char c[0x120]; if (!grab(a, c, n)) continue; for (u32 i = 0; i < n; i += 32) { char h[100]; int o = 0; for (u32 j = i; j < i + 32 && j < n; j++) o += snprintf(h + o, sizeof h - o, "%02X ", c[j]); note("CODE %08X %s", a + i, h); }
        if (!second || k < second) for (u32 i = 0; i + 5 <= n; i++) if (c[i] == 0xE8) { int d; memcpy(&d, c + i + 1, 4); u32 t = a + i + 5 + d; if (t >= 0x401000 && t < 0xF28000 && seen.insert(t).second) todo.push_back({t, 0xC0}); }
    }
    for (const char *cls : {"LevelInfo", "EchelonLevelInfo", "ESEQJobSlowMotion", "GameEngine", "GameInfo"}) for (auto &p : w_props[cls]) { std::string n = lower(p.name); if (n.find("time") != std::string::npos || n.find("slow") != std::string::npos || n.find("speed") != std::string::npos || n.find("realdt") != std::string::npos) note("slow motion: %s.%s +%X %X %c", cls, p.name.c_str(), p.off, p.mask, p.type); }
#endif
}
static volatile int fcState = 0;                              // 0 = not looked yet, 1 = ready, -1 = this game is different
static void fcReady() {                                       // propsThread, after the settings of all classes are known
    bool a = fcProp("Actor", "Location", fcLoc), b = fcProp("Actor", "Rotation", fcRot); fcBits[0] = fcProp("PlayerController", "bStopInput", fcStop); fcBits[1] = fcProp("LevelInfo", "Pauser", fcPause); fcBits[2] = fcProp("Controller", "FovAngle", fcFov);
    note("free camera: place +%X, direction +%X, stop %+d +%X %X, pauser %+d +%X, field of view %+d +%X", fcLoc.off, fcRot.off, fcBits[0], fcStop.off, fcStop.mask, fcBits[1], fcPause.off, fcBits[2], fcFov.off);
    if (a && b) fcFind(); if (!fcSlot) { fcState = -1; note("free camera: NOT possible"); return; }
    oFcUpdate = (FcExec)(uintptr_t)peek(fcSlot); wr32(fcSlot, (u32)(uintptr_t)hkFcUpdate); fcState = peek(fcSlot) == (u32)(uintptr_t)hkFcUpdate ? 1 : -1; camFrame = fcFrame; drawMore = fcDraw; fcSlowNotes(); note("free camera: %s", fcState > 0 ? "ready" : "the table could not be changed");
}

// ---- on, off, and what goes with it (main loop)
static bool fcThere() { return samValid() && sam == fcSam && w_object(fcSam, "Controller") == fcCtl; }
static void fcSetWorld(int how) {
    bool there = fcThere(); if (fcPausedAt) { if (there && rd32(fcPausedAt) == fcWho) wr32(fcPausedAt, 0); fcPausedAt = 0; } fcWorld = 0; if (!there || !fcLevel) return;
    if (how && fcBits[1] && fcWho && !rd32(fcLevel + fcPause.off)) { fcPausedAt = fcLevel + fcPause.off; wr32(fcPausedAt, fcWho); fcWorld = 1; }
}
static bool fcTakeHid = false;                               // a take has hidden the HUD
static void fcStopAll(const char *why) {
    if (fcTakeHid) { fcTakeHid = false; hudOff = false; } fcMan = 0; fcRide = fcPunch = fcSee = false;
    note("free camera off (%s): %ld pictures, fastest mouse %.0f, %d positions, stop bit %s", why, (long)fcPictures, fcMouseMost, fcCount, fcStopBit.at ? rd32(fcStopBit.at) & fcStopBit.mask ? "kept" : "CLEARED by the game" : "not set");
    fcSetWorld(0); bool there = fcThere(); fcOn = camFree = camHolds = false; fcPlaying = false; Sleep(30); fcStopBit.off(there); if (there && fcSet && fcFovWas && fcBits[2]) wrf(fcCtl + fcFov.off, fcFovWas); fcMove.ahead = fcMove.side = fcMove.up = fcMove.turn = fcMove.tilt = fcMove.roll = fcMove.zoom = 0; fcMouseClose();
}
static bool fcStart() {
    if (fcState != 1 || !samValid()) return false; u32 c = w_object(sam, "Controller"), cam = c ? w_object(c, "m_camera") : 0; if (!cam || className(cam) != "ECamera" || !readable(cam + fcLoc.off, 12)) { note("free camera: no camera (controls %08X, camera %08X)", c, cam); return false; }
    fcMouseOpen(); fcSam = sam; fcCtl = c; fcCam = cam; fcLevel = w_object(sam, "Level"); fcWho = w_object(c, "PlayerReplicationInfo"); if (!fcWho) fcWho = c; fcSet = false; fcMan = 0; fcRide = fcPunch = false; fcPunchNow = 0; static bool readOnce = false; if (!readOnce) { readOnce = true; fcShotsRead(); } fcMap = fcMapName(); fcOn = camFree = camHolds = true; if (fcBits[0]) fcStopBit.on(c, fcStop);
    note("free camera on: controls %08X, camera %08X, level %08X, pauses as %08X, Sam in %s", c, cam, fcLevel, fcWho, samState().c_str()); return true;
}
// The camera stays where it is (or goes on with its flight) and the player moves Sam again; the same key takes the camera back.
static void fcLend(bool toSam) {
    if (toSam) { fcSetWorld(0); fcMove.ahead = fcMove.side = fcMove.up = fcMove.turn = fcMove.tilt = fcMove.roll = fcMove.zoom = 0; camHolds = false; fcStopBit.off(fcThere()); fcMouseClose(); }
    else { if (fcTakeHid) { fcTakeHid = false; hudOff = false; } fcMouseOpen(); camHolds = true; if (fcBits[0]) fcStopBit.on(fcCtl, fcStop); }
    note("free camera: %s", toSam ? "Sam moves, the camera stays" : "the camera moves again");
}
static float fcStick(int v) { return abs(v) < 6000 ? 0 : (v - (v > 0 ? 6000 : -6000)) / 26768.f; }
static void fcPrompts(const std::string &t) { EnterCriticalSection(&g_lock); snprintf(g_camText, sizeof g_camText, "%s", t.c_str()); LeaveCriticalSection(&g_lock); }
static std::string fcManName() { u32 m = fcMan; return !m ? "NOBODY" : m == sam ? (g_split ? "PLAYER 1" : "SAM") : m == g_secondSam ? "PLAYER 2" : "GUARD"; }
static u32 fcAimed() {                                        // who is nearest to the middle of the picture, else Sam
    const float K = 6.2831853f / 65536; float yaw = fcYaw * K, pitch = fcPitch * K, best = std::cos(.45f), e[3] = {fcAt[0], fcAt[1], fcAt[2]}; u32 man = sam; std::vector<u32> all = guards; all.push_back(sam); if (g_split && g_secondSam) all.push_back((u32)g_secondSam);
    for (u32 o : all) { if (rd32(o) == GUARD_VT && !(rd32(o + 0x680) & HERE_BIT)) continue; float p[3], face; if (!fcSpot(o, p, face)) continue; float x = p[0] - e[0], y = p[1] - e[1], z = p[2] - e[2], d = std::sqrt(x * x + y * y + z * z); if (d < 20 || d > 5000) continue; float c = (x * std::cos(pitch) * std::cos(yaw) + y * std::cos(pitch) * std::sin(yaw) + z * std::sin(pitch)) / d; if (c > best) { best = c; man = o; } }
    return man;
}
static const char *const SHAKES[4] = {"OFF", "LIGHT", "MEDIUM", "STRONG"}, *const FC_PAGES[5] = {"KEYFRAMES", "SHOTS", "ZOOM AND TILT", "FOLLOW AND SHAKE", "GAME"}; static int fcPage = 0;      // which group of prompts shows; every key works in every group
static std::string fcLines(int page) {                        // one group of the camera's keys and values, in the game's own prompts; -1 = all of them (tests)
    const bool pad = usingPad; const int on = fcOnKey, n = fcCount; std::string out; auto two = [&](const char *key, const char *button) { return std::string(pad ? button : key); };
    auto secs = [](int t) { char b[24]; snprintf(b, sizeof b, "%d.%d S", t / 10, t % 10); return std::string(b); }; auto add = [&](const std::string &l) { out += (out.empty() ? "" : "\n") + l; }; auto key = [](const Bind &b) { return "[" + b.name + "] "; }; auto is = [&](int p) { return page < 0 || page == p; };
    const std::string punch = cfg.impact.key || pad ? (pad ? std::string("{LS} ") : key(cfg.impact)) + "HOLD FOR IMPACT ZOOM" : "";
    if (fcPlaying) { add(two("[L]", "{X}") + " STOP - TIME " + secs(fcCur)); if (!punch.empty()) add(punch); return out; }
    if (page >= 0) add(two("[TAB] ", "{BACK} ") + FC_PAGES[page] + " " + std::to_string(page + 1) + " / 5");
    if (is(0)) {
        add("[,] TIME " + secs(fcCur) + " [.]"); if (n) add("[SHIFT + ,] JUMP TO KEYFRAME [SHIFT + .]");
        add(two("[K]", "{A}") + (on ? " REPLACE KEYFRAME " + std::to_string(on) + " - " + two("[BACKSPACE]", "{B}") + " REMOVE" : " SET KEYFRAME") + (fcOlds ? " - [U] UNDO" : ""));
    }
    if (is(1)) { add("[1-9] SHOT " + std::to_string(fcShot) + (n > 1 ? " - " + two("[L]", "{X}") + " PLAY " + std::to_string(n) + " KEYFRAMES - " + secs(fcLong) : n ? " - 1 KEYFRAME" : " - EMPTY")); add(two("[ENTER]", "{START}") + " START A TAKE"); }
    if (is(2)) {
        char zoom[40], turn[40]; snprintf(zoom, sizeof zoom, "FOV %.0f", (double)fcFovNow); snprintf(turn, sizeof turn, "TILT %.0f", (double)(std::fabs(fcRoll) < 91 ? 0.f : fcRoll / 182.04f));
        add(two("[-]", "{DOWN}") + " " + zoom + " " + two("[+]", "{UP}") + " - " + two("[Z]", "{LEFT}") + " " + turn + " " + two("[X]", "{RIGHT}")); add(two("[R]", "{RS}") + " RESET"); if (!punch.empty()) add(punch);
    }
    if (is(3)) { add("[T] LOOK AT: " + fcManName()); add(std::string("[G] RIDE ALONG: ") + (fcRide ? "ON" : "OFF")); add(std::string("[H] SHAKE: ") + SHAKES[fcShake & 3]); }
    if (is(4)) {
        if (cfg.freeze.key || pad) add((pad ? "{Y} " : key(cfg.freeze)) + (fcWorld ? "UNFREEZE WORLD" : "FREEZE WORLD"));
        if (cfg.camStay.key) { add(key(cfg.camStay) + "LEAVE CAMERA"); add("[SHIFT + " + cfg.camStay.name + "] HIDE HUD"); } if (cfg.freeCam.key) add(key(cfg.freeCam) + "EXIT CAMERA");
    }
    return out;
}
static void freeCam(Input &in) {      // true input in; while it is on, only the F keys reach the rest of the mod
    if (fcChanged && ticks() - fcChanged > 500 && ticks() - fcChanged < 0x80000000u) { fcChanged = 0; fcShotsWrite(); }
    static bool was = false; bool key = keyHeld(in, cfg.freeCam.key); auto say1 = [](const std::string &t) { if (!hudOff) tell(t); }; auto say2 = [&](const std::string &t) { if (!cfg.hud) say1(t); };      // HUD hidden = nothing on the screen; the prompts already show the values
    if (key && !was) { if (fcOn) { fcStopAll("key"); say1("FREE CAMERA: OFF"); } else { bool ok = fcStart(); if (!ok) tell(fcState < 0 ? "FREE CAMERA: NOT POSSIBLE" : "FREE CAMERA: NOT READY YET"); else say1(cfg.help.key ? "FREE CAMERA: ON.  [" + cfg.help.name + "] SHOWS THE KEYS" : "FREE CAMERA: ON"); } } was = key;
    if (fcOn && !fcThere()) fcStopAll("another level or checkpoint");
    static bool held[16] = {}; auto hit = [&](int i, bool now) { bool r = now && !held[i]; held[i] = now; return r; }; const unsigned b = in.buttons; const bool on = fcOn, shift = in.key[0x10];
    bool world = hit(0, keyHeld(in, cfg.freeze.key) || (b & 0x8000)), save = hit(1, in.key['K'] || (b & 0x1000)), drop = hit(2, in.key[8] || (b & 0x2000)), play = hit(3, in.key['L'] || (b & 0x4000)), level = hit(4, in.key['R'] || (b & 0x80)), later = hit(5, in.key[0xBE]), sooner = hit(6, in.key[0xBC]), lend = hit(7, keyHeld(in, cfg.camStay.key)), look = hit(8, in.key['T']), ride = hit(9, in.key['G']), shake = hit(10, in.key['H']), undo = hit(11, in.key['U']), take = hit(12, in.key[0x0D] || (b & 0x10)), group = hit(13, (in.key[9] && !shift && !in.key[0x12]) || (b & 0x20));      // SHIFT + TAB is Steam, ALT + TAB is the desktop
    fcPunch = on && in.foreground && (keyHeld(in, cfg.impact.key) || (camHolds && (b & 0x40)));
    static u32 hudSam = 0; if (hudOff && sam && sam != hudSam) { hudOff = false; note("HUD shown again: another level or checkpoint"); }
    if (lend && shift) { lend = false; if (fcState > 0 && sam) { hudOff = !hudOff; hudSam = sam; fcTakeHid = false; if (hudOff) { notice.clear(); introOn = helpOpen = false; } note("HUD wanted: %s", hudOff ? "off" : "on"); } else tell("HUD: NOT READY YET"); }
    static u32 takeAt = 0; static int said = 0; if (!on || !camHolds) takeAt = 0;      // a take: the first keyframe, 3, 2, 1, then the flight starts and the player has Sam
    if (takeAt) {
        fcMove.ahead = fcMove.side = fcMove.up = fcMove.turn = fcMove.tilt = fcMove.roll = fcMove.zoom = 0;
        u32 t = (int)(ticks() - takeAt) < 0 ? 0 : ticks() - takeAt; if (take) { takeAt = 0; if (fcTakeHid) { fcTakeHid = false; hudOff = false; } tell("TAKE CANCELLED"); note("free camera: take cancelled"); }
        else if (t >= 3000) { takeAt = 0; notice.clear(); if (fcCount > 1) fcAsk = FC_PLAY; note("free camera: take"); fcLend(true); }
        else if (t >= 2700) notice.clear(); else if (said != 3 - (int)(t / 1000)) { said = 3 - (int)(t / 1000); tell(std::to_string(said)); }
        for (int c = 0; c < 256; c++) if (c < 0x70 || c > 0x7B) in.key[c] = false; in.buttons = 0; in.lx = in.ly = in.rx = in.ry = 0; fcPrompts(""); return;
    }
    if (lend && on) { fcLend(camHolds); if (fcPlaying) notice.clear(); else say1(camHolds ? "CAMERA MOVES AGAIN" : "CAMERA STAYS, YOU MOVE"); }
    if (!on || !camHolds) { fcPrompts(""); return; }          // every key is the game's and the mod's own
    if (in.noPad) usingPad = false; else if (b || fcStick(in.lx) || fcStick(in.ly) || fcStick(in.rx) || fcStick(in.ry) || in.lt > 40 || in.rt > 40) usingPad = true; else for (int c = 8; c < 256; c++) if (in.key[c] && (c < 0x70 || c > 0x7B)) { usingPad = false; break; }
    if (group && !fcPlaying) fcPage = (fcPage + 1) % 5;
    if (world) { fcSetWorld(!fcWorld); if (fcPlaying) notice.clear(); else say2(fcWorld ? "WORLD FROZEN" : "WORLD MOVING"); note("free camera: world %d", fcWorld); }
    static int digit = 0; int now = 0, shot = 0; for (int i = 1; i < 10; i++) if (in.key['0' + i]) now = i; if (now != digit) shot = now; digit = now;
    static u32 again = 0; if (later || sooner) again = ticks() + 400; else if (!shift && (in.key[0xBE] || in.key[0xBC]) && (int)(ticks() - again) >= 0) { again = ticks() + 70; (in.key[0xBE] ? later : sooner) = true; }      // held = goes on
    if (look) { if (fcMan) fcMan = 0; else { u32 o = fcAimed(); fcAimNew = true; fcMan = o; } note("free camera: looks at %s %08X", fcManName().c_str(), (u32)fcMan); say2("LOOK AT: " + fcManName()); }
    if (ride) { fcRide = !fcRide; note("free camera: rides along %d", (int)fcRide); say2(fcRide ? "RIDE ALONG: ON" : "RIDE ALONG: OFF"); }
    if (shake) { fcShake = (fcShake + 1) & 3; say2(std::string("SHAKE: ") + SHAKES[fcShake]); }
    if (take && !fcPlaying) { fcAsk = FC_FIRST; takeAt = ticks(); if (!takeAt) takeAt = 1; said = 0; introOn = helpOpen = false; if (!hudOff) { hudOff = true; hudSam = sam; fcTakeHid = true; } note("free camera: take in 3 seconds, %d keyframes", fcCount); }
    else
    if (play) { if (!fcPlaying && fcCount < 2) say1("SET AT LEAST 2 KEYFRAMES FIRST"); else { notice.clear(); introOn = helpOpen = false; fcAsk = FC_PLAY; } }
    else if (fcPlaying) {}
    else if (shot && shot != fcShot) { if (!shift) { fcAskShot = shot; fcAsk = FC_SHOT; say2("SHOT " + std::to_string(shot)); } else if (fcShotSize(shot)) say1("SHOT " + std::to_string(shot) + " IS NOT EMPTY"); else if (fcCount) { say1("SHOT " + std::to_string(fcShot) + " COPIED TO " + std::to_string(shot)); fcAskShot = shot; fcAsk = FC_COPY; } }
    else if (save) { fcAsk = FC_SAVE; say2("KEYFRAME SET"); }
    else if (drop) { fcAsk = shift ? FC_CLEAR : FC_DROP; if (shift || fcOnKey) say2(shift ? "ALL KEYFRAMES REMOVED" : "KEYFRAME REMOVED"); }
    else if (undo) { if (fcOlds) { fcAsk = FC_UNDO; say2("UNDONE"); } else say1("NOTHING TO UNDO"); }
    else if (level) { fcAsk = FC_LEVEL; say2("TILT AND ZOOM RESET"); }
    else if (shift && (later || sooner)) fcAsk = later ? FC_NEXT : FC_PREV;      // the camera goes to that keyframe
    else if (later || sooner) { int c = fcCur; fcCur = later ? std::min(6000, c / 5 * 5 + 5) : std::max(0, (c + 4) / 5 * 5 - 5); say2("TIME " + std::to_string(fcCur / 10) + "." + std::to_string(fcCur % 10) + " S"); }      // half a second, the camera stays
    fcPrompts(cfg.hud && !hudOff ? fcLines(fcPage) : "");
    auto k = [&](int c) { return in.key[c] ? 1.f : 0.f; }; auto lim = [](float v) { return std::min(1.f, std::max(-1.f, v)); }; auto p = [&](unsigned m) { return b & m ? 1.f : 0.f; };
    fcMove.ahead = lim(k('W') - k('S') + fcStick(in.ly)); fcMove.side = lim(k('D') - k('A') + fcStick(in.lx)); fcMove.up = lim(k('E') - k('Q') + (in.rt - in.lt) / 255.f); fcMove.turn = fcStick(in.rx) + k(0x27) - k(0x25); fcMove.tilt = fcStick(in.ry) + k(0x26) - k(0x28);
    fcMove.speed = shift || (b & 0x200) ? 4 : in.key[0x11] || (b & 0x100) ? .25f : 1; const float slow = fcMove.speed < 1 ? .25f : 1; fcMove.roll = lim(k('X') - k('Z') + p(8) - p(4)) * slow; fcMove.zoom = lim(k(0xBB) - k(0xBD) + k(0x6B) - k(0x6D) + p(1) - p(2)) * slow;
    for (int c = 0; c < 256; c++) if (c < 0x70 || c > 0x7B) in.key[c] = false; in.buttons = 0; in.lx = in.ly = in.rx = in.ry = 0;
}
static std::string fcHelp() {
    auto n = [](const Bind &b) { return b.key ? "[" + b.name + "]" : std::string("-"); };
    return "FREE CAMERA\n \n[TAB]  SHOW THE NEXT GROUP OF PROMPTS\nW A S D / MOUSE  MOVE AND LOOK\n[E] / [Q]  UP / DOWN\n[SHIFT] / [CTRL]  FASTER / SLOWER\nMOUSE WHEEL OR [+] / [-]  ZOOM\n[Z] / [X]  TILT\n[R]  RESET TILT AND ZOOM\n[T]  LOOK AT WHO IS IN THE MIDDLE / STOP\n[G]  RIDE ALONG WITH HIM, OR WITH SAM\n[H]  HANDHELD SHAKE\n" + n(cfg.impact) + "  HOLD: IMPACT ZOOM\n" + n(cfg.freeze) + "  FREEZE THE WORLD\n" + n(cfg.camStay) + "  LEAVE THE CAMERA HERE AND PLAY / TAKE IT BACK\n[SHIFT] + " + n(cfg.camStay) + "  HIDE OR SHOW THE HUD\n \n[,] / [.]  MOVE THE TIME\n[K]  SET A KEYFRAME AT THIS TIME\n[SHIFT] + [,] / [.]  GO TO THE KEYFRAME BEFORE / AFTER\n[BACKSPACE]  REMOVE THIS KEYFRAME (SHIFT: ALL)\n[U]  UNDO\n[L]  PLAY / STOP\n[ENTER]  TAKE: 3, 2, 1, THEN THE SHOT STARTS AND YOU HAVE SAM\n[1] - [9]  CHOOSE A SHOT (SHIFT: COPY THIS ONE THERE)\nSAME VIEW AT TWO TIMES: THE CAMERA WAITS\n \n" + n(cfg.freeCam) + "  BACK TO THE GAME";
}
