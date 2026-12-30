#include "core/render/CrossFade.h"

#include <utility>

#include "core/Log.h"
#include "core/render/ScreenPicture.h"

namespace parallax::render
{
    namespace
    {
        using Microsoft::WRL::ComPtr;

        constexpr float kFadeMs = 180.0f;

        // Quick at first, so that the menu answers at once, and then slowing down.
        float EaseOut(float t)
        {
            return 1.0f - (1.0f - t) * (1.0f - t);
        }
    }

    void CrossFade::Finish(IDirect3DDevice9* device, int page)
    {
        ComPtr<IDirect3DSurface9> screen;
        D3DSURFACE_DESC description{};
        if (failed_ || !device || FAILED(device->GetRenderTarget(0, &screen)) || FAILED(screen->GetDesc(&description)))
        {
            return;
        }
        if (description.Width != screen_.Width || description.Height != screen_.Height || description.Format != screen_.Format)
        {
            Release();
            screen_ = description;
        }

        if (last_ && page_ && page_ != page)
        {
            std::swap(from_, last_);
            since_ = Clock::now();
        }
        page_ = page;
        Draw(device);
        if (!Remember(device, screen.Get()))
        {
            log::Warning("The pages of the menu change without fading: the video card can't copy the frame");
            Release();
            failed_ = true;
        }
    }

    void CrossFade::Draw(IDirect3DDevice9* device)
    {
        if (!since_)
        {
            return;
        }
        const float passed = std::chrono::duration<float, std::milli>(Clock::now() - *since_).count() / kFadeMs;
        if (passed >= 1.0f)
        {
            since_.reset();
            return;
        }
        // Puts every state of the device back afterwards, so RenderWare's own record stays true. Making the record takes
        // long, filling it again does not.
        if (FAILED(gameStates_ ? gameStates_->Capture() : device->CreateStateBlock(D3DSBT_ALL, &gameStates_)))
        {
            return;
        }
        ShowPicture(device, from_.Get(), static_cast<float>(screen_.Width), static_cast<float>(screen_.Height), false,
                    1.0f - EaseOut(passed));
        gameStates_->Apply();
    }

    // Copies the frame within the video card, which takes almost no time. It may be the last one of this page.
    bool CrossFade::Remember(IDirect3DDevice9* device, IDirect3DSurface9* screen)
    {
        if (!last_ && FAILED(device->CreateTexture(screen_.Width, screen_.Height, 1, D3DUSAGE_RENDERTARGET, screen_.Format,
                                                   D3DPOOL_DEFAULT, &last_, nullptr)))
        {
            return false;
        }
        ComPtr<IDirect3DSurface9> copy;
        return SUCCEEDED(last_->GetSurfaceLevel(0, &copy)) &&
               SUCCEEDED(device->StretchRect(screen, nullptr, copy.Get(), nullptr, D3DTEXF_NONE));
    }

    void CrossFade::Release()
    {
        last_.Reset();
        from_.Reset();
        gameStates_.Reset();
        page_.reset();
        since_.reset();
        screen_ = {};
    }
}
