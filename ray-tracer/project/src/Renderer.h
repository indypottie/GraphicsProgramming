#pragma once

#include <atomic>
#include <thread>
#include <vector>

#include "Camera.h"
#include "DataTypes.h"
#include "GeometryBVH.h"
#include "Material.h"

struct SDL_Window;
struct SDL_Surface;

namespace dae
{
    class Scene;

    class Renderer final
    {
    public:
        Renderer(SDL_Window* pWindow);
        ~Renderer() = default;

        Renderer(const Renderer&) = delete;
        Renderer(Renderer&&) noexcept = delete;
        Renderer& operator=(const Renderer&) = delete;
        Renderer& operator=(Renderer&&) noexcept = delete;

        void Render(Scene* pScene);
        bool SaveBufferToImage() const;
        void CheckModeChange();

        void CycleLightingMode();
        void ToggleShadows();

        void CycleMultithreadingMode();

        void PrintFPS(float fps) const;

        //BVH
        void ToggleBVH() { m_UseBVH = !m_UseBVH; }
        bool IsUsingBVH() const { return m_UseBVH; }
        void RebuildBVH(Scene* pScene);

    private:
        enum class LightingMode
        {
            ObservedArea,
            Radiance,
            BRDF,
            Combined
        };


        // keybinds
        void PrintKeyBinds();

        // Rendering methods
        void RenderParallelSTL(Scene* pScene,
            const std::vector<Material*>& materials,
            const std::vector<Light>& lights,
            uint32_t totalPixels,
            float fov,
            const Matrix& cameraToWorld,
            const Vector3& cameraOrigin);

        void RenderParallelThreadPool(Scene* pScene,
            const std::vector<Material*>& materials,
            const std::vector<Light>& lights,
            uint32_t totalPixels,
            float fov,
            const Matrix& cameraToWorld,
            const Vector3& cameraOrigin);

        void RenderPixel(Scene* pScene,
            const std::vector<Material*>& materials,
            const std::vector<Light>& lights,
            uint32_t pixelIndex,
            float fov,
            const Matrix& cameraToWorld,
            const Vector3& cameraOrigin) const;

        uint32_t PackColor(const ColorRGB& color) const;

        // SDL members
        SDL_Window* m_pWindow{};
        SDL_Surface* m_pBuffer{};
        uint32_t* m_pBufferPixels{};

        // Screen dimensions and ratios
        int m_Width{};
        int m_Height{};
        float m_AspectRatio{};
        float m_InvWidth{};
        float m_InvHeight{};

        bool m_ManualThreadPoolMode{ false };

        // Threading
        const uint32_t m_ThreadPool;

        // Thread-safe state variables (using atomics instead of regular variables)
        std::atomic<LightingMode> m_CurrentLightingMode{ LightingMode::Combined };
        std::atomic<bool> m_ShadowsEnabled{ true };
        std::atomic<bool> m_KeyPressed{ false };


        // BVH
        GeometryBVH m_BVH;
        bool m_UseBVH{ false };
        bool m_BVHBuilt{ false };


        // toggles
        bool m_PrintFPS{ false };
    };
}