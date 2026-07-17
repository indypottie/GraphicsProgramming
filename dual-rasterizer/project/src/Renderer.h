#pragma once
#include "Mesh.h"

struct SDL_Window;
struct SDL_Surface;

#include "DataTypes.h"
#include "BaseEffect.h"
#include "VehicleEffect.h"
#include "FireEffect.h"
#include "Camera.h"
#include "Utils.h"

namespace dae
{
	class Renderer final
	{
	public:
		Renderer(SDL_Window* pWindow);
		~Renderer();

		Renderer(const Renderer&) = delete;
		Renderer(Renderer&&) noexcept = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer& operator=(Renderer&&) noexcept = delete;

		void Update(const Timer* pTimer);
		void Render() const;

		// Shared
		void ToggleRasterizer();
		void ToggleRotation();
		void CycleCullingMode();
		void ToggleUniformClearColor();
		void TogglePrintingFPS();
		bool GetShouldPrintFPS() const;

		int GetHeight() const;
		int GetWidth()  const;

		// DirectX
		void ToggleFireFXMesh();
		void CycleTechniques() const;

		// Software
		void CycleShadingMode();
		void ToggleNormalMap();
		void CycleViewMode();
		void ToggleBoundingBoxVisualisation();


		// BONUS
		uint32_t GetTargetRefreshRate() const { return m_TargetRefreshRate; }
		bool IsFrameCapEnabled() const { return m_CapFPS;  }
		void ToggleFrameCap() { m_CapFPS = !m_CapFPS; }

	private:
		//SHARED
		SDL_Window* m_pWindow{};

		int m_Width{};
		int m_Height{};



		bool m_ShouldRotate				{ true };
		bool m_ShouldPrintFPS			{ false };
		bool m_ShouldShowFireFX			{ true };
		bool m_ShouldShowUniformColor	{ false };

		std::unique_ptr<Camera> m_Camera;
		std::unique_ptr<Mesh>	m_VehicleMesh;
		std::unique_ptr<Mesh>	m_FireMesh;

		static void PrintKeyBinds();

		//...

		//DIRECTX
		bool m_IsInitialized{ false };
		bool m_UsingDirectX	{ true	};

		HRESULT InitializeDirectX();

		ID3D11Device*			m_pDevice;
		ID3D11DeviceContext*	m_pDeviceContext;
		IDXGISwapChain*			m_pSwapChain;
		ID3D11Texture2D*		m_pDepthStencilBuffer;
		ID3D11DepthStencilView* m_pDepthStencilView;
		ID3D11Resource*			m_pRenderTargetBuffer;
		ID3D11RenderTargetView* m_pRenderTargetView;

		void InitializeVehicleMesh();
		void InitializeFireFXMesh();
		//...

		//SOFTWARE RASTERIZER
		float*			m_pDepthBufferPixels{};
		SDL_Surface*	m_pFrontBuffer{ nullptr };
		SDL_Surface*	m_pBackBuffer{ nullptr };
		uint32_t*		m_pBackBufferPixels{};
		//...


		// BONUS
		uint32_t GetMonitorRefreshRate() const;

		uint32_t m_TargetRefreshRate{ 60 };
		bool m_CapFPS{ true }; // frame cap is enabled by default
		//...
	};
}
