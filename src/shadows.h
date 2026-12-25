// Sharper shadows. Included by main.cpp before draw.h, which installs the hooks.
// 1. The game draws its soft shadows into one square map (880 on High, 1760 on Very High): make it larger.
// 2. Its shaders blur the result by a fixed distance: make that adjustable (soften.h).
#include <unordered_map>
#include "soften.h"
typedef IDirect3DDevice9 Dev;
typedef IDirect3DPixelShader9 Shader;
static CRITICAL_SECTION g_shadowLock;
static UINT g_scale = 1;                          // fixed when the game starts
static UINT g_inMap = 0;                          // the game's own map size while it draws into the map, else 0
static volatile bool g_shadowsReady = false;
static std::unordered_map<Shader *, Shader *> g_shaders;   // the game's shader -> ours, or NULL
bool shadowsReady() { return g_shadowsReady; }
static bool mapSize(UINT s) { return s == 880 || s == 1760; }

#define HOOK(name, args) typedef HRESULT (WINAPI *name##_t) args; static name##_t o##name; static HRESULT WINAPI h##name args
HOOK(Tex, (Dev *d, UINT w, UINT h, UINT l, DWORD u, D3DFORMAT f, D3DPOOL p, IDirect3DTexture9 **t, HANDLE *s)) {
    bool target = w == h && (u & (D3DUSAGE_DEPTHSTENCIL | D3DUSAGE_RENDERTARGET));
    char b[120];
    if (!target || !mapSize(w)) {
        HRESULT r = oTex(d, w, h, l, u, f, p, t, s);
        static UINT told = 0;                     // the shadow map is the only square depth texture
        if (SUCCEEDED(r) && target && (u & D3DUSAGE_DEPTHSTENCIL) && told != w) {
            told = w; snprintf(b, sizeof b, "shadow map is %u here, not supported yet, left alone", w); logLine(b);
        }
        return r;
    }
    HRESULT r = oTex(d, w * g_scale, h * g_scale, l, u, f, p, t, s);
    snprintf(b, sizeof b, "shadow map %u -> %u%s", w, w * g_scale, SUCCEEDED(r) ? "" : " FAILED, try a lower Scale"); logLine(b);
    return r;
}
HOOK(SetRt, (Dev *d, DWORD i, IDirect3DSurface9 *s)) {
    HRESULT r = oSetRt(d, i, s);
    if (i == 0 && SUCCEEDED(r)) {
        D3DSURFACE_DESC c = {};
        g_inMap = 0;
        if (g_scale > 1 && s && SUCCEEDED(s->GetDesc(&c)) && c.Width == c.Height && c.Width % g_scale == 0 && mapSize(c.Width / g_scale)) g_inMap = c.Width / g_scale;
    }
    return r;
}
HOOK(View, (Dev *d, const D3DVIEWPORT9 *v)) {
    if (!g_inMap || !v || v->X + v->Width > g_inMap || v->Y + v->Height > g_inMap) return oView(d, v);
    D3DVIEWPORT9 n = *v;
    n.X *= g_scale; n.Y *= g_scale; n.Width *= g_scale; n.Height *= g_scale;
    return oView(d, &n);
}
HOOK(Sci, (Dev *d, const RECT *v)) {
    if (!g_inMap || !v || v->right > (LONG)g_inMap || v->bottom > (LONG)g_inMap) return oSci(d, v);
    LONG k = g_scale; RECT n = {v->left * k, v->top * k, v->right * k, v->bottom * k};
    return oSci(d, &n);
}
HOOK(Clr, (Dev *d, DWORD n, const D3DRECT *q, DWORD f, D3DCOLOR c, float z, DWORD s)) {
    if (!g_inMap || !q || !n || n > 16) return oClr(d, n, q, f, c, z, s);
    D3DRECT k[16];
    for (DWORD i = 0; i < n; i++) {
        k[i] = q[i];
        if (q[i].x2 <= (LONG)g_inMap && q[i].y2 <= (LONG)g_inMap) { k[i].x1 *= g_scale; k[i].y1 *= g_scale; k[i].x2 *= g_scale; k[i].y2 *= g_scale; }
    }
    return oClr(d, n, k, f, c, z, s);
}
// some shaders get the map size as one constant: 880, 1/880
HOOK(Psc, (Dev *d, UINT r, const float *c, UINT n)) {
    if (!c || g_scale < 2 || n > 224) return oPsc(d, r, c, n);
    float copy[224 * 4]; bool changed = false;
    for (UINT i = 0; i < n; i++) {
        const float *q = c + i * 4;
        if ((q[0] != 880.0f && q[0] != 1760.0f) || std::fabs(q[1] * q[0] - 1) > 1e-4f) continue;
        if (!changed) memcpy(copy, c, n * 16);
        changed = true;
        copy[i * 4] *= g_scale; copy[i * 4 + 1] /= g_scale;
    }
    return oPsc(d, r, changed ? copy : c, n);
}
HOOK(Mkp, (Dev *d, const DWORD *code, Shader **s)) {
    HRESULT r = oMkp(d, code, s);
    if (SUCCEEDED(r) && s && *s) {                // a new shader may reuse an old address
        EnterCriticalSection(&g_shadowLock);
        auto it = g_shaders.find(*s);
        if (it != g_shaders.end()) { if (it->second) it->second->Release(); g_shaders.erase(it); }
        LeaveCriticalSection(&g_shadowLock);
    }
    return r;
}
static Shader *makePatched(Dev *d, Shader *s) {
    UINT size = 0;
    if (FAILED(s->GetFunction(NULL, &size)) || size < 8) return NULL;
    Code code(size / 4), fixed;
    if (FAILED(s->GetFunction(code.data(), &size)) || !isShadowShader(code)) return NULL;
    static int count = 0;
    Shader *made = NULL;
    char b[120];
    bool ok = soften(code, fixed) && SUCCEEDED(oMkp(d, (const DWORD *)fixed.data(), &made));
    snprintf(b, sizeof b, "shadow shader %d, %u bytes: %s", ++count, size, ok ? "blur adjustable" : "NOT CHANGED");
    std::string line = b;
    if (!ok && count <= 40) for (size_t i = 0; i < code.size(); i++) {              // so it can be looked at
        snprintf(b, sizeof b, "%s%08X", i % 16 ? " " : "\n", (unsigned)code[i]);
        line += b;
    }
    logLine(line.c_str());
    return ok ? made : NULL;
}
HOOK(Sps, (Dev *d, Shader *s)) {
    if (!s) return oSps(d, s);
    EnterCriticalSection(&g_shadowLock);
    auto it = g_shaders.find(s);
    if (it == g_shaders.end()) it = g_shaders.emplace(s, makePatched(d, s)).first;
    Shader *p = it->second;
    LeaveCriticalSection(&g_shadowLock);
    if (!p) return oSps(d, s);
    float k = shadowOriginal ? 1.0f : cfg.softness, c[4] = {k, k, k, k};
    oPsc(d, SOFT_REG, c, 1);
    return oSps(d, p);
}

// table = the device's functions; switched on together with the drawing hooks
static void hookShadows(void **table) {
    if (GetModuleHandleA("conviction_shadows.asi")) { logLine("shadows: conviction_shadows.asi is still installed. Delete it, it is part of Uncut now"); return; }
    g_scale = cfg.scale;
    struct { int slot; void *ours, **theirs; } list[] = {
        {23, (void *)hTex, (void **)&oTex}, {37, (void *)hSetRt, (void **)&oSetRt}, {43, (void *)hClr, (void **)&oClr}, {47, (void *)hView, (void **)&oView},
        {75, (void *)hSci, (void **)&oSci}, {106, (void *)hMkp, (void **)&oMkp}, {107, (void *)hSps, (void **)&oSps}, {109, (void *)hPsc, (void **)&oPsc}};
    size_t made = 0;
    for (auto &h : list) { if (MH_CreateHook(table[h.slot], h.ours, h.theirs) != MH_OK) break; made++; }
    if (made < sizeof list / sizeof *list) {      // all or nothing
        for (size_t i = 0; i < made; i++) MH_RemoveHook(table[list[i].slot]);
        logLine("shadows: could not hook Direct3D, left alone"); return;
    }
    g_shadowsReady = true;
    char b[80]; snprintf(b, sizeof b, "shadows ready, scale %u, softness %g", g_scale, (double)cfg.softness); logLine(b);
}
