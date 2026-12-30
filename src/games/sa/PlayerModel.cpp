#include "games/sa/PlayerModel.h"

// <d3d9.h> brings in <windows.h>, whose min and max macros would break std::min and std::max.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <plugin.h>
#include <CAnimManager.h>
#include <CBaseModelInfo.h>
#include <CClothes.h>
#include <CModelInfo.h>
#include <CPlayerPed.h>
#include <CScene.h>
#include <CVector.h>
#include <RenderWare.h>
#include <common.h>
#include <ePedAnims.h>

#include <d3d9.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/Log.h"

namespace parallax::sa::player_model
{
    namespace
    {
        constexpr int kPlayerIndex = 0; // the model of CJ; a mod may give the player another one

        // void CPed::ShoulderBoneRotation(RpClump*): CJ's body has two bones that no animation moves. They hold his
        // shoulders between the chest and the arms, and the game puts them there in every frame. (In plugin-sdk it is a
        // function of a pedestrian, but it takes nothing except the model.)
        constexpr std::uintptr_t kPlaceShoulders = 0x5DF560;

        // How far a standing character reaches from the middle of its model, in meters.
        constexpr float kAbove = 0.95f;
        constexpr float kBelow = 1.03f;

        // Turned a little towards the list beside it.
        constexpr float kFirstAngle = 0.35f;

        struct State
        {
            RpClump* clump = nullptr;
            bool isCj = false;
            float angle = kFirstAngle;
        };

        // Ready before any code runs, so it can't be reset after Install() (see Panorama.cpp for how that happens).
        constinit State gState;

        CVector Cross(const CVector& a, const CVector& b)
        {
            return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
        }

        CVector Scaled(const CVector& vector, float factor)
        {
            return {vector.x * factor, vector.y * factor, vector.z * factor};
        }

        CVector Sum(const CVector& a, const CVector& b, const CVector& c)
        {
            return {a.x + b.x + c.x, a.y + b.y + c.y, a.z + b.z + c.z};
        }

        RwV3d ToRenderWare(const CVector& vector)
        {
            return {vector.x, vector.y, vector.z};
        }

        // What the camera sees, in its own directions. RenderWare's cameras have their "right" on the left.
        struct Eye
        {
            CVector place;
            CVector right;
            CVector up;
            CVector ahead;
        };

        Eye LookFrom(RwCamera* camera)
        {
            const RwMatrix& matrix = *RwFrameGetMatrix(RwCameraGetFrame(camera));
            Eye eye;
            eye.place = {matrix.pos.x, matrix.pos.y, matrix.pos.z};
            eye.up = {matrix.up.x, matrix.up.y, matrix.up.z};
            eye.ahead = {matrix.at.x, matrix.at.y, matrix.at.z};
            eye.right = Cross(eye.ahead, eye.up);
            return eye;
        }

        // Puts the model in front of the camera, wherever that is. The camera stays as the game has left it.
        void Place(const Eye& eye, RwCamera* camera, const render::Canvas& canvas, const render::Rect& area)
        {
            const float metersPerUnit = (kAbove + kBelow) / area.Height();
            // The view window is half of what the camera sees at a distance of one meter.
            const float distance = metersPerUnit * canvas.Height() * 0.5f / camera->viewWindow.y;
            const float toRight = ((area.left + area.right) * 0.5f - canvas.Width() * 0.5f) * metersPerUnit;
            const float upwards = (canvas.Height() * 0.5f - area.top) * metersPerUnit - kAbove;
            const CVector offset = Sum(Scaled(eye.ahead, distance), Scaled(eye.right, toRight), Scaled(eye.up, upwards));

            // Towards the camera, but upright, and then turned.
            const float length = std::hypot(distance, toRight);
            const CVector forth = Sum(Scaled(eye.ahead, -distance / length), Scaled(eye.right, -toRight / length), {});
            const CVector side = Cross(eye.up, forth);
            const CVector forward = Sum(Scaled(forth, std::cos(gState.angle)), Scaled(side, std::sin(gState.angle)), {});

            RwFrame* frame = RpClumpGetFrame(gState.clump);
            RwMatrix* matrix = RwFrameGetMatrix(frame);
            matrix->right = ToRenderWare(Cross(forward, eye.up));
            matrix->up = ToRenderWare(forward); // the game's models look along this one
            matrix->at = ToRenderWare(eye.up);
            matrix->pos = ToRenderWare(Sum(eye.place, offset, {}));
            RwMatrixUpdate(matrix);
            RwFrameUpdateObjects(frame);
        }

        // The game may show more or less from left to right than fits the shape of the screen, for example the picture of a
        // 4:3 screen on a wide one. In the world nobody minds, but here CJ would look squeezed or fat, and stand in another
        // place. So the bones, which are in the world, move apart or together as seen from the camera.
        void Widen(RpHAnimHierarchy* skeleton, const Eye& eye, float factor)
        {
            const auto widen = [&eye, factor](RwV3d& vector, const CVector& from)
            {
                const float toRight = (vector.x - from.x) * eye.right.x + (vector.y - from.y) * eye.right.y +
                                      (vector.z - from.z) * eye.right.z;
                vector = ToRenderWare(Sum({vector.x, vector.y, vector.z}, Scaled(eye.right, toRight * (factor - 1.0f)), {}));
            };
            RwMatrix* bones = RpHAnimHierarchyGetMatrixArray(skeleton);
            for (int i = 0; i < skeleton->numNodes; ++i)
            {
                widen(bones[i].right, {});
                widen(bones[i].up, {});
                widen(bones[i].at, {});
                widen(bones[i].pos, eye.place);
                RwMatrixUpdate(&bones[i]);
            }
        }

        void Move(const Eye& eye, RwCamera* camera, const render::Canvas& canvas, float seconds)
        {
            RpAnimBlendClumpUpdateAnimations(gState.clump, seconds);
            RpHAnimHierarchy* skeleton = GetAnimHierarchyFromSkinClump(gState.clump);
            RpHAnimHierarchyUpdateMatrices(skeleton);
            if (gState.isCj)
            {
                plugin::Call<kPlaceShoulders, RpClump*>(gState.clump);
            }
            Widen(skeleton, eye, camera->viewWindow.x / camera->viewWindow.y * canvas.Height() / canvas.Width());
        }

        // Lights of its own, because it may be night in the world: a warm one from the front, and a green one from behind,
        // which sets the shape off from the background. The game sets its own lights again in every frame.
        void SetLights(const Eye& eye)
        {
            RwRGBAReal ambient{0.5f, 0.5f, 0.5f, 1.0f};
            SetAmbientColours(&ambient);
            DeActivateDirectional();
            RemoveExtraDirectionalLights(Scene.m_pWorld);
            const auto add = [&eye](float right, float up, float ahead, float red, float green, float blue)
            {
                const float length = std::sqrt(right * right + up * up + ahead * ahead);
                const CVector from = Sum(Scaled(eye.right, right / length), Scaled(eye.up, up / length),
                                         Scaled(eye.ahead, ahead / length));
                AddAnExtraDirectionalLight(Scene.m_pWorld, from.x, from.y, from.z, red, green, blue);
            };
            add(-0.5f, 0.6f, -0.8f, 0.8f, 0.77f, 0.7f);
            add(0.8f, 0.3f, 0.6f, 0.3f, 0.42f, 0.3f);
        }

        void ResetLights()
        {
            RemoveExtraDirectionalLights(Scene.m_pWorld);
            SetAmbientColours();
        }

        void SetStates()
        {
            // The menu draws nothing with depth, but another mod may have.
            if (auto* device = static_cast<IDirect3DDevice9*>(RwD3D9GetCurrentD3DDevice()))
            {
                device->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
            }
            DefinedState();
            const auto set = [](RwRenderState state, std::intptr_t value)
            { RwRenderStateSet(state, reinterpret_cast<void*>(value)); };
            set(rwRENDERSTATEZTESTENABLE, TRUE);
            set(rwRENDERSTATEZWRITEENABLE, TRUE);
            set(rwRENDERSTATEFOGENABLE, FALSE);
            set(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
            set(rwRENDERSTATEVERTEXALPHAENABLE, TRUE);
            set(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
            set(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
            set(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
        }

        void DestroyClump(RpClump* clump)
        {
            // As the game does it for a pedestrian (CEntity::DeleteRwObject).
            RpClumpForAllAtomics(clump, AtomicRemoveAnimFromSkinCB, nullptr);
            RpClumpDestroy(clump);
        }
    }

    bool Create()
    {
        Destroy();
        const CPlayerPed* player = FindPlayerPed();
        CBaseModelInfo* model = player ? CModelInfo::GetModelInfo(player->m_nModelIndex) : nullptr;
        if (!model || !model->m_pRwObject || RwObjectGetType(model->m_pRwObject) != rpCLUMP)
        {
            log::Warning("The CJ tab: the player has no model to show");
            return false;
        }
        auto* clump = reinterpret_cast<RpClump*>(model->CreateInstance());
        if (!clump)
        {
            log::Warning("The CJ tab: the game couldn't copy model {}", player->m_nModelIndex);
            return false;
        }
        if (!GetAnimHierarchyFromSkinClump(clump))
        {
            log::Warning("The CJ tab: model {} has no skeleton", player->m_nModelIndex);
            RpClumpDestroy(clump);
            return false;
        }
        // What CPed::SetModelIndex does with a new pedestrian. CJ stands in another way when he is fat or strong.
        RpAnimBlendClumpInit(clump);
        const bool isCj = player->m_nModelIndex == kPlayerIndex;
        const int group = isCj ? CClothes::GetDefaultPlayerMotionGroup() : static_cast<int>(player->m_nAnimGroup);
        CAnimManager::AddAnimation(clump, group, PED_ANIM_IDLE_STANCE);
        gState = {.clump = clump, .isCj = isCj};
        return true;
    }

    void Destroy()
    {
        if (gState.clump)
        {
            DestroyClump(gState.clump);
            gState.clump = nullptr;
        }
    }

    bool Exists()
    {
        return gState.clump != nullptr;
    }

    void Turn(float angle)
    {
        gState.angle += angle;
    }

    void Draw(const render::Canvas& canvas, const render::Rect& area, float seconds)
    {
        RwCamera* camera = Scene.m_pCamera;
        if (!gState.clump || !camera || !Scene.m_pWorld || camera->viewWindow.y <= 0.0f)
        {
            return;
        }
        const Eye eye = LookFrom(camera);
        Place(eye, camera, canvas, area);
        Move(eye, camera, canvas, std::clamp(seconds, 0.0f, 0.1f));
        SetStates();
        SetLights(eye);
        RpClumpRender(gState.clump);
        ResetLights();
        DefinedState2d();
    }
}
