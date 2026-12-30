// Fills the screen with a picture that is already on the video card, straight through Direct3D.
//
// RenderWare can only draw its own textures. Painter::DrawImage is for those.

#pragma once

#include <d3d9.h>

namespace parallax::render
{
    // Pixel by pixel if the picture has the size of the screen, `stretched` with soft edges otherwise. What is behind it
    // shows through where `opacity` is below 1; the picture's own alpha doesn't count.
    //
    // Changes many states of the device: keep them in a state block, or RenderWare's own record of them is wrong afterwards.
    void ShowPicture(IDirect3DDevice9* device, IDirect3DTexture9* picture, float width, float height, bool stretched,
                     float opacity = 1.0f);
}
