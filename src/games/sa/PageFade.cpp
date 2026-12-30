#include "games/sa/PageFade.h"

// <d3d9.h> brings in <windows.h>, whose min and max macros would break std::min and std::max.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <plugin.h>
#include <RenderWare.h>

#include "core/render/CrossFade.h"
#include "games/sa/GameLoop.h"

namespace parallax::sa::page_fade
{
    namespace
    {
        // A function-local static, constructed on first use (see Log.cpp for why).
        render::CrossFade& Current()
        {
            static render::CrossFade fade;
            return fade;
        }
    }

    void Install()
    {
        plugin::Events::d3dLostEvent += [] { Release(); };
        game_loop::BeforeExit("freeing the fading of the pages", [] { Release(); });
    }

    void Finish(int page)
    {
        Current().Finish(static_cast<IDirect3DDevice9*>(RwD3D9GetCurrentD3DDevice()), page);
    }

    void Release()
    {
        Current().Release();
    }
}
