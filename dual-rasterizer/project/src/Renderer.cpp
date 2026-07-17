#include "pch.h"
#include "Renderer.h"

namespace dae {

	Renderer::Renderer(SDL_Window* pWindow) :
		m_pWindow(pWindow)
	{
		//Initialize
		SDL_GetWindowSize(pWindow, &m_Width, &m_Height);
		m_TargetRefreshRate = GetMonitorRefreshRate();

		//Initialize DirectX pipeline
		const HRESULT result = InitializeDirectX();
		if (result == S_OK)
		{
			m_IsInitialized = true;
			std::cout << "DirectX is initialized and ready!\n";

			//create camera
			const Vector3 origin{ 0.f, 0.f, -50.f };
			constexpr float fovAngle{ 45.f };
			const float aspectRatio = static_cast<float>(m_Width) / static_cast<float>(m_Height);

			m_Camera = std::make_unique<Camera>(origin, fovAngle, aspectRatio);

			//Initialize the meshes
			InitializeVehicleMesh();
			InitializeFireFXMesh();
		}
		else
		{
			std::cout << "DirectX initialization failed!\n";
			m_UsingDirectX = false;
		}

		// software init
		m_pFrontBuffer		= SDL_GetWindowSurface(pWindow);
		m_pBackBuffer		= SDL_CreateRGBSurface(0, m_Width, m_Height, 32, 0, 0, 0, 0);
		m_pBackBufferPixels = static_cast<uint32_t*>(m_pBackBuffer->pixels);

		m_pDepthBufferPixels = new float[m_Height * m_Width];

		PrintKeyBinds();
	}

	Renderer::~Renderer()
	{
		if (m_pRenderTargetView)
			m_pRenderTargetView->Release();

		if (m_pRenderTargetBuffer)
			m_pRenderTargetBuffer->Release();

		if (m_pDepthStencilView)
			m_pDepthStencilView->Release();

		if (m_pDepthStencilBuffer)
			m_pDepthStencilBuffer->Release();

		if (m_pSwapChain)
			m_pSwapChain->Release();

		if (m_pDeviceContext)
		{
			m_pDeviceContext->ClearState();
			m_pDeviceContext->Flush();
			m_pDeviceContext->Release();
		}

		if (m_pDevice)
			m_pDevice->Release();

		delete[] m_pDepthBufferPixels;
	}

	void Renderer::Update(const Timer* pTimer)
	{
		const float deltaTime = pTimer->GetElapsed();

		m_Camera->Update(deltaTime);

		if (m_ShouldRotate)
		{
			m_VehicleMesh->RotateObject(90.f, deltaTime);
			m_FireMesh->RotateObject(90.f, deltaTime);
		}
	}


	void Renderer::Render() const
	{
		if (m_UsingDirectX)
		{
			if (!m_IsInitialized)
				return;

			//1. clear RTV & DSV
			float color[4] = { 0.f, 0.f, 0.3f, 1.f };
			if (m_ShouldShowUniformColor)
			{
				color[0] = 0.1f;
				color[1] = 0.1f;
				color[2] = 0.1f;
				color[3] = 1.0f;
			}
			m_pDeviceContext->ClearRenderTargetView(m_pRenderTargetView, color);
			m_pDeviceContext->ClearDepthStencilView(m_pDepthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.f, 0);

			//2. set pipline + invoke draw calls (=render)
			m_VehicleMesh->Render(m_pDeviceContext, m_Camera.get());

			if (m_ShouldShowFireFX) m_FireMesh->Render(m_pDeviceContext, m_Camera.get());

			//3. present backbuffer (swap)
			m_pSwapChain->Present(0, 0);
		}
		else
		{
			m_VehicleMesh->Render(m_pDepthBufferPixels, m_pFrontBuffer, m_pBackBuffer, m_pBackBufferPixels, m_pWindow, m_Camera.get(), m_Width, m_Height);
		}


	}

	void Renderer::ToggleRasterizer()
	{
		m_UsingDirectX = !m_UsingDirectX;
		m_UsingDirectX ? std::cout << "\033[33m**(SHARED) Rasterizer Mode = HARDWARE\033[0m\n" : std::cout << "\033[33m**(SHARED) Rasterizer Mode = SOFTWARE\033[0m\n";
	}

	void Renderer::ToggleRotation()
	{
		m_ShouldRotate = !m_ShouldRotate;

		m_ShouldRotate ? std::cout << "\033[33m**(SHARED) Vehicle Rotation ON\033[0m\n" : std::cout << "\033[33m**(SHARED) Vehicle Rotation OFF\033[0m\n";
	}

	void Renderer::CycleCullingMode()
	{
		m_VehicleMesh->CycleCullingMode();
	}

	void Renderer::ToggleUniformClearColor()
	{
		m_VehicleMesh->ToggleUniformColor();

		m_ShouldShowUniformColor = !m_ShouldShowUniformColor;
		m_ShouldShowUniformColor ? std::cout << "\033[33m**(SHARED) Uniform ClearColor ON\033[0m\n" : std::cout << "\033[33m**(SHARED) Uniform ClearColor OFF\033[0m\n";
		
	}

	void Renderer::TogglePrintingFPS()
	{
		m_ShouldPrintFPS = !m_ShouldPrintFPS;

		m_ShouldPrintFPS ? std::cout << "\033[33m**(SHARED) Print FPS ON\033[0m\n" : std::cout << "\033[33m**(SHARED) Print FPS OFF\033[0m\n";
	}

	bool Renderer::GetShouldPrintFPS() const
	{
		return m_ShouldPrintFPS;
	}

	int Renderer::GetHeight() const
	{
		return m_Height;
	}

	int Renderer::GetWidth() const
	{
		return m_Width;
	}

	void Renderer::ToggleFireFXMesh()
	{
		if (!m_UsingDirectX) return;

		m_ShouldShowFireFX = !m_ShouldShowFireFX;

		m_ShouldShowFireFX ? std::cout << "\033[32m**(HARDWARE) FireFX ON\033[0m\n" : std::cout << "\033[32m**(HARDWARE) FireFX OFF\033[0m\n";
	}

	void Renderer::CycleTechniques() const
	{
		if (!m_UsingDirectX) return;
		m_VehicleMesh->CycleTechniques();
		m_FireMesh->CycleTechniques();
	}

	void Renderer::CycleShadingMode()
	{
		if (m_UsingDirectX) return;
		m_VehicleMesh->CycleShadingMode();
	}

	void Renderer::ToggleNormalMap()
	{
		if (m_UsingDirectX) return;
		m_VehicleMesh->ToggleNormalMap();
	}

	void Renderer::CycleViewMode()
	{
		if (m_UsingDirectX) return;
		m_VehicleMesh->ToggleDepthBufferVisualization();
	}

	void Renderer::ToggleBoundingBoxVisualisation()
	{
		if (m_UsingDirectX) return;
		m_VehicleMesh->ToggleBoundingBoxVisualization();
	}

	void Renderer::PrintKeyBinds()
	{
		std::cout << "\033[33m[Key Bindings - SHARED]\033[0m\n";
		std::cout << "\033[33m   [F1]  Toggle Rasterizer Mode (HARDWARE/SOFTWARE)\033[0m\n";
		std::cout << "\033[33m   [F2]  Toggle Vehicle Rotation (ON/OFF)\033[0m\n";
		std::cout << "\033[33m   [F9]  Cycle CullMode (BACK/FRONT/NONE)\033[0m\n";
		std::cout << "\033[33m   [F10] Toggle Uniform ClearColor (ON/OFF)\033[0m\n";
		std::cout << "\033[33m   [F11] Toggle Print FPS (ON/OFF)\033[0m\n\n";

		std::cout << "\033[32m[Key Bindings - HARDWARE]\033[0m\n";
		std::cout << "\033[32m   [F3]  Toggle FireFX (ON/OFF)\033[0m\n";
		std::cout << "\033[32m   [F4]  Cycle Sampler State (POINT/LINEAR/ANISOTROPIC)\033[0m\n\n";

		std::cout << "\033[35m[Key Bindings - SOFTWARE]\033[0m\n";
		std::cout << "\033[35m   [F5]  Cycle Shading Mode (COMBINED/OBSERVED_AREA/DIFFUSE/SPECULAR)\033[0m\n";
		std::cout << "\033[35m   [F6]  Toggle NormalMap (ON/OFF)\033[0m\n";
		std::cout << "\033[35m   [F7]  Toggle DepthBuffer Visualization (ON/OFF)\033[0m\n";
		std::cout << "\033[35m   [F8]  Toggle BoundingBox Visualization (ON/OFF)\033[0m\n\n";

		std::cout << "\033[36m[Key Bindings - BONUS]\033[0m\n";
		std::cout << "\033[36m   [1]   Toggle Frame Cap (ON/OFF)\033[0m\n\n";
	}

	HRESULT Renderer::InitializeDirectX()
	{
		/// create device and device context

		D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_1;
		uint32_t createDeviceFlags = 0;

#if defined(DEBUG) || defined(_DEBUG)
		createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

		HRESULT result = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, 0, createDeviceFlags, &featureLevel, 1, D3D11_SDK_VERSION, &m_pDevice, nullptr, &m_pDeviceContext);

		if (FAILED(result))
			return result;

		// create factory 
		IDXGIFactory1* pDXGIFactory{};
		result = CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&pDXGIFactory));

		if (FAILED(result))
			return result;

		// Create Swapchain
		DXGI_SWAP_CHAIN_DESC swapChainDesc{};
		swapChainDesc.BufferDesc.Width = m_Width;
		swapChainDesc.BufferDesc.Height = m_Height;
		swapChainDesc.BufferDesc.RefreshRate.Numerator = 1;
		swapChainDesc.BufferDesc.RefreshRate.Denominator = 60;
		swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
		swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
		swapChainDesc.SampleDesc.Count = 1;
		swapChainDesc.SampleDesc.Quality = 0;
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapChainDesc.BufferCount = 1;
		swapChainDesc.Windowed = true;
		swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
		swapChainDesc.Flags = 0;


		// get handle (HWND)
		SDL_SysWMinfo sysWMInfo{};
		SDL_GetVersion(&sysWMInfo.version);
		SDL_GetWindowWMInfo(m_pWindow, &sysWMInfo);
		swapChainDesc.OutputWindow = sysWMInfo.info.win.window;

		//create swapchain
		result = pDXGIFactory->CreateSwapChain(m_pDevice, &swapChainDesc, &m_pSwapChain);

		//prevent hidden resource leak
		pDXGIFactory->Release();

		if (FAILED(result))
			return result;

		// create depthstencil & depthstencilview
		D3D11_TEXTURE2D_DESC depthStencilDesc{};
		depthStencilDesc.Width = m_Width;
		depthStencilDesc.Height = m_Height;
		depthStencilDesc.MipLevels = 1;
		depthStencilDesc.ArraySize = 1;
		depthStencilDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		depthStencilDesc.SampleDesc.Count = 1;
		depthStencilDesc.SampleDesc.Quality = 0;
		depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
		depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
		depthStencilDesc.CPUAccessFlags = 0;
		depthStencilDesc.MiscFlags = 0;


		// View
		D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc{};
		depthStencilViewDesc.Format = depthStencilDesc.Format;
		depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
		depthStencilViewDesc.Texture2D.MipSlice = 0;

		result = m_pDevice->CreateTexture2D(&depthStencilDesc, nullptr, &m_pDepthStencilBuffer);
		if (FAILED(result))
			return result;

		result = m_pDevice->CreateDepthStencilView(m_pDepthStencilBuffer, &depthStencilViewDesc, &m_pDepthStencilView);
		if (FAILED(result))
			return result;



		// Create RenderTarget (RT) & RenderTargetView (RTV)
		result = m_pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&m_pRenderTargetBuffer));
		if (FAILED(result))
			return result;

		// View
		result = m_pDevice->CreateRenderTargetView(m_pRenderTargetBuffer, nullptr, &m_pRenderTargetView);
		if (FAILED(result))
			return result;

		// Bind RTV & DSV to Output Merger Stage
		m_pDeviceContext->OMSetRenderTargets(1, &m_pRenderTargetView, m_pDepthStencilView);

		//6. Set Viewport
		D3D11_VIEWPORT viewport{};
		viewport.Width = static_cast<float>(m_Width);
		viewport.Height = static_cast<float>(m_Height);

		viewport.TopLeftX = 0.f;
		viewport.TopLeftY = 0.f;
		viewport.MinDepth = 0.f;
		viewport.MaxDepth = 1.f;

		m_pDeviceContext->RSSetViewports(1, &viewport);

		return S_OK;
	}

	void Renderer::InitializeVehicleMesh()
	{
		std::vector<Vertex> vertices{};
		std::vector<uint32_t> indices{};

		Utils::ParseOBJ("resources/vehicle.obj", vertices, indices);

		std::unique_ptr<BaseEffect> vehicleEffect = std::make_unique<VehicleEffect>(m_pDevice, L"Resources/PosCol3D.fx");


		m_VehicleMesh = std::make_unique<Mesh>(m_pDevice, vertices, indices, std::move(vehicleEffect), "resources/vehicle_diffuse.png", "resources/vehicle_normal.png", "resources/vehicle_specular.png", "resources/vehicle_gloss.png");

	}

	void Renderer::InitializeFireFXMesh()
	{
		std::vector<Vertex> vertices{};
		std::vector<uint32_t> indices{};

		Utils::ParseOBJ("resources/fireFX.obj", vertices, indices);

		std::unique_ptr<BaseEffect> fireEffect = std::make_unique<FireEffect>(m_pDevice, L"Resources/FireShader.fx");


		m_FireMesh = std::make_unique<Mesh>(m_pDevice, vertices, indices, std::move(fireEffect), "resources/fireFX_diffuse.png");
	}

	uint32_t Renderer::GetMonitorRefreshRate() const
	{
		SDL_SysWMinfo sysWMInfo{};
		SDL_VERSION(&sysWMInfo.version);
		SDL_GetWindowWMInfo(m_pWindow, &sysWMInfo);

		MONITORINFOEX monitorInfo{};
		monitorInfo.cbSize = sizeof(MONITORINFOEX);

		HMONITOR hMonitor = MonitorFromWindow(sysWMInfo.info.win.window, MONITOR_DEFAULTTOPRIMARY);
		if (GetMonitorInfo(hMonitor, &monitorInfo))
		{
			DEVMODE devMode{};
			devMode.dmSize = sizeof(DEVMODE);

			if (EnumDisplaySettings(monitorInfo.szDevice, ENUM_CURRENT_SETTINGS, &devMode))
			{
				return devMode.dmDisplayFrequency;
			}
		}
		return 60; // Default fallback
	}
}
