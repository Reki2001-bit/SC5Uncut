// Setting SwapShoulder: with the camera on Sam's left he aims, shoots and reloads with the other hand: his pose is mirrored, left and right exchanged. With a human shield the man he holds too.
// Everything else (takedowns, interrogation, carrying, cover, doors, ledges) stays as it is: it has to fit somebody or something.
// To draw a character the game (0084AFAC) asks his animation model (mesh +C0) to finish the pose, method 26, and copies the bones it wants from the row at +B68 at once. We mirror the row in between.
// Row: 48 bytes a bone, rotation (x y z w), place in the world, scale. Skeleton +98: number of bones (byte 0), bones at +8; a bone: parent +46, own rest +80 / +C0, another resting pose +70 / +B0.
// The resting pose is symmetric, so partners are found by place. A pose is mirrored through an upright plane that looks where Sam looks (n = to his right, a = the resting pose's left-right axis):
// rotation = half turn about n * partner now * (partner at rest) back * half turn about a * own rest. The way there and back goes from bone to bone, so no arm gets shorter.
// The bones after 52 are helpers (skin of forearms and sleeves, gear): partners are found through their parents. One without a partner, off the middle (a watch), stays with its parent.
struct MrQ { float x, y, z, w; }; struct MrV { float x, y, z; };
static MrQ operator*(const MrQ &a, const MrQ &b) { return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z}; }
static MrQ mrBack(const MrQ &a) { return {-a.x, -a.y, -a.z, a.w}; }
static MrQ mrOne(const MrQ &a) { float l = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z + a.w * a.w); return l > 1e-6f ? MrQ{a.x / l, a.y / l, a.z / l, a.w / l} : a; }
static MrV mrTurn(const MrQ &q, const MrV &v) { MrQ r = q * MrQ{v.x, v.y, v.z, 0} * mrBack(q); return {r.x, r.y, r.z}; }
struct MrBone { MrQ q; MrV p; float s[3], none[2]; };
static const int MR_MAX = 200; static const float MR_NEAR = 400;
struct MrMan { u32 skel, tried; int n, axis; MrQ rest[MR_MAX]; short pair[MR_MAX], up[MR_MAX]; char kind[MR_MAX]; bool ok; MrBone in[MR_MAX], out[MR_MAX]; bool have; u32 row; float way, rx, ry; MrV c, at; int runs, bad; }; static MrMan mrMen[4];      // the players, then the men they hold
static volatile int mrForce = -1; static CRITICAL_SECTION mrLock; static volatile bool mrPut = false;      // mrForce: for the tests
static volatile u32 mrMan2[4] = {}; static float mrWay[2] = {}, mrLook[2] = {}, mrFace[2] = {}; static volatile int mrWhat[2] = {};      // what: 1 = Sam alone, 2 = with a human shield; look, face: too close to a wall, how much and where he looks (radians to his right)
static bool mrGood(const MrBone &b, const MrV &at) { float x = b.p.x - at.x, y = b.p.y - at.y, z = b.p.z - at.z, l = b.q.x * b.q.x + b.q.y * b.q.y + b.q.z * b.q.z + b.q.w * b.q.w; return x * x + y * y + z * z < MR_NEAR * MR_NEAR && l > .98f && l < 1.02f; }
static bool mrSkeleton(MrMan &m, u32 skel, const MrBone *now, const MrV &at) {      // the resting pose and the partners, once for a skeleton
    static MrQ q7[MR_MAX], q8[MR_MAX], q[MR_MAX]; static MrV pB[MR_MAX], pC[MR_MAX], p[MR_MAX]; static short up[MR_MAX]; u32 list = peek(skel + 8); m.ok = false; const int n = m.n;
    for (int i = 0; i < n; i++) { u32 b = peek(list + i * 4); if (!b || !grab(b + 0x70, &q7[i], 16) || !grab(b + 0xB0, &pB[i], 12) || !grab(b + 0x80, &q8[i], 16) || !grab(b + 0xC0, &pC[i], 12) || !grab(b + 0x46, &up[i], 2)) { note("mirror: bone %d cannot be read", i); return false; } }
    static u32 told = 0; if (told != skel) { told = skel; for (int i = 0; i < n; i++) note("REST %d up %d | %.4f %.4f %.4f %.4f | %.2f %.2f %.2f | %.4f %.4f %.4f %.4f | %.2f %.2f %.2f | now %.4f %.4f %.4f %.4f | %.2f %.2f %.2f", i, up[i], q7[i].x, q7[i].y, q7[i].z, q7[i].w, pB[i].x, pB[i].y, pB[i].z, q8[i].x, q8[i].y, q8[i].z, q8[i].w, pC[i].x, pC[i].y, pC[i].z, now[i].q.x, now[i].q.y, now[i].q.z, now[i].q.w, now[i].p.x, now[i].p.y, now[i].p.z); }
    auto neg = [](const MrV &v) { return MrV{-v.x, -v.y, -v.z}; }; auto axis = [](const MrV &v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }; auto far_ = [&](int a, int b, int x) { MrV u = p[a], v = p[b]; float d[3] = {u.x - v.x, u.y - v.y, u.z - v.z}; d[x] = axis(u, x) + axis(v, x); return std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); };
    static const int KNOWN[][2] = {{7, 26}, {8, 27}, {9, 28}, {10, 29}, {45, 49}, {46, 50}, {47, 51}}, JOINTS[][2] = {{2, 3}, {3, 4}, {4, 5}, {5, 6}, {7, 8}, {8, 9}, {9, 10}, {26, 27}, {27, 28}, {28, 29}, {45, 46}, {46, 47}, {49, 50}, {50, 51}};
    int best = -1, bestAxis = 1; float bestFit = 1e9f; auto make = [&](int way) {
        for (int i = 0; i < n; i++) { const int u = up[i]; switch (way) {
            case 0: case 1: { MrQ l = way ? mrBack(mrOne(q8[i])) : mrOne(q8[i]); if (i && u >= 0 && u < i) { MrV o = mrTurn(q[u], pC[i]); q[i] = mrOne(q[u] * l); p[i] = {p[u].x + o.x, p[u].y + o.y, p[u].z + o.z}; } else { q[i] = l; p[i] = pC[i]; } break; }      // from bone to bone
            case 2: q[i] = mrBack(mrOne(q7[i])); p[i] = neg(mrTurn(q[i], pB[i])); break; case 3: q[i] = mrOne(q7[i]); p[i] = neg(mrTurn(q[i], pB[i])); break;
            case 4: q[i] = mrOne(q7[i]); p[i] = pB[i]; break; case 5: q[i] = mrBack(mrOne(q7[i])); p[i] = pB[i]; break; case 6: q[i] = mrBack(mrOne(q7[i])); p[i] = neg(pB[i]); break; default: q[i] = mrOne(q7[i]); p[i] = neg(pB[i]); } }
    };
    for (int way : {0, 3}) {                                  // the other ways of reading it were wrong in the game (test 4)
        make(way); int ax = 0; float sym = 1e9f; for (int x = 0; x < 3; x++) { float w = 0; for (auto &k : KNOWN) w = std::max(w, std::max(far_(k[0], k[1], x), std::fabs(axis(p[k[0]], x)) < 1 ? 99.f : 0.f)); if (w < sym) sym = w, ax = x; }
        float fit = 0; int c = 0; for (auto &j : JOINTS) { if (!mrGood(now[j[0]], at) || !mrGood(now[j[1]], at)) continue; MrV o = {p[j[1]].x - p[j[0]].x, p[j[1]].y - p[j[0]].y, p[j[1]].z - p[j[0]].z}; o = mrTurn(now[j[0]].q * mrBack(q[j[0]]), o); float x = now[j[0]].p.x + o.x - now[j[1]].p.x, y = now[j[0]].p.y + o.y - now[j[1]].p.y, z = now[j[0]].p.z + o.z - now[j[1]].p.z; fit += std::sqrt(x * x + y * y + z * z); c++; } fit = c ? fit / c : 1e9f;
        note("mirror: rest %d: left and right differ %.2f cm on axis %d, %d joints fit to %.2f cm, left hand %.1f %.1f %.1f", way, sym, ax, c, fit, p[10].x, p[10].y, p[10].z); if (c >= 10 && sym < 1.5f && fit < 5 && fit < bestFit) best = way, bestAxis = ax, bestFit = fit;
    }
    if (best < 0) { note("mirror: skeleton %08X, %d bones: NO resting pose fits", skel, n); return false; } make(best); m.axis = bestAxis;
    for (int i = 0; i < n; i++) { m.rest[i] = q[i]; m.pair[i] = i; } for (int i = 7; i < 26; i++) m.pair[i] = i + 19, m.pair[i + 19] = i; for (int i = 45; i < 49; i++) m.pair[i] = i + 4, m.pair[i + 4] = i;
    int pairs = 0, alone = 0; for (int i = 0; i < n; i++) m.up[i] = i && up[i] >= 0 && up[i] < i ? up[i] : 0, m.kind[i] = 0;
    for (int i = 53; i < n; i++) if (m.pair[i] == i && std::fabs(axis(p[i], m.axis)) > .3f) for (int j = i + 1; j < n; j++) if (m.pair[j] == j && m.pair[m.up[i]] == m.up[j] && far_(i, j, m.axis) < .5f) { m.pair[i] = j; m.pair[j] = i; break; }      // several in one place: first with first
    for (int i = 53; i < n; i++) { if (m.pair[i] == i && std::fabs(axis(p[i], m.axis)) > .3f) m.kind[i] = 1, alone++; int u = i; while (u > 52) u = m.up[u]; if ((u >= 10 && u < 26) || (u >= 29 && u < 45)) m.kind[i] |= 2; }      // 1 = one-sided, 2 = hangs on a hand
    for (int i = 0; i < n; i++) { pairs += m.pair[i] != i; if (i > 52) note("HELPER %d up %d with %d kind %d at %.1f %.1f %.1f", i, m.up[i], m.pair[i], m.kind[i], p[i].x, p[i].y, p[i].z); }
    m.ok = true; note("mirror: skeleton %08X, %d bones, %d with a partner, %d one-sided, resting pose %d, axis %d: ready", skel, n, pairs, alone, best, m.axis); return true;
}
static MrQ mrMix(const MrQ &a, MrQ b, float w) { if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0) b = {-b.x, -b.y, -b.z, -b.w}; return mrOne({a.x + (b.x - a.x) * w, a.y + (b.y - a.y) * w, a.z + (b.z - a.z) * w, a.w + (b.w - a.w) * w}); }
static MrV mrMix(const MrV &a, const MrV &b, float w) { return {a.x + (b.x - a.x) * w, a.y + (b.y - a.y) * w, a.z + (b.z - a.z) * w}; }
static MrV operator-(const MrV &a, const MrV &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static MrV operator+(const MrV &a, const MrV &b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static MrBone mrNow[MR_MAX], mrFull[MR_MAX];                  // under mrLock
static void mrBack(MrMan &m, int size) {                      // what the game made: our bones are taken for the ones they came from
    if (m.have) for (int i = 0; i < m.n; i++) if (!memcmp(&mrNow[i], &m.out[i], 28)) memcpy(&mrNow[i], &m.in[i], 28); (void)size;
}
static void mrRow(MrMan &m, u32 row, u32 skel, float yaw, const MrV &at, bool hips, float way, float look = 0, float face = 0) {
    if (skel != m.skel) { m.skel = skel; m.ok = false; m.tried = 0; m.have = false; } m.n = rd8(skel); if (m.n < 53 || m.n > MR_MAX) { m.bad++; return; } const int size = m.n * (int)sizeof(MrBone); if (!row || !grab(row, mrNow, size)) { m.bad++; return; }
    if (row != m.row) { m.row = row; m.have = false; } mrBack(m, size); const MrBone *now = mrNow; if (!mrGood(now[0], at)) { m.bad++; m.have = false; return; }
    if (!m.ok) { u32 t = GetTickCount(); if (m.tried && t - m.tried < 1000) return; m.tried = t | 1; if (!mrSkeleton(m, skel, now, at)) return; }
    if (way <= 0 && !m.have) return; memcpy(m.in, now, size); MrBone *full = mrFull, *out = m.out; memcpy(full, now, size); memcpy(out, now, size);
    const float rx = -std::sin(yaw), ry = std::cos(yaw); const MrQ N = {rx, ry, 0, 0}, A = {m.axis == 0 ? 1.f : 0.f, m.axis == 1 ? 1.f : 0.f, m.axis == 2 ? 1.f : 0.f, 0}; const MrV c = hips ? now[0].p : at; m.rx = rx; m.ry = ry; m.c = c; m.at = at;      // rx ry: to his right
    static bool ok[MR_MAX]; for (int i = 0; i < m.n; i++) ok[i] = mrGood(now[i], at);
    for (int i = 0; i < m.n; i++) {
        const int j = m.pair[i], u = m.up[i]; if (!ok[i]) continue;
        if (m.kind[i] & 1) { if (!ok[u]) continue; const MrQ t = full[u].q * mrBack(mrOne(now[u].q)); full[i].q = mrOne(t * now[i].q); full[i].p = full[u].p + mrTurn(t, now[i].p - now[u].p); continue; }
        if (!ok[j]) continue; full[i].q = mrOne(N * now[j].q * mrBack(m.rest[j]) * A * m.rest[i]); float d = 2 * ((now[j].p.x - c.x) * rx + (now[j].p.y - c.y) * ry); full[i].p = {now[j].p.x - d * rx, now[j].p.y - d * ry, now[j].p.z};
    }
    if (look > 0 && ok[4] && ok[5] && ok[6]) {                  // too close to a wall to aim: the game looks along to the gun's side only, and ahead when he walks the other way. So the head is turned here
        const MrBone neck = full[5], head = full[6]; const MrV f = mrTurn(head.q * mrBack(m.rest[6]), {1, 0, 0}); const float is = std::atan2(f.x * rx + f.y * ry, f.x * ry - f.y * rx); float by = std::max(-1.6f, std::min(1.6f, face - is)) * look; auto z = [](float a) { return MrQ{0, 0, std::sin(a / 2), std::cos(a / 2)}; };
        full[5].q = mrOne(z(by * .4f) * neck.q); full[6].p = full[5].p + mrTurn(full[5].q * mrBack(neck.q), head.p - neck.p); full[6].q = mrOne(z(by) * head.q);
        for (int i = 53; i < m.n; i++) { int u = i; while (u > 52) u = m.up[u]; if (!ok[i] || (u != 5 && u != 6)) continue; const MrBone &a = u == 6 ? head : neck, &b = full[u]; const MrQ t = b.q * mrBack(a.q); full[i].q = mrOne(t * full[i].q); full[i].p = b.p + mrTurn(t, full[i].p - a.p); }
    }
    if (way >= 1) memcpy(out, full, size); else if (way > 0) for (int i = 0; i < m.n; i++) {
        const int u = m.up[i]; if (!ok[i]) continue; if (!i || !ok[u]) { out[i].q = mrMix(now[i].q, full[i].q, way); out[i].p = mrMix(now[i].p, full[i].p, way); continue; }
        const MrQ a = mrBack(mrOne(now[u].q)), b = mrBack(mrOne(full[u].q)); out[i].q = mrOne(out[u].q * mrMix(a * now[i].q, b * full[i].q, way)); out[i].p = out[u].p + mrTurn(mrOne(out[u].q), mrMix(mrTurn(a, now[i].p - now[u].p), mrTurn(b, full[i].p - full[u].p), way));
    }
    if (IsBadWritePtr((void *)(uintptr_t)row, size)) { m.bad++; m.have = false; return; } for (int i = 0; i < m.n; i++) memcpy((void *)(uintptr_t)(row + i * sizeof(MrBone)), &out[i], 28); m.have = way > 0; m.way = way; m.runs++;
}
static const u32 MR_VT = 0x010DAB54, MR_FINISH = 0x008411B0; static u32 mrOld = 0;
static u32 mrShotAt[2] = {}; static bool mrHip[2] = {};      // the gun is up without aiming: fired from the hip
static u32 mrManOf(int p) { return p ? (secondSm() ? (u32)g_secondSam : 0) : samValid() ? sam : 0; }
static int mrWant(int p, u32 me) {                            // 1 = aims, reloads or has just fired from the hip, on foot; 2 = holds a human shield; only with the camera on the left
    static bool foot[2] = {}; const std::string s = samState(p ? secondSm() : sm); const bool reload = s == "ReloadFireWeaponState"; if (!reload) foot[p] = s == "MovementState"; if (!swLeft[p] || !cfg.swapOn) return 0;
    if (reload) return foot[p]; if (s == "HumanShieldMovementState") return 2; return s == "MovementState" && (swAims(p, me) || mrHip[p]) ? 1 : 0;
}
// What hangs on Sam is drawn on its own: the gun (rigid on bone 29, his right hand; symmetric, its left-right axis is y).
// The game places it by his real bones or by the ones shown, whichever it asks first; learned from its fixed place on that bone while nothing is mirrored.
struct MrHang { u32 actor = 0; int p = 0; bool gun = false, shown = true, have = false; u32 row = 0; int n = 0, sure = 0, same = 0, runs = 0, still = 0, bad = 0; MrBone fix = {}, last = {}, in[32], out[32]; float ea = 0, eb = 0; };
static MrHang mrHung[2];                                      // the two guns
static const u32 MR_VT2 = 0x010E6DB4, MR_EAR = 0x00FBF1BC, MR_GOGGLES = 0x00FC863C, MR_PARTS[] = {0x00FE3DBC, 0x00FE4494, 0x00FE4B6C, 0x00FE5244, 0x00FE5924, 0x00FE7B64, 0x00FE8914, 0x00FE8FEC, 0x00FE96C4, 0x00FE66DC, 0x00FE6004};      // scopes, lights, laser, reflex sights, suppressor, stock, magazine
static MrBone mrRel(const MrBone &a, const MrBone &b) { MrBone r = {}; const MrQ i = mrBack(mrOne(a.q)); r.q = mrOne(i * b.q); r.p = mrTurn(i, b.p - a.p); return r; }
static MrBone mrOn(const MrBone &a, const MrBone &b) { MrBone r = {}; r.q = mrOne(mrOne(a.q) * b.q); r.p = a.p + mrTurn(mrOne(a.q), b.p); return r; }
static float mrOff(const MrBone &a, const MrBone &b) { const MrV d = a.p - b.p; return std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z) + 20 * (1 - std::fabs(a.q.x * b.q.x + a.q.y * b.q.y + a.q.z * b.q.z + a.q.w * b.q.w)); }      // cm, a turn counts too
static MrBone mrOther(const MrMan &m, const MrBone &real, const MrV &c) {      // a symmetric thing (y = its left-right axis), in the other hand
    MrBone to = real; const MrQ q = mrOne(MrQ{m.rx, m.ry, 0, 0} * real.q * MrQ{0, 1, 0, 0}); const float d = 2 * ((real.p.x - c.x) * m.rx + (real.p.y - c.y) * m.ry); const MrV p = {real.p.x - d * m.rx, real.p.y - d * m.ry, real.p.z}; to.q = mrMix(real.q, q, m.way); to.p = mrMix(real.p, p, m.way); return to;
}
static bool mrMove(MrHang &h, const MrBone &g, MrBone &from, MrBone &to) {      // under mrLock. g = where the game has it; false = leave it. The whole thing goes rigidly from -> to
    const int b = 29; const MrMan &m = mrMen[h.p];
    if (!m.ok || !m.have) {                                   // nothing is mirrored: learn
        const u32 me = mrMan2[h.p], mesh = me ? peek(me + 0x210) : 0, mo = mesh ? peek(mesh + 0xC0) : 0, row = mo ? peek(mo + 0xB68) : 0; MrBone s; if (!row || !grab(row + b * sizeof(MrBone), &s, sizeof s) || !mrGood(s, g.p)) return false;
        const MrBone c = mrRel(s, g); if (mrOff(c, h.last) < .3f) { if (++h.same >= 3) h.fix = c, h.sure = std::min(h.sure + 1, 999); } else h.same = 0; h.last = c; return false;
    }
    const MrBone &a = m.in[b], &o = m.out[b]; if (!mrGood(g, a.p) || !mrGood(a, a.p) || mrOff(g, a) > 150) return false;
    if (h.sure) { h.ea = mrOff(mrOn(a, h.fix), g); h.eb = mrOff(mrOn(o, h.fix), g); if (std::fabs(h.ea - h.eb) > 1) h.shown = h.eb < h.ea; }
    from = g; const MrBone real = h.shown ? mrOn(a, mrRel(o, g)) : g;
    to = mrOther(m, real, m.c); return true;
}
static void mrHangRow(MrHang &h, u32 model) {                 // it has a pose of its own
    static MrBone now[32]; const u32 skel = peek(model + 0x98), row = peek(model + 0xB68); const int n = skel ? rd8(skel) : 0; if (n < 1 || n > 32 || !row || !grab(row, now, n * sizeof(MrBone)) || IsBadWritePtr((void *)(uintptr_t)row, n * sizeof(MrBone))) { h.bad++; return; }
    if (row != h.row || n != h.n) h.row = row, h.n = n, h.have = false; bool ours = false; if (h.have) for (int i = 0; i < n; i++) if (!memcmp(&now[i], &h.out[i], 28)) memcpy(&now[i], &h.in[i], 28), ours = true; if (ours) h.still++; MrBone from, to; const bool go = mrMove(h, now[0], from, to);
    if (go || ours) for (int i = 0; i < n; i++) { h.in[i] = now[i]; h.out[i] = now[i]; if (go) { const MrBone r = mrOn(to, mrRel(from, now[i])); h.out[i].q = r.q; h.out[i].p = r.p; } memcpy((void *)(uintptr_t)(row + i * sizeof(MrBone)), &h.out[i], 28); }
    h.have = go; if (go) h.runs++;
}
// Simple things on Sam (earpiece, goggles, sight, laser, suppressor, muzzle flash) and new ones at his gun (cases, magazine, smoke): the level puts them there, method +8C
// (007D624A: actor, place, turn, 1 = moved along with what it sits on, always reckoned anew from the real gun), and makes new ones, methods +A4 and +A8 (class, name, place, turn, ...). What is drawn follows from that, so they are moved right there.
static u32 mrBase = 0, mrOwner = 0, mrOldMove = 0, mrOldSpawn = 0, mrOldPuff = 0; static const u32 MR_MOVE = 0x007D624A;
struct MrThing { u32 actor, seen; int same; bool sure; MrBone fix, last, in, out; bool have; }; static MrThing mrThings[24]; static volatile LONG mrMoved = 0, mrLeft = 0, mrMade = 0; static MrV mrLast[8]; static u32 mrLasts = 0;      // the last new things: where we put them
static MrQ mrFromTurn(const int *t) {                         // pitch yaw roll, 65536 = once around
    const float k = 3.14159265f / 65536, sp = std::sin((t[0] & 0xFFFF) * k), cp = std::cos((t[0] & 0xFFFF) * k), sy = std::sin((t[1] & 0xFFFF) * k), cy = std::cos((t[1] & 0xFFFF) * k), sr = std::sin((t[2] & 0xFFFF) * k), cr = std::cos((t[2] & 0xFFFF) * k);
    return mrOne(MrQ{0, 0, sy, cy} * MrQ{0, -sp, 0, cp} * MrQ{-sr, 0, 0, cr});
}
static void mrToTurn(const MrQ &q, int *t) {
    const MrV x = mrTurn(q, {1, 0, 0}), y = mrTurn(q, {0, 1, 0}), z = mrTurn(q, {0, 0, 1}); const float k = 65536 / 6.28318531f, h = std::sqrt(x.x * x.x + x.y * x.y); t[0] = (int)std::lround(std::atan2(x.z, h) * k) & 0xFFFF;
    if (h > 1e-4f) t[1] = (int)std::lround(std::atan2(x.y, x.x) * k) & 0xFFFF, t[2] = (int)std::lround(std::atan2(-y.z, z.z) * k) & 0xFFFF; else t[1] = (int)std::lround(std::atan2(-y.x, y.y) * k) & 0xFFFF, t[2] = 0;
}
static bool mrPose(u32 actor, MrBone &b) { int t[3]; b = MrBone(); if (!actor || !grab(actor + 0x94, &b.p, 12) || !grab(actor + 0xA0, t, 12)) return false; b.q = mrFromTurn(t); return true; }
static bool mrAtGun(const MrBone &gun, const MrV &v, MrV &l) { l = mrTurn(mrBack(gun.q), v - gun.p); return l.x > -60 && l.x < 130 && std::fabs(l.y) < 18 && l.z > -45 && l.z < 45; }
static bool mrJust(const MrV &p) { for (const MrV &v : mrLast) if (std::fabs(v.x - p.x) + std::fabs(v.y - p.y) + std::fabs(v.z - p.z) < .1f) return true; return false; }
static bool mrPlace(u32 actor, MrBone &g, bool along) {       // under mrLock. true = g was changed
    const u32 vt = rd32(actor), on = mrBase ? peek(actor + mrBase) : 0, of = mrOwner ? peek(actor + mrOwner) : 0; int p = -1, bone = -1; bool known = false; if (!mrOwner || (on && !along)) return false;      // see mrMoveActor
    if (vt == MR_EAR || vt == MR_GOGGLES) { for (int i = 0; i < 2; i++) if (mrMan2[i] && of == mrMan2[i]) p = i; bone = 6; known = true; }
    else { for (int i = 0; i < 2; i++) if (mrHung[i].actor && actor != mrHung[i].actor && (on == mrHung[i].actor || (of == mrHung[i].actor && !on))) p = i; const bool part = std::find(std::begin(MR_PARTS), std::end(MR_PARTS), vt) != std::end(MR_PARTS); known = part; if (p < 0 && part && on) { const u32 o2 = peek(on + mrOwner); for (int i = 0; i < 2; i++) if (mrMan2[i] && o2 == mrMan2[i]) p = i; bone = 4; } }      // bone 4: on a gun he carries on his back
    if (p < 0) return false; const MrMan &m = mrMen[p]; const u32 me = mrMan2[p]; MrV now; if (!me || !m.ok || !grab(me + 0x94, &now, 12)) return false;
    MrBone gun; if (bone < 0 && !mrPose(mrHung[p].actor, gun)) return false; if (!known) { MrV l; if (!mrAtGun(gun, g.p, l)) return false; } MrThing *h = NULL; { MrThing *old = mrThings; for (MrThing &x : mrThings) { if (x.actor == actor) h = &x; if (x.seen < old->seen) old = &x; } if (!h) { h = old; memset((void *)h, 0, sizeof *h); h->actor = actor; if (vt != 0x010CE304) note("hang: player %d has %s %08X, on %08X of %08X, %s", p + 1, className(actor).c_str(), actor, on, of, bone < 0 ? "with the gun" : bone == 6 ? "with the head" : "with the back"); } h->seen = GetTickCount(); }
    if (!m.have) { if (h) { h->have = false; if (bone >= 0) { const u32 mesh = peek(me + 0x210), mo = mesh ? peek(mesh + 0xC0) : 0, row = mo ? peek(mo + 0xB68) : 0; if (!row || !grab(row + bone * sizeof(MrBone), &gun, sizeof gun) || !mrGood(gun, now)) return false; } { const MrBone c = mrRel(gun, g); if (mrOff(c, h->last) < .3f) { if (++h->same >= 3) h->fix = c, h->sure = true; } else h->same = 0; h->last = c; } } return false; }
    const MrV by = now - m.at; const MrBone was = g; MrBone to;                                     // he has walked on since his last picture
    if (h && h->have && std::fabs(g.p.x - h->out.p.x) + std::fabs(g.p.y - h->out.p.y) + std::fabs(g.p.z - h->out.p.z) < .02f) { mrLeft++; return false; }      // it is where we put it
    if (h && !h->have && !known && mrJust(g.p)) { mrLeft++; return false; }
    if (bone >= 0) { MrBone a = m.in[bone], o = m.out[bone]; if (!mrGood(a, m.at)) return false; a.p = a.p + by; o.p = o.p + by;
        if (h && h->sure) { const MrQ A = {m.axis == 0 ? 1.f : 0.f, m.axis == 1 ? 1.f : 0.f, m.axis == 2 ? 1.f : 0.f, 0}; const MrV c = m.c + by; auto other = [&](MrBone b) { b.q = mrOne(MrQ{m.rx, m.ry, 0, 0} * b.q * mrBack(m.rest[bone]) * A * m.rest[bone]); const float d = 2 * ((b.p.x - c.x) * m.rx + (b.p.y - c.y) * m.ry); b.p = {b.p.x - d * m.rx, b.p.y - d * m.ry, b.p.z}; return b; };
            const MrBone fresh = mrOn(g, mrRel(h->fix, MrBone{{0, 0, 0, 1}, {0, 0, 0}, {}, {}})); to = mrOn(mrOn(o, mrRel(other(a), other(fresh))), h->fix); }      // the head has moved on since the last picture as well
        else to = mrOn(o, mrRel(a, g)); }
    else { if (h && h->sure) gun = mrOn(g, mrRel(h->fix, MrBone{{0, 0, 0, 1}, {0, 0, 0}, {}, {}})); const MrBone other = mrOther(m, gun, m.c + by); to = mrOn(other, mrRel(gun, g)); }
    if (mrOff(to, g) > 200) return false; g = to; if (h) h->in = was, h->out = to, h->have = true; mrMoved++; return true;
}
typedef u32 (__attribute__((thiscall)) *MrMoveF)(u32, u32, const MrV *, const int *, u32);
// Effects (muzzle flash, cases) let their particles out where the effect lies at that moment, in their own update 0085D060 (this, time, .., ..), and the first one comes before the game moves the effect along
// with the gun. So it is put at the shown gun right before. Not on the gun yet (no base): put back afterwards, for the game notes its place on the gun from that.
static const u32 MR_PUFF = 0x010CE304, MR_BURST = 0x0085D060; static volatile LONG mrBursts = 0;
typedef int (__attribute__((thiscall)) *MrBurstF)(u32, u32, u32, u32); static MrBurstF mrOldBurst = NULL;
static int __attribute__((thiscall)) mrBurst(u32 fx, u32 time, u32 b, u32 c) {
    if (!fx || !mrOwner || !(mrMen[0].have || mrMen[1].have)) return mrOldBurst(fx, time, b, c); const u32 on = peek(fx + mrBase), of = peek(fx + mrOwner), g0 = mrHung[0].actor, g1 = mrHung[1].actor; if (!((g0 && (on == g0 || (!on && of == g0))) || (g1 && (on == g1 || (!on && of == g1))))) return mrOldBurst(fx, time, b, c);
    MrBone g; int was[3], t[3]; if (!mrPose(fx, g) || !grab(fx + 0xA0, was, 12)) return mrOldBurst(fx, time, b, c); const MrV at = g.p; bool ours; { EnterCriticalSection(&mrLock); ours = mrPlace(fx, g, true); LeaveCriticalSection(&mrLock); } if (!ours) return mrOldBurst(fx, time, b, c);
    mrToTurn(g.q, t); memcpy((void *)(uintptr_t)(fx + 0x94), &g.p, 12); memcpy((void *)(uintptr_t)(fx + 0xA0), t, 12); InterlockedIncrement(&mrBursts); static int told = 0; if (told < 12) told++, note("burst: effect %08X on %08X of %08X, from %.1f %.1f %.1f to %.1f %.1f %.1f", fx, on, of, at.x, at.y, at.z, g.p.x, g.p.y, g.p.z);
    const int r = mrOldBurst(fx, time, b, c); if (!on) { memcpy((void *)(uintptr_t)(fx + 0x94), &at, 12); memcpy((void *)(uintptr_t)(fx + 0xA0), was, 12); } return r;
}
static u32 __attribute__((thiscall)) mrMoveActor(u32 level, u32 actor, const MrV *at, const int *turn, u32 along) {
    const MrMoveF go = (MrMoveF)(uintptr_t)mrOldMove; if (!actor || !at || !turn || !(mrMan2[0] || mrMan2[1])) return go(level, actor, at, turn, along);
    if (!mrOwner) return go(level, actor, at, turn, along); const u32 vt = *(u32 *)(uintptr_t)actor, on = *(u32 *)(uintptr_t)(actor + mrBase), of = *(u32 *)(uintptr_t)(actor + mrOwner), g0 = mrHung[0].actor, g1 = mrHung[1].actor;
    if (!(vt == MR_EAR || vt == MR_GOGGLES || (g0 && (on == g0 || of == g0)) || (g1 && (on == g1 || of == g1)) || (on && std::find(std::begin(MR_PARTS), std::end(MR_PARTS), vt) != std::end(MR_PARTS)))) return go(level, actor, at, turn, along);      // nearly everything that moves in a level
    MrBone g = {}; g.p = *at; g.q = mrFromTurn(turn); int t[3]; const bool sits = !along && on && (on == mrHung[0].actor || on == mrHung[1].actor);
    u32 r = 0; if (sits) r = go(level, actor, at, turn, 0);      // put by itself: the game notes its place on the gun from this, so first where the game wants it, then where the gun is seen
    bool ours; { EnterCriticalSection(&mrLock); ours = mrPlace(actor, g, along || sits); LeaveCriticalSection(&mrLock); } if (!ours) return sits ? r : go(level, actor, at, turn, along);
    const MrV v = g.p; mrToTurn(g.q, t); const u32 r2 = go(level, actor, &v, t, sits ? 1 : along); return sits ? r : r2;
}
// Too close to a wall to aim? The game asks with line tests from where his right hand would be (all by way of 008606B7). With the other hand they are asked on his other side. The camera asks as well (005D158B): never touch that.
typedef int (__attribute__((thiscall)) *MrLineF)(u32, u32 *, u32, const MrV *, const MrV *, u32, const char *, const float *); static MrLineF mrOldLine = NULL; static const u32 MR_LINE = 0x007D7572;
static const u32 MR_AIM_ASKS = 0x008606B7; static volatile LONG mrAsked = 0;
static bool mrOtherSide(u32 who, const MrV *to, const MrV *from, MrV &t2, MrV &f2, MrV &lf, MrV &lt) {      // how it lies before him: ahead, right, up
    int p = -1; for (int i = 0; i < 2; i++) if (who && who == mrMan2[i]) p = i; MrV at; if (p < 0 || !(mrWay[p] > 0) || mrWhat[p] == 2 || !grab(who + 0x94, &at, 12)) return false;
    const float yaw = (float)((peek(who + 0xA4) & 0xFFFF) * (6.28318530718 / 65536)), ax = std::cos(yaw), ay = std::sin(yaw); auto in = [&](const MrV &v) { const MrV d = v - at; return MrV{d.x * ax + d.y * ay, -d.x * ay + d.y * ax, d.z}; }; lf = in(*from); lt = in(*to);
    if (std::fabs(lf.x) > 120 || std::fabs(lf.y) > 80 || std::fabs(lt.x - lf.x) + std::fabs(lt.y - lf.y) > 250 || lt.x - lf.x < 5 || std::max(std::fabs(lf.y), std::fabs(lt.y)) < 4 || lf.z < 20) return false;
    auto out = [&](const MrV &l) { return MrV{at.x + l.x * ax + l.y * ay, at.y + l.x * ay - l.y * ax, at.z + l.z}; }; t2 = out(lt); f2 = out(lf); return true;
}
static int __attribute__((thiscall)) mrLine(u32 world, u32 *hit, u32 who, const MrV *to, const MrV *from, u32 flags, const char *name, const float *box) {
    const u32 back = (u32)(uintptr_t)__builtin_return_address(0); if (!who || !to || !from || (who != mrMan2[0] && who != mrMan2[1]) || back != MR_AIM_ASKS) return mrOldLine(world, hit, who, to, from, flags, name, box);
    MrV t2, f2, lf = {}, lt = {}; const bool other = mrOtherSide(who, to, from, t2, f2, lf, lt); const int r = other ? mrOldLine(world, hit, who, &t2, &f2, flags, name, box) : mrOldLine(world, hit, who, to, from, flags, name, box); if (other) InterlockedIncrement(&mrAsked);
    if (other) { static int n[2] = {}; if (n[!r]++ < 3) note("line: %.1f %.1f %.1f to %.1f %.1f %.1f, box %.1f, asked on his other side: %s", lf.x, lf.y, lf.z, lt.x, lt.y, lt.z, box ? box[0] : 0, r ? "free" : "HIT"); }
    return r;
}
static std::map<u32, int> mrSeen;                             // under mrLock
static void __cdecl mrNew(u32 *a, u32 puff) {                 // class, name, place, turn: changed where the caller put them
    if (!a[0] || !(mrMen[0].have || mrMen[1].have)) return; EnterCriticalSection(&mrLock);
    for (int p = 0; p < 2; p++) { const MrMan &m = mrMen[p]; MrBone gun, g = {}; MrV now, l; if (!m.ok || !m.have || !mrHung[p].actor || !mrPose(mrHung[p].actor, gun) || !grab(mrMan2[p] + 0x94, &now, 12)) continue; memcpy(&g.p, a + 2, 12); g.q = mrFromTurn((int *)(a + 5)); if (!mrAtGun(gun, g.p, l) || mrJust(g.p)) continue;
        const std::string c = nameOf(peek(a[0] + 0x20)); if (std::fabs(l.x) + std::fabs(l.y) + std::fabs(l.z) < 1) { if (mrSeen[a[0]]++ < 3) note("new: player %d, %s %s right in the gun: it will sit on it and is moved along", p + 1, puff ? "effect" : "thing", c.c_str()); break; } const bool shot = c.find("Bullet") != std::string::npos || c.find("Tracer") != std::string::npos || c.find("Projectile") != std::string::npos; const MrBone to = mrOn(mrOther(m, gun, m.c + (now - m.at)), mrRel(gun, g));
        if (mrSeen[a[0]]++ < 3) note("new: player %d, %s %s at the gun %.1f %.1f %.1f, turned %04X %04X %04X: moved by %.1f cm%s", p + 1, puff ? "effect" : "thing", c.c_str(), l.x, l.y, l.z, a[5] & 0xFFFF, a[6] & 0xFFFF, a[7] & 0xFFFF, mrOff(to, g), shot ? ", keeps its direction" : ""); memcpy(a + 2, &to.p, 12); if (!shot) mrToTurn(to.q, (int *)(a + 5)); mrLast[mrLasts++ % 8] = to.p; mrMade++; break; }
    LeaveCriticalSection(&mrLock);
}
extern "C" { u32 mrGoSpawn = 0, mrGoPuff = 0; void __cdecl mrNewC(u32 *a, u32 puff) { mrNew(a, puff); } void mrSpawnStub(); void mrPuffStub(); }
__asm__(".text\n.globl _mrSpawnStub\n_mrSpawnStub:\n pushal\n pushfl\n cld\n leal 40(%esp), %eax\n pushl $0\n pushl %eax\n call _mrNewC\n addl $8, %esp\n popfl\n popal\n jmp *_mrGoSpawn\n"
    ".globl _mrPuffStub\n_mrPuffStub:\n pushal\n pushfl\n cld\n leal 40(%esp), %eax\n pushl $1\n pushl %eax\n call _mrNewC\n addl $8, %esp\n popfl\n popal\n jmp *_mrGoPuff\n");
static bool mrSlot(u32 at, u32 to) { DWORD o; if (!VirtualProtect((void *)(uintptr_t)at, 4, PAGE_READWRITE, &o)) return false; InterlockedExchange((volatile LONG *)(uintptr_t)at, (LONG)to); VirtualProtect((void *)(uintptr_t)at, 4, o, &o); return true; }
static void mrLevel(u32 me) {                                 // once: the level's method table
    static bool done = false; if (done || !w_ready || !me) return; const u32 level = peek(me + 0x134), vt = level ? peek(level) : 0; if (!vt) return; if (!mrOwner) for (auto &x : w_props["Actor"]) { if (x.name == "Base") mrBase = x.off; if (x.name == "Owner") mrOwner = x.off; } done = true;
    if (peek(vt + 0x8C) != MR_MOVE || !mrOwner) { note("hang: the level's method is %08X, owner +%X: simple things stay where they are", peek(vt + 0x8C), mrOwner); return; }
    unsigned char b[11]; if (grab(MR_LINE, b, 11) && !memcmp(b, "\x55\x8B\xEC\x83\xEC\x0C\x53\x56\x57\x8B\xF1", 11)) { const MH_STATUS st = MH_Initialize(); void *f = (void *)(uintptr_t)MR_LINE; const bool ok = (st == MH_OK || st == MH_ERROR_ALREADY_INITIALIZED) && MH_CreateHook(f, (void *)mrLine, (void **)&mrOldLine) == MH_OK && MH_EnableHook(f) == MH_OK; note("line: %s", ok ? "in place" : "could not be hooked"); } else note("line: DIFFERENT GAME CODE");
    if (grab(MR_BURST, b, 11) && !memcmp(b, "\x55\x8B\xEC\x51\x51\x53\x57\x8B\xD9\x33\xFF", 11)) { const MH_STATUS st = MH_Initialize(); void *f = (void *)(uintptr_t)MR_BURST; const bool ok = (st == MH_OK || st == MH_ERROR_ALREADY_INITIALIZED) && MH_CreateHook(f, (void *)mrBurst, (void **)&mrOldBurst) == MH_OK && MH_EnableHook(f) == MH_OK; note("burst: %s", ok ? "in place" : "could not be hooked"); } else note("burst: DIFFERENT GAME CODE");
    mrOldMove = MR_MOVE; mrGoSpawn = mrOldSpawn = peek(vt + 0xA4); mrGoPuff = mrOldPuff = peek(vt + 0xA8); const bool in = mrGoSpawn > 0x401000 && mrGoSpawn < 0xF28000 && mrGoPuff > 0x401000 && mrGoPuff < 0xF28000; mrSlot(vt + 0x8C, (u32)(uintptr_t)mrMoveActor); if (in) mrSlot(vt + 0xA4, (u32)(uintptr_t)mrSpawnStub), mrSlot(vt + 0xA8, (u32)(uintptr_t)mrPuffStub);
    note("hang: level %08X, methods %08X: %08X, new %08X %08X%s; base +%X, owner +%X", level, vt, MR_MOVE, mrOldSpawn, mrOldPuff, in ? "" : " NOT USED", mrBase, mrOwner);
}
typedef u32 (__attribute__((thiscall)) *MrFinish)(u32, u32);
static u32 __attribute__((thiscall)) mrFinish(u32 model, u32 mask) {      // the model finishes its pose; what follows in the game copies it to be drawn
    const u32 owner = *(u32 *)(uintptr_t)(model + 0xC68); int who = -1; if (owner) for (int k = 0; k < 4; k++) if (owner == mrMan2[k]) who = k; const int p = who & 1; const bool on = who >= 0 && (mrWay[p] > 0 || mrMen[who].have);
    if (on && mrMen[who].ok) { const MrMan &m = mrMen[who]; u32 *w = (u32 *)(uintptr_t)(model + 0xB20); for (int i = 0; i < m.n; i++) { const int j = m.pair[i]; if (j != i && (w[i >> 5] >> (i & 31) & 1)) w[j >> 5] |= 1u << (j & 31); } }      // the bones wanted for the picture: with a bone its partner, else that one is old
    u32 r = ((MrFinish)(uintptr_t)mrOld)(model, mask);
    if (who < 0 && owner) for (MrHang &h : mrHung) if (h.actor == owner) { EnterCriticalSection(&mrLock); if (h.actor == owner) mrHangRow(h, model); LeaveCriticalSection(&mrLock); break; }
    if (who < 0 || (!on && mrMen[who].ok && who < 2)) return r;
    EnterCriticalSection(&mrLock); const u32 me = mrMan2[p], skel = peek(model + 0x98); MrV at; if (me && skel && grab(me + 0x94, &at, 12)) mrRow(mrMen[who], peek(model + 0xB68), skel, (float)((peek(me + 0xA4) & 0xFFFF) * (6.28318530718 / 65536)), at, mrWhat[p] != 2, mrWay[p], who < 2 ? mrLook[p] : 0, mrFace[p]); LeaveCriticalSection(&mrLock); return r;
}
static void mrBoth(int when) {                                // the game's thread, once a frame, before the camera's own work
    if (!mrPut && !cfg.swapOn && mrForce < 0) return;            // switched off from the start: nothing in the game is touched
    if (!mrPut && samValid()) { mrPut = true; InitializeCriticalSection(&mrLock); const u32 at = MR_VT + 26 * 4; DWORD o; mrOld = peek(at); if (mrOld == MR_FINISH && VirtualProtect((void *)(uintptr_t)at, 4, PAGE_READWRITE, &o)) { InterlockedExchange((volatile LONG *)(uintptr_t)at, (LONG)(uintptr_t)mrFinish); VirtualProtect((void *)(uintptr_t)at, 4, o, &o); note("mirror: in place"); const u32 a2 = MR_VT2 + 26 * 4; if (peek(a2) == MR_FINISH && VirtualProtect((void *)(uintptr_t)a2, 4, PAGE_READWRITE, &o)) { InterlockedExchange((volatile LONG *)(uintptr_t)a2, (LONG)(uintptr_t)mrFinish); VirtualProtect((void *)(uintptr_t)a2, 4, o, &o); note("mirror: in place for attachments too"); } } else { note("mirror: method 26 is %08X, not the known one", mrOld); mrOld = 0; } }
    if (when || !mrOld) return; static LARGE_INTEGER was; LARGE_INTEGER now, f; QueryPerformanceCounter(&now); QueryPerformanceFrequency(&f); const float dt = std::min(.1f, (float)((double)(now.QuadPart - was.QuadPart) / f.QuadPart)); was = now;
    mrLevel(mrManOf(0));
    for (int p = 0; p < 2; p++) {
        { static bool known = false; static Prop up, wish, forced; static u32 stampAt = 0; if (!known && w_ready) { known = true; fcProp("EPawn", "bGunUp", up); fcProp("MovementState", "m_bPlayerDesiredGunUp", wish); fcProp("MovementState", "m_bForcedGunUp", forced); for (auto &x : w_props["BasicWeapon"]) if (x.name == "m_fLastShotTimeStamp") stampAt = x.off; note("hip: last shot at +%X, gun up +%X %X, wished +%X %X, forced +%X %X", stampAt, up.off, up.mask, wish.off, wish.mask, forced.off, forced.mask); }
          static u32 gun0[2] = {}, stamp0[2] = {}; static int flags0[2] = {}, told = 0; const u32 me2 = mrManOf(p), gun = mrHung[p].actor, st = me2 ? peek((p ? secondSm() : sm) + 0x30) : 0, t = GetTickCount(); const bool raised = me2 && up.mask && (peek(me2 + up.off) & up.mask); const int flags = raised | (st && wish.mask && (peek(st + wish.off) & wish.mask) ? 2 : 0) | (st && forced.mask && (peek(st + forced.off) & forced.mask) ? 4 : 0);
          if (stampAt && gun) { const u32 v = peek(gun + stampAt); if (gun == gun0[p] && v != stamp0[p]) { mrShotAt[p] = t | 1; if (told < 60) told++, note("hip: player %d fires in %s, %s, flags %d", p + 1, samState(p ? secondSm() : sm).c_str(), swAims(p, me2) ? "aiming" : "NOT aiming", flags); } gun0[p] = gun; stamp0[p] = v; }
          if (flags != flags0[p]) { flags0[p] = flags; if (mrShotAt[p] && t - mrShotAt[p] < 5000 && told < 60) told++, note("hip: player %d, flags %d, %u ms after the shot", p + 1, flags, t - mrShotAt[p]); } const u32 since = t - mrShotAt[p]; mrHip[p] = (flags & 2) || (mrShotAt[p] && since < 700); }      // 2: he holds the gun up, also with the fire button held after a shot
        const u32 me = mrManOf(p); int want = !me ? 0 : mrForce >= 0 ? (int)mrForce : mrWant(p, me); u32 g = me && samState(p ? secondSm() : sm).compare(0, 11, "HumanShield") == 0 ? rd32(me + 0xC28) : 0; if (g && rd32(g) != GUARD_VT) g = 0;
        if (g != mrMan2[p + 2]) { EnterCriticalSection(&mrLock); mrMen[p + 2].have = false; mrMan2[p + 2] = g; LeaveCriticalSection(&mrLock); if (g) note("mirror: player %d holds %08X", p + 1, g); } mrMan2[p] = me;
        static int told[2] = {}; if (want == 2 && (!g || !mrMen[p + 2].ok)) { if (told[p] != 9) note("mirror: player %d aims with a shield, but the man %08X cannot be mirrored", p + 1, g); told[p] = 9; want = 0; } else if (want != told[p]) { told[p] = want; note("mirror: player %d %s in %s", p + 1, want ? "changes hands" : "goes back", samState(p ? secondSm() : sm).c_str()); }
        if (want && want != mrWhat[p] && mrWay[p] <= 0) mrWhat[p] = want; const bool up = want && want == mrWhat[p]; mrWay[p] = up ? std::min(1.f, mrWay[p] + dt / (mrHip[p] && !swAims(p, me) ? .12f : .22f)) : std::max(0.f, mrWay[p] - dt / .22f); if (!g && mrWhat[p] == 2) mrWay[p] = 0;      // the man is gone: at once
        { static u32 off = 0, bit = 0; if (!off && w_ready) for (auto &x : w_props["EPlayerPawn"]) if (x.name == "m_bIsTooClose2Aim") off = x.off, bit = x.mask; const bool close_ = me && off && (peek(me + off) & bit); mrLook[p] = close_ ? std::min(1.f, mrLook[p] + dt / .2f) : std::max(0.f, mrLook[p] - dt / .2f); static MrV last[2]; static float side[2]; MrV v; if (me && dt > 0 && grab(me + 0x94, &v, 12)) { const float yaw = (float)((peek(me + 0xA4) & 0xFFFF) * (6.28318530718 / 65536)), s = ((v.x - last[p].x) * -std::sin(yaw) + (v.y - last[p].y) * std::cos(yaw)) / dt; last[p] = v; if (std::fabs(s) < 2000) side[p] += (s - side[p]) * std::min(1.f, dt / .1f); }
          { const float to = side[p] < -25 ? -1.05f : 0, step = dt * 5; mrFace[p] += std::max(-step, std::min(step, to - mrFace[p])); }      // walks to his left: looks there
          static bool was2[2] = {}; if (close_ != was2[p]) { was2[p] = close_; if (mrWay[p] > 0) note("mirror: player %d is %s to a wall", p + 1, close_ ? "too close" : "no longer too close"); } }
        { const u32 g2 = me ? w_object(me, "CurrentWeapon") : 0; MrHang &h = mrHung[p]; if (g2 != h.actor) { EnterCriticalSection(&mrLock); const bool shown = h.shown; h = MrHang(); h.shown = shown; h.p = p; h.gun = true; h.actor = g2; LeaveCriticalSection(&mrLock); if (g2) note("hang: player %d has %s %08X", p + 1, className(g2).c_str(), g2); } }
    }
    static u32 noteAt = 0; u32 t = GetTickCount(); if (t - noteAt > 2000) { noteAt = t;  for (int k = 0; k < 4; k++) { MrMan &m = mrMen[k]; if (m.runs || m.bad) note("mirror: %s %d: %d runs, %d bad, way %.2f, Sam turned %04X, camera %04X", k < 2 ? "player" : "man of player", (k & 1) + 1, m.runs, m.bad, m.way, peek(mrMan2[k & 1] + 0xA4) & 0xFFFF, peek(swCam[k & 1] + 0xA4) & 0xFFFF); m.runs = m.bad = 0; } for (MrHang &h : mrHung) if (h.runs || h.bad) { note("hang: player %d %s %08X: %d pictures, %d bad, sure %d, from the %s hand, off by %.2f / %.2f cm", h.p + 1, className(h.actor).c_str(), h.actor, h.runs, h.bad, h.sure, h.shown ? "shown" : "real", h.ea, h.eb); h.runs = h.bad = h.still = 0; } if (mrMoved || mrMade) { note("hang: %ld times put, %ld already there, %ld new things", (long)mrMoved, (long)mrLeft, (long)mrMade); mrMoved = mrLeft = mrMade = 0; } }
}
