//External includes
#ifdef ENABLE_VLD
#include "vld.h"
#endif
#include "SDL.h"
#include "SDL_surface.h"
#undef main

//Standard includes
#include <iostream>

//Project includes
#include "Timer.h"
#include "Renderer.h"
#include "Scene.h"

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
		"RayTracer - Indy Pottie",
		SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED,
		width, height, 0);

	if (!pWindow)
		return 1;

	//Initialize "framework"
	const auto pTimer = new Timer();
	const auto pRenderer = new Renderer(pWindow);

	//const auto pScene_w1 = new Scene_W1();
	//const auto pScene_w2 = new Scene_W2();
	//const auto pScene_w3 = new Scene_W3();
	const auto pRefrenceScene = new Scene_W4();
	const auto pBunnyScene = new Scene_W4_BunnyScene();

	std::vector<Scene*> scenePtrVec;
	scenePtrVec.push_back(pRefrenceScene);
	scenePtrVec.push_back(pBunnyScene);
	//scenePtrVec.push_back(pScene_w1);
	//scenePtrVec.push_back(pScene_w2);
	//scenePtrVec.push_back(pScene_w3);

	for (int sceneIdx{ 0 }; sceneIdx < scenePtrVec.size(); ++sceneIdx)
	{
		scenePtrVec[sceneIdx]->Initialize();
	}

	size_t currentSceneIdx = 0;

	//Start loop
	pTimer->Start();

	// Start Benchmark
	// pTimer->StartBenchmark();

	float printTimer = 0.f;
	bool isLooping = true;
	bool takeScreenshot = false;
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
				if (e.key.keysym.scancode == SDL_SCANCODE_X) takeScreenshot = true;

				if (e.key.keysym.scancode == SDL_SCANCODE_F4)
				{
					Camera&			oldCamera = scenePtrVec[currentSceneIdx]->GetCamera();
					const Vector3	oldOrigin = oldCamera.origin;
					const float		oldPitch = oldCamera.totalPitch;
					const float		oldYaw = oldCamera.totalYaw;

					++currentSceneIdx %= scenePtrVec.size();
					scenePtrVec[currentSceneIdx]->MarkDirty();

					Camera&			newCamera = scenePtrVec[currentSceneIdx]->GetCamera();
					const Vector3	newOrigin = oldOrigin;
					const float		newPitch = oldPitch;
					const float		newYaw = oldYaw;
				}

				break;
			}
		}

		//--------- Update ---------
		scenePtrVec[currentSceneIdx]->Update(pTimer);
		

		//--------- Render ---------
		pRenderer->Render(scenePtrVec[currentSceneIdx]);
		pRenderer->CheckModeChange();

		//--------- Timer ---------
		pTimer->Update();
		printTimer += pTimer->GetElapsed();
		if (printTimer >= 1.f)
		{
			printTimer = 0.f;
			pRenderer->PrintFPS(pTimer->GetdFPS());
		}

		//Save screenshot after full render
		if (takeScreenshot)
		{
			if (!pRenderer->SaveBufferToImage())
				std::cout << "Screenshot saved!" << '\n';
			else
				std::cout << "Something went wrong. Screenshot not saved!" << '\n';
			takeScreenshot = false;
		}
	}
	pTimer->Stop();

	//Shutdown "framework"
	for (int sceneIdx{ 0 }; sceneIdx < scenePtrVec.size(); ++sceneIdx)
	{
		delete scenePtrVec[sceneIdx];
	}
	delete pRenderer;
	delete pTimer;

	ShutDown(pWindow);
	return 0;
}