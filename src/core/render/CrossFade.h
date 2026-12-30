// Lets one page of a screen melt into the next, whatever they show: texts, a 3D map or a model.
//
// The pages themselves know nothing of it. Each one draws itself completely from its first frame on, and the last frame of
// the page before lies over it and fades out. What both pages have in common, such as the background, stands still.
//
//     DrawPage();
//     fade.Finish(device, pageNumber); // in every frame, when everything is drawn

#pragma once

#include <d3d9.h>
#include <wrl/client.h>

#include <chrono>
#include <optional>

namespace parallax::render
{
    class CrossFade
    {
    public:
        // `page` is any number that tells the pages apart. As soon as it changes, the fading starts.
        void Finish(IDirect3DDevice9* device, int page);

        // Forgets the last page, and frees everything on the video card. Call it when the screen closes, so that it doesn't
        // open with a picture of the last time, and before Direct3D restarts, which fails otherwise.
        void Release();

    private:
        using Clock = std::chrono::steady_clock;

        void Draw(IDirect3DDevice9* device);
        bool Remember(IDirect3DDevice9* device, IDirect3DSurface9* screen);

        D3DSURFACE_DESC screen_{};
        Microsoft::WRL::ComPtr<IDirect3DTexture9> last_; // the last frame, as it was on the screen
        Microsoft::WRL::ComPtr<IDirect3DTexture9> from_; // the last frame of the page before
        Microsoft::WRL::ComPtr<IDirect3DStateBlock9> gameStates_;
        std::optional<int> page_;
        std::optional<Clock::time_point> since_; // while it fades
        bool failed_ = false;
    };
}
