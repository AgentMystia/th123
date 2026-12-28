#include "graphics/renderer.h"
#include "graphics/device.h"

#include <string.h>

void CRenderer::SetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE state, DWORD value) {
    device->SetSamplerState(sampler, state, value);
}

void CRenderer::SetFilterMode(FilterMode mode) {
    if (state.filter == mode) {
        return;
    }

    switch (mode) {
    case kFilterPoint:
        SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
        SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
        break;
    case kFilterLinear:
        SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
        break;
    }
    state.filter = mode;
}

void CRenderer::SetBlendMode(BlendMode mode) {
    if (state.blend == mode) {
        return;
    }

    // The high bits select the old mode, the low three bits the requested one.
    // Each transition writes only the D3D states that actually change.
    const int stride = 8;
    switch (state.blend * stride + mode) {
    case kBlendUnknown * stride + kBlendAlpha:
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        // fall through
    case kBlendMultiply * stride + kBlendAlpha:
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        // fall through
    case kBlendAdd * stride + kBlendAlpha:
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        break;
    case kBlendSubtract * stride + kBlendAlpha:
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        break;

    case kBlendUnknown * stride + kBlendAdd:
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        // fall through
    case kBlendMultiply * stride + kBlendAdd:
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        // fall through
    case kBlendAlpha * stride + kBlendAdd:
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        break;
    case kBlendSubtract * stride + kBlendAdd:
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;

    case kBlendUnknown * stride + kBlendSubtract:
    case kBlendMultiply * stride + kBlendSubtract:
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_REVSUBTRACT);
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        break;
    case kBlendAlpha * stride + kBlendSubtract:
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_REVSUBTRACT);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        break;
    case kBlendAdd * stride + kBlendSubtract:
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_REVSUBTRACT);
        break;

    case kBlendUnknown * stride + kBlendMultiply:
    case kBlendSubtract * stride + kBlendMultiply:
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        // fall through
    case kBlendAlpha * stride + kBlendMultiply:
    case kBlendAdd * stride + kBlendMultiply:
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_SRCCOLOR);
        break;
    }
    state.blend = mode;
}

void CRenderer::SetAlpha(bool blend, bool test) {
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, blend);
    device->SetRenderState(D3DRS_ALPHATESTENABLE, test);
    device->SetRenderState(D3DRS_ALPHAREF, 1);
    device->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    state.alpha_blend = blend;
    state.alpha_test = test;
}

void CRenderer::SetDepth(bool test, bool write) {
    device->SetRenderState(D3DRS_ZENABLE, test);
    device->SetRenderState(D3DRS_ZWRITEENABLE, write);
    state.depth_test = test;
    state.depth_write = write;
}

void CRenderer::SetDepthFunc(D3DCMPFUNC func) {
    device->SetRenderState(D3DRS_ZFUNC, func);
    state.depth_func = func;
}

void CRenderer::SetCullMode(D3DCULL mode) {
    if (state.cull == mode) {
        return;
    }

    switch (mode) {
    case D3DCULL_NONE:
        g_GraphicsDevice.device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        break;
    case D3DCULL_CW:
        g_GraphicsDevice.device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
        break;
    case D3DCULL_CCW:
        g_GraphicsDevice.device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
        break;
    }
    state.cull = mode;
}

static __forceinline void RestoreDepth(const RenderState& state) {
    if (!state.depth_test) {
        g_GraphicsDevice.device->SetRenderState(D3DRS_ZENABLE, FALSE);
    }
    if (state.depth_write) {
        g_GraphicsDevice.device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    }
    g_GraphicsDevice.device->SetRenderState(D3DRS_ZFUNC, state.depth_func);
}

void CRenderer::SetStencil(StencilMode mode, unsigned char value) {
    switch (mode) {
    case kStencilClear:
        g_GraphicsDevice.device->Clear(0, 0, D3DCLEAR_STENCIL, 0, 1.0f, value);
        break;
    case kStencilEnable:
        if (value) {
            g_GraphicsDevice.device->SetRenderState(D3DRS_STENCILENABLE, TRUE);
            g_GraphicsDevice.device->SetRenderState(D3DRS_ZENABLE, TRUE);
            g_GraphicsDevice.device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
            g_GraphicsDevice.device->SetRenderState(D3DRS_ZFUNC, D3DCMP_NEVER);
        } else {
            RestoreDepth(state);
            g_GraphicsDevice.device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
        }
        break;
    case kStencilWrite:
        // The forced depth failure writes the mask without writing color.
        g_GraphicsDevice.device->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
        g_GraphicsDevice.device->SetRenderState(D3DRS_STENCILREF, value);
        g_GraphicsDevice.device->SetRenderState(D3DRS_STENCILZFAIL, D3DSTENCILOP_REPLACE);
        break;
    case kStencilTest:
        RestoreDepth(state);
        g_GraphicsDevice.device->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_GREATER);
        g_GraphicsDevice.device->SetRenderState(D3DRS_STENCILREF, value);
        break;
    }
    state.stencil = mode;
    state.stencil_value = value;
}

void CRenderer::OnDeviceReset() {
    for (int i = 0; i < CTextureManager::kStageCount; ++i) {
        g_GraphicsDevice.device->SetTexture(i, 0);
        g_TextureManager.bound[i] = 0;
    }

    // Invalidate the cached modes before replaying the state on the reset device.
    RenderState previous = state;
    memset(&state, 0, sizeof(state));
    present_pending = false;
    SetAlpha(previous.alpha_blend, previous.alpha_test);
    SetDepth(previous.depth_test, previous.depth_write);
    SetDepthFunc(previous.depth_func);
    SetFilterMode(previous.filter);
    SetBlendMode(previous.blend);
    SetCullMode(previous.cull);
    device->SetRenderState(D3DRS_STENCILMASK, 0xff);
    device->Clear(0, 0, D3DCLEAR_STENCIL, 0, 1.0f, 0);
}

void CRenderer::OnDeviceLost() {
    g_TextureManager.Bind(0);
}
