#include "core/render/ScreenPicture.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace parallax::render
{
    void ShowPicture(IDirect3DDevice9* device, IDirect3DTexture9* picture, float width, float height, bool stretched,
                     float opacity)
    {
        struct Corner
        {
            float x, y, z, w;
            std::uint32_t color;
            float u, v;
        };
        const auto alpha = static_cast<std::uint32_t>(std::lround(std::clamp(opacity, 0.0f, 1.0f) * 255.0f));
        const std::uint32_t color = alpha << 24 | 0x00FFFFFFu;
        const bool transparent = alpha < 255;
        // Direct3D 9 counts pixels from their middle, and points of a picture from their corner.
        const float right = width - 0.5f;
        const float bottom = height - 0.5f;
        const Corner corners[] = {{-0.5f, -0.5f, 0.0f, 1.0f, color, 0.0f, 0.0f},
                                  {right, -0.5f, 0.0f, 1.0f, color, 1.0f, 0.0f},
                                  {-0.5f, bottom, 0.0f, 1.0f, color, 0.0f, 1.0f},
                                  {right, bottom, 0.0f, 1.0f, color, 1.0f, 1.0f}};
        const std::pair<D3DRENDERSTATETYPE, DWORD> states[] = {
            {D3DRS_ZENABLE, D3DZB_FALSE},        {D3DRS_ZWRITEENABLE, FALSE},
            {D3DRS_ALPHATESTENABLE, FALSE},      {D3DRS_ALPHABLENDENABLE, transparent ? TRUE : FALSE},
            {D3DRS_SRCBLEND, D3DBLEND_SRCALPHA}, {D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA},
            {D3DRS_BLENDOP, D3DBLENDOP_ADD},     {D3DRS_SEPARATEALPHABLENDENABLE, FALSE},
            {D3DRS_CULLMODE, D3DCULL_NONE},      {D3DRS_FILLMODE, D3DFILL_SOLID},
            {D3DRS_FOGENABLE, FALSE},            {D3DRS_STENCILENABLE, FALSE},
            {D3DRS_SCISSORTESTENABLE, FALSE},    {D3DRS_CLIPPLANEENABLE, 0},
            {D3DRS_COLORWRITEENABLE, 0x0F},      {D3DRS_SRGBWRITEENABLE, FALSE},
            {D3DRS_WRAP0, 0},                    {D3DRS_MULTISAMPLEMASK, 0xFFFFFFFF},
        };
        for (const auto& [state, value] : states)
        {
            device->SetRenderState(state, value);
        }
        constexpr std::pair<D3DTEXTURESTAGESTATETYPE, DWORD> kStageStates[] = {
            {D3DTSS_COLOROP, D3DTOP_SELECTARG1}, {D3DTSS_COLORARG1, D3DTA_TEXTURE},
            {D3DTSS_ALPHAOP, D3DTOP_SELECTARG1}, {D3DTSS_ALPHAARG1, D3DTA_DIFFUSE},
            {D3DTSS_TEXCOORDINDEX, 0},           {D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE},
            {D3DTSS_RESULTARG, D3DTA_CURRENT},
        };
        for (const auto& [state, value] : kStageStates)
        {
            device->SetTextureStageState(0, state, value);
        }
        const DWORD filter = stretched ? D3DTEXF_LINEAR : D3DTEXF_POINT;
        const std::pair<D3DSAMPLERSTATETYPE, DWORD> samplerStates[] = {
            {D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP}, {D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP},
            {D3DSAMP_MAGFILTER, filter},           {D3DSAMP_MINFILTER, filter},
            {D3DSAMP_MIPFILTER, D3DTEXF_NONE},     {D3DSAMP_SRGBTEXTURE, FALSE},
        };
        for (const auto& [state, value] : samplerStates)
        {
            device->SetSamplerState(0, state, value);
        }
        device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        device->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        device->SetVertexShader(nullptr);
        device->SetPixelShader(nullptr);
        device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
        device->SetTexture(0, picture);
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, corners, sizeof(Corner));
    }
}
