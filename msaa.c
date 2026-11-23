/*
 * EE2K Renderer stage 5 - anti-aliasing (Direct3D 11 backend).
 *
 * The 3D part of a frame is drawn into a multisampled colour target with its own multisampled
 * depth buffer (and multisampled depth / normal targets for the stage 3 shadow pass):
 *  - a section starts at the first 3D (perspective) draw: the game's back buffer is copied into
 *    the multisampled target first, so everything the game drew before is kept
 *  - every draw of the section goes there, 2D health bars and the second 3D pass (water) too, so
 *    they all depth-test against the same multisampled depth buffer
 *  - the section ends when the game touches the back buffer any other way (blits, the cursor,
 *    GDI text, a lock) or presents: the samples are averaged back into the back buffer
 * The HUD, the cursor and the text are drawn after that, on the normal back buffer, so they stay
 * pixel-sharp. The depth of the scene stays in the multisampled depth buffer from one section to
 * the next; the game's depth clears clear it as well.
 *
 * Alpha-tested leaves are cut out of their textures, which multisampling alone does not smooth;
 * with AlphaToCoverage=1 their alpha edge is turned into partial sample coverage instead.
 */
#include "d3d11_backend.h"

int g_msaa;                                   /* active sample count, 0 = off */
static int s_active;

void msaa_release(void)
{
    s_active = 0;
    SAFE_RELEASE(G.ms_rtv); SAFE_RELEASE(G.ms_rt);
    SAFE_RELEASE(G.ms_dsv); SAFE_RELEASE(G.ms_ds);
}

static int supported(DXGI_FORMAT f, int n)
{
    UINT q = 0;
    return SUCCEEDED(ID3D11Device_CheckMultisampleQualityLevels(G.dev, f, (UINT)n, &q)) && q > 0;
}

/* after the back buffer exists: the multisampled targets of the same size */
void msaa_set_mode(int w, int h)
{
    msaa_release();
    g_msaa = 0;
    int n = cfg.msaa;
    if (n < 2) return;
    if (n > 8) n = 8;
    for (; n >= 2; n /= 2) {
        if (!supported(DXGI_FORMAT_B8G8R8A8_UNORM, n) || !supported(DXGI_FORMAT_D24_UNORM_S8_UINT, n)) continue;
        if ((cfg.shadows || cfg.ao) && (!supported(DXGI_FORMAT_R32_FLOAT, n) || !supported(DXGI_FORMAT_R8G8B8A8_SNORM, n)))
            continue;
        break;
    }
    if (n < 2) { ee_log("anti-aliasing: the graphics card offers no multisampling here: off"); return; }
    D3D11_TEXTURE2D_DESC td = { (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { (UINT)n, 0 }, D3D11_USAGE_DEFAULT,
                                D3D11_BIND_RENDER_TARGET, 0, 0 };
    D3D11_TEXTURE2D_DESC dd = td;
    dd.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dd.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    if (FAILED(ID3D11Device_CreateTexture2D(G.dev, &td, NULL, &G.ms_rt)) ||
        FAILED(ID3D11Device_CreateRenderTargetView(G.dev, (ID3D11Resource *)G.ms_rt, NULL, &G.ms_rtv)) ||
        FAILED(ID3D11Device_CreateTexture2D(G.dev, &dd, NULL, &G.ms_ds)) ||
        FAILED(ID3D11Device_CreateDepthStencilView(G.dev, (ID3D11Resource *)G.ms_ds, NULL, &G.ms_dsv))) {
        ee_log("anti-aliasing: %dx targets failed (out of video memory?): off", n);
        msaa_release();
        return;
    }
    g_msaa = n;
    ID3D11DeviceContext_ClearDepthStencilView(G.ctx, G.ms_dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    if (n != cfg.msaa) ee_log("anti-aliasing: %dx (%dx is not available here)", n, cfg.msaa);
    else ee_log("anti-aliasing: %dx multisampling%s", n, cfg.a2c ? ", alpha to coverage" : "");
}

int msaa_active(void) { return s_active; }

/* the colour target the device draws into right now */
ID3D11RenderTargetView *active_rtv(void) { return s_active ? G.ms_rtv : G.rtv; }

/* first 3D draw of a section: start from what the game's back buffer holds */
void msaa_begin(void)
{
    if (!g_msaa || s_active) return;
    RECT full = { 0, 0, G.rt_w, G.rt_h };
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 1, &G.ms_rtv, NULL);
    quad_draw(G.rt_srv, &full, NULL, G.rt_w, G.rt_h, 0, G.rt_w, G.rt_h, NULL);
    ID3D11ShaderResourceView *none = NULL;
    ID3D11DeviceContext_PSSetShaderResources(G.ctx, 0, 1, &none);
    s_active = 1;
    device_invalidate_rt();
}

/* the game needs its back buffer: average the samples into it */
void msaa_end(void)
{
    if (!s_active) return;
    s_active = 0;
    ID3D11DeviceContext_OMSetRenderTargets(G.ctx, 0, NULL, NULL);
    ID3D11DeviceContext_ResolveSubresource(G.ctx, (ID3D11Resource *)G.rt, 0, (ID3D11Resource *)G.ms_rt, 0,
                                           DXGI_FORMAT_B8G8R8A8_UNORM);
    device_invalidate_rt();
}
