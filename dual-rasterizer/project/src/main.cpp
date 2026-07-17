#include "pch.h"

#if defined(_DEBUG)
#include "vld.h"
#endif

#undef main
#include <chrono>
#include <thread>

#include "Renderer.h"

using namespace dae;

void ShutDown(SDL_Window* pWindow)
{
	SDL_DestroyWindow(pWindow);
	SDL_Quit();
}

int main(int argc, char* args[])
{
	//Unreferenced parameters
	(void)argc;
	(void)args;

	//Create window + surfaces
	SDL_Init(SDL_INIT_VIDEO);

	const uint32_t width = 640;
	const uint32_t height = 480;

	SDL_Window* pWindow = SDL_CreateWindow(
		"Dual Rasterizer - **Indy Pottie(2DAE11)",
		SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED,
		width, height, 0);

	if (!pWindow)
		return 1;

	//Initialize "framework"
	const auto pTimer = new Timer();
	const auto pRenderer = new Renderer(pWindow);

	//Start loop
	pTimer->Start();
	float printTimer = 0.f;
	bool isLooping = true;

	const float targetFrameTime = 1.0f / static_cast<float>(pRenderer->GetTargetRefreshRate());

	while (isLooping)
	{
		//--------- Get input events ---------
		SDL_Event e;
		while (SDL_PollEvent(&e))
		{
			switch (e.type)
			{
			case SDL_QUIT:
				isLooping = false;
				break;
			case SDL_KEYUP:
				if (e.key.keysym.scancode == SDL_SCANCODE_F1)
				{
					pRenderer->ToggleRasterizer();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F2)
				{
					pRenderer->ToggleRotation();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F9)
				{
					pRenderer->CycleCullingMode();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F4)
				{
					pRenderer->CycleTechniques();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F11)
				{
					pRenderer->TogglePrintingFPS();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F3)
				{
					pRenderer->ToggleFireFXMesh();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F10)
				{
					pRenderer->ToggleUniformClearColor();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F5)
				{
					pRenderer->CycleShadingMode();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F6)
				{
					pRenderer->ToggleNormalMap();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F7)
				{
					pRenderer->CycleViewMode();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F8)
				{
					pRenderer->ToggleBoundingBoxVisualisation();
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_1)
				{
					pRenderer->ToggleFrameCap();
					std::cout << "\033[36m**(BONUS) Frame Cap = " << (pRenderer->IsFrameCapEnabled() ? "ENABLED" : "DISABLED") << " \033[0m\n";
				}
				break;
			default: ;
			}
		}

		//--------- Update ---------
		pRenderer->Update(pTimer);

		//--------- Render ---------
		pRenderer->Render();

		//--------- frame cap using timer ---------
		pTimer->Update();

		if (pRenderer->IsFrameCapEnabled())
		{
			// Save the start of the frame
			const uint64_t startTime = SDL_GetPerformanceCounter();

			// Sleep for rough portion
			float elapsedTime = pTimer->GetElapsed();
			float sleepTime = targetFrameTime - elapsedTime;

			if (sleepTime > 0.0f)
			{
				float sleepPortion = sleepTime * 0.9f;
				std::this_thread::sleep_for(std::chrono::duration<float>(sleepPortion));
			}

			// Now spin until enough time passed
			while (true)
			{
				uint64_t now = SDL_GetPerformanceCounter();
				float deltaSinceStart = static_cast<float>(now - startTime) * pTimer->GetSecondsPerCount();

				if (deltaSinceStart >= targetFrameTime)
					break;
			}
		}

		printTimer += pTimer->GetElapsed();
		if (printTimer >= 1.f && pRenderer->GetShouldPrintFPS())
		{
			printTimer = 0.f;
			std::cout << "dFPS: " << pTimer->GetdFPS() << '\n';
		}
	}
	pTimer->Stop();

	//Shutdown "framework"
	delete pRenderer;
	delete pTimer;

	ShutDown(pWindow);
	return 0;
}