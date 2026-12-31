// Draws g_hud.text on every finished frame.
struct Hud { char text[1200]; int y, x, size, mono; char note[160]; };
static Hud g_hud = { "", 94, 50, 0, 0 };
static CRITICAL_SECTION g_lock;
static volatile bool g_drawing = false;

static volatile bool g_viaEndScene = false;    // the Present hook went quiet: draw after EndScene instead
static bool g_inDraw = false;
static bool tipShows(const char *line);          // tips.h: the game itself shows this line
static volatile LONG g_sincePresent = 0;       // EndScenes since the last Present we saw

// Each drawing problem goes in the log once.
static void hudFail(int id, const char *what, HRESULT hr) {
    static unsigned told = 0;
    if (told & (1u << id)) return;
    told |= 1u << id;
    char b[120]; snprintf(b, sizeof b, "HUD: %s failed, hr=%08lX", what, (unsigned long)hr); logLine(b);
}

struct Vtx { float x, y, z, rhw; DWORD color; float u, v; };

static void drawQuad(IDirect3DDevice9 *dev, IDirect3DSurface9 *bb, IDirect3DTexture9 *tex,
                     int x, int y, int w, int h, int alpha, const Vtx *tri = NULL, int tris = 0) {      // tri = these triangles instead of the picture
    IDirect3DStateBlock9 *sb = NULL;
    HRESULT hr = dev->CreateStateBlock(D3DSBT_ALL, &sb);
    if (FAILED(hr)) { hudFail(0, "CreateStateBlock", hr); return; }
    IDirect3DSurface9 *oldRT[4] = {}, *oldDS = NULL;
    D3DCAPS9 caps = {};
    dev->GetDeviceCaps(&caps);
    DWORD targets = caps.NumSimultaneousRTs < 4 ? caps.NumSimultaneousRTs : 4;
    for (DWORD i = 0; i < targets; i++) dev->GetRenderTarget(i, &oldRT[i]);
    dev->GetDepthStencilSurface(&oldDS);
    // Windows refuses to draw if a leftover target or depth buffer does not match the screen
    for (DWORD i = 1; i < targets; i++) if (oldRT[i]) dev->SetRenderTarget(i, NULL);
    dev->SetDepthStencilSurface(NULL);
    if (FAILED(hr = dev->SetRenderTarget(0, bb))) hudFail(1, "SetRenderTarget", hr);
    hr = dev->BeginScene();
    if (FAILED(hr)) hudFail(2, "BeginScene", hr);
    else {
        D3DVIEWPORT9 vp; D3DSURFACE_DESC d; bb->GetDesc(&d);
        vp.X = vp.Y = 0; vp.Width = d.Width; vp.Height = d.Height; vp.MinZ = 0; vp.MaxZ = 1;
        dev->SetViewport(&vp);
        dev->SetVertexShader(NULL); dev->SetPixelShader(NULL);
        dev->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
        const struct { D3DRENDERSTATETYPE k; DWORD v; } rs[] = {
            {D3DRS_ZENABLE, FALSE}, {D3DRS_CULLMODE, D3DCULL_NONE}, {D3DRS_LIGHTING, FALSE},
            {D3DRS_ALPHABLENDENABLE, TRUE}, {D3DRS_SRCBLEND, D3DBLEND_SRCALPHA},
            {D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA}, {D3DRS_BLENDOP, D3DBLENDOP_ADD},
            {D3DRS_SEPARATEALPHABLENDENABLE, FALSE}, {D3DRS_ALPHATESTENABLE, FALSE},
            {D3DRS_SCISSORTESTENABLE, FALSE}, {D3DRS_STENCILENABLE, FALSE},
            {D3DRS_FOGENABLE, FALSE}, {D3DRS_SRGBWRITEENABLE, FALSE},
            {D3DRS_FILLMODE, D3DFILL_SOLID}, {D3DRS_COLORWRITEENABLE, 0x0F},
            {D3DRS_CLIPPLANEENABLE, 0}, {D3DRS_WRAP0, 0}, {D3DRS_MULTISAMPLEMASK, 0xFFFFFFFF},
            {D3DRS_SHADEMODE, D3DSHADE_GOURAUD}, {D3DRS_SPECULARENABLE, FALSE},
            {D3DRS_ADAPTIVETESS_X, 0}, {D3DRS_ADAPTIVETESS_Y, 0} };   // the last two: driver tricks (depth bounds, alpha to coverage)
        for (auto &r : rs) dev->SetRenderState(r.k, r.v);
        for (UINT i = 0; i < 4; i++) dev->SetStreamSourceFreq(i, 1);      // no leftover instancing
        dev->SetTexture(0, tex);
        dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        dev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
        dev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
        dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        dev->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        float l = x - 0.5f, t = y - 0.5f, r = l + w, b = t + h;
        DWORD c = D3DCOLOR_ARGB(alpha, 255, 255, 255);
        Vtx q[4] = { {l,t,0,1,c,0,0}, {r,t,0,1,c,1,0}, {l,b,0,1,c,0,1}, {r,b,0,1,c,1,1} };
        hr = tri ? dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, tris, tri, sizeof(Vtx)) : dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(Vtx));
        if (FAILED(hr)) hudFail(3, "DrawPrimitiveUP", hr);
        dev->EndScene();
    }
    for (DWORD i = 0; i < targets; i++) if (oldRT[i]) dev->SetRenderTarget(i, oldRT[i]);
    dev->SetDepthStencilSurface(oldDS);
    sb->Apply(); sb->Release();
    for (auto *s : oldRT) if (s) s->Release();
    if (oldDS) oldDS->Release();
}

static void (*drawMore)(IDirect3DDevice9 *, IDirect3DSurface9 *) = NULL;      // freecam.h: the way of the camera
static void drawText(IDirect3DDevice9 *dev, IDirect3DSurface9 *bb) {
    if (drawMore) drawMore(dev, bb);
    static char last[1200] = "";            // what is on screen, or fading out
    static DWORD lastSeen = 0, shownSince = 0;
    static IDirect3DTexture9 *tex = NULL;
    static IDirect3DDevice9 *texDev = NULL;
    static char texText[1200] = "";
    static int texPx = 0, texMono = 0, tw = 0, th = 0;
    const DWORD FADE_MS = 300;

    g_drawing = true;
    char text[1200];
    EnterCriticalSection(&g_lock);
    char note[160]; memcpy(text, g_hud.text, sizeof text); memcpy(note, g_hud.note, sizeof note);
    int hudX = g_hud.x, hudY = g_hud.y, hudSize = g_hud.size, hudMono = g_hud.mono;
    LeaveCriticalSection(&g_lock);
    text[sizeof text - 1] = 0;
    if (!text[0] || tipShows(text)) strcpy(text, note);        // a prompt is the game's business: the mod draws its message, if there is one
    DWORD now = GetTickCount();

    int alpha = 255;
    if (text[0]) {
        if (!last[0]) shownSince = now;                 // appearing from nothing
        strcpy(last, text); lastSeen = now;
        bool instant = !strchr(text, '\n') &&
            (strstr(text, "INTERROGATE MODE") || strstr(text, "KILL MODE"));
        if (!instant && now - shownSince < FADE_MS) alpha = (int)(255 * (now - shownSince) / FADE_MS);
    }
    else {
        if (!last[0] || now - lastSeen >= FADE_MS) { last[0] = 0; return; }
        alpha = 255 - (int)(255 * (now - lastSeen) / FADE_MS);
    }

    D3DSURFACE_DESC d;
    if (FAILED(bb->GetDesc(&d))) { hudFail(8, "GetDesc", E_FAIL); return; }
    int px = hudSize > 0 ? hudSize : (int)d.Height / 360;   // 0 = automatic
    if (px < 1) px = 1;
    if (px > 20) px = 20;

    if (!tex || texDev != dev || texPx != px || texMono != hudMono || strcmp(texText, last)) {
        if (tex) { tex->Release(); tex = NULL; }
        std::vector<unsigned> pix;
        g_monoButtons = hudMono != 0;
        rasterBlock(last, px, tw, th, pix);
        if (pix.empty()) { hudFail(9, "making the text picture", E_FAIL); return; }
        HRESULT hr = dev->CreateTexture(tw, th, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, NULL);
        if (FAILED(hr)) {                      // D3D9Ex devices on Windows have no managed textures
            hudFail(4, "managed texture", hr);
            hr = dev->CreateTexture(tw, th, 1, D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &tex, NULL);
        }
        if (FAILED(hr)) { hudFail(5, "CreateTexture", hr); tex = NULL; return; }
        D3DLOCKED_RECT lr;
        if (FAILED(hr = tex->LockRect(0, &lr, NULL, 0))) { hudFail(6, "LockRect", hr); return; }
        for (int y = 0; y < th; y++)
            memcpy((char *)lr.pBits + y * lr.Pitch, &pix[y * tw], tw * 4);
        tex->UnlockRect(0);
        texDev = dev; texPx = px; texMono = hudMono; strcpy(texText, last);
    }

    int x = (int)d.Width * hudX / 100 - tw / 2;
    int y = (int)d.Height * hudY / 100;
    if (strchr(last, '\n')) {                 // lists go in the middle of the screen
        x = ((int)d.Width - tw) / 2;
        y = ((int)d.Height - th) / 2;
    }
    if (x > (int)d.Width - tw) x = (int)d.Width - tw;
    if (x < 0) x = 0;
    if (y > (int)d.Height - th) y = (int)d.Height - th;
    if (y < 0) y = 0;
    g_inDraw = true;
    drawQuad(dev, bb, tex, x, y, tw, th, alpha);
    g_inDraw = false;
}

typedef HRESULT (WINAPI *Present_t)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
typedef HRESULT (WINAPI *SwapPresent_t)(IDirect3DSwapChain9*, const RECT*, const RECT*, HWND, const RGNDATA*, DWORD);
static Present_t oPresent;
static SwapPresent_t oSwapPresent;
static bool g_inPresent = false;

static HRESULT WINAPI hkPresent(IDirect3DDevice9 *dev, const RECT *a, const RECT *b, HWND w, const RGNDATA *r) {
    IDirect3DSurface9 *bb = NULL;
    g_sincePresent = 0; g_viaEndScene = false;
    HRESULT got = dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb);
    if (FAILED(got)) hudFail(7, "GetBackBuffer", got);
    else {
        drawText(dev, bb);
        bb->Release();
    }
    g_inPresent = true;
    HRESULT hr = oPresent(dev, a, b, w, r);
    g_inPresent = false;
    return hr;
}

static HRESULT WINAPI hkSwapPresent(IDirect3DSwapChain9 *sc, const RECT *a, const RECT *b, HWND w, const RGNDATA *r, DWORD fl) {
    if (!g_inPresent) {
        g_sincePresent = 0; g_viaEndScene = false;
        IDirect3DDevice9 *dev = NULL;
        IDirect3DSurface9 *bb = NULL;
        if (SUCCEEDED(sc->GetDevice(&dev))) {
            if (SUCCEEDED(sc->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &bb))) {
                drawText(dev, bb);
                bb->Release();
            }
            dev->Release();
        }
    }
    return oSwapPresent(sc, a, b, w, r, fl);
}

typedef HRESULT (WINAPI *EndScene_t)(IDirect3DDevice9*);
static EndScene_t oEndScene;
static HRESULT WINAPI hkEndScene(IDirect3DDevice9 *dev) {
    HRESULT hr = oEndScene(dev);
    if (g_inDraw) return hr;
    if (!g_viaEndScene && InterlockedIncrement(&g_sincePresent) > 60) {   // no frame needs that many
        g_viaEndScene = true;
        static bool told = false;
        if (!told) { told = true; logLine("HUD: Present hook bypassed by another program, drawing after EndScene instead"); }
    }
    if (!g_viaEndScene || FAILED(hr)) return hr;
    IDirect3DSurface9 *rt = NULL, *bb = NULL;
    dev->GetRenderTarget(0, &rt);
    dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb);
    if (bb && rt == bb) drawText(dev, bb);     // only when the game was drawing on the screen itself
    if (rt) rt->Release();
    if (bb) bb->Release();
    return hr;
}

static bool installHooks() {
    for (int i = 0; i < 6000 && !GetModuleHandleA("d3d9.dll"); i++) Sleep(10);
    HMODULE lib = GetModuleHandleA("d3d9.dll");
    if (!lib) { logLine("d3d9.dll never loaded (is the game set to DirectX 10?)"); return false; }

    typedef IDirect3D9 *(WINAPI *Create_t)(UINT);
    Create_t create = (Create_t)(void *)GetProcAddress(lib, "Direct3DCreate9");
    IDirect3D9 *d3d = create ? create(D3D_SDK_VERSION) : NULL;
    if (!d3d) { logLine("Direct3DCreate9 failed"); return false; }

    HWND wnd = CreateWindowA("STATIC", "hud", WS_OVERLAPPED, 0, 0, 64, 64, 0, 0, 0, 0);
    D3DPRESENT_PARAMETERS pp = {};
    pp.Windowed = TRUE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.hDeviceWindow = wnd;
    IDirect3DDevice9 *dev = NULL;
    if (FAILED(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, wnd,
            D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev))) {
        logLine("could not create test device"); d3d->Release(); DestroyWindow(wnd); return false;
    }
    IDirect3DSwapChain9 *sc = NULL;
    dev->GetSwapChain(0, &sc);
    void *table[119];                          // IDirect3DDevice9 has 119 functions
    memcpy(table, *(void ***)dev, sizeof table);
    void *present = table[17];
    void *swapPresent = sc ? (*(void ***)sc)[3] : NULL;
    if (sc) sc->Release();
    dev->Release(); d3d->Release(); DestroyWindow(wnd);

    if (MH_Initialize() != MH_OK) { logLine("MinHook init failed"); return false; }
    MH_CreateHook(present, (void *)hkPresent, (void **)&oPresent);
    if (swapPresent) MH_CreateHook(swapPresent, (void *)hkSwapPresent, (void **)&oSwapPresent);
    if (MH_CreateHook(table[42], (void *)hkEndScene, (void **)&oEndScene) != MH_OK) logLine("HUD: could not hook EndScene");
    hookShadows(table);
    logLine(MH_EnableHook(MH_ALL_HOOKS) == MH_OK ? "hooks on" : "hooking failed");
    return true;
}

