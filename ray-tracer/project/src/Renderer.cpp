#include <thread>
#include <future>
#include <atomic>
#include <vector>
#include <algorithm>
#include <execution>

// External includes
#include "SDL.h"
#include "SDL_surface.h"

// Project includes
#include "Renderer.h"

#include <chrono>
#include <iostream>

#include "Maths.h"
#include "Matrix.h"
#include "Material.h"
#include "Scene.h"
#include "Utils.h"

using namespace dae;

Renderer::Renderer(SDL_Window* pWindow)
	: m_pWindow(pWindow)
	, m_pBuffer(SDL_GetWindowSurface(pWindow))
	, m_ThreadPool(std::thread::hardware_concurrency())
{
	// Initialize
	PrintKeyBinds();
	SDL_GetWindowSize(pWindow, &m_Width, &m_Height);
	m_pBufferPixels = static_cast<uint32_t*>(m_pBuffer->pixels);
	m_AspectRatio = static_cast<float>(m_Width) / static_cast<float>(m_Height);
	m_InvWidth = 1.0f / m_Width;
	m_InvHeight = 1.0f / m_Height;
}


void Renderer::Render(Scene* pScene)
{
	// Rebuild BVH if scene changed
	if (m_UseBVH && pScene->IsDirty()) {
		std::cout << "Scene changed, rebuilding BVH..." << '\n';
		RebuildBVH(pScene);
		pScene->ClearDirty();
	}


	Camera& camera = pScene->GetCamera();
	const Matrix cameraToWorld = camera.CalculateCameraToWorld();
	const float fov = camera.fov;
	const Vector3 cameraOrigin = camera.origin;

	// Get immutable references to avoid data races
	const auto& materials = pScene->GetMaterials();
	const auto& lights = pScene->GetLights();

	const uint32_t totalPixels = static_cast<uint32_t>(m_Width * m_Height);

	// Method 1: Using std::execution (C++17)
	if (!m_ManualThreadPoolMode) { // Toggle this to switch methods
		RenderParallelSTL(pScene, materials, lights, totalPixels, fov, cameraToWorld, cameraOrigin);
	}
	else {
		// Method 2: Manual thread pool
		RenderParallelThreadPool(pScene, materials, lights, totalPixels, fov, cameraToWorld, cameraOrigin);
	}

	// Update SDL Surface
	SDL_UpdateWindowSurface(m_pWindow);
}

void Renderer::RebuildBVH(Scene* pScene)
{
	m_BVH.BuildBVH(pScene);
	m_BVHBuilt = true;
}

void Renderer::PrintKeyBinds()
{
	std::cout << "\033[33m[Key Bindings - RAY TRACING]\033[0m\n";
	std::cout << "\033[33m   [F1]  Toggle FPS Output (OFF/ON)\033[0m\n";
	std::cout << "\033[33m   [F2]  Toggle Shadows (ON/OFF)\033[0m\n";
	std::cout << "\033[33m   [F3]  Toggle Light-Equation Mode (BOTH/OBSERVED AREA/RADIANCE ONLY/BRDF ONLY)\033[0m\n";
	std::cout << "\033[33m   [F4]  Change Scene (DEFAULT/BUNNY)\033[0m\n";
	std::cout << "\033[33m   [F5]  Toggle BVH Mode (OFF/ON)\033[0m\n";
	std::cout << "\033[33m   [F6]  Toggle Multithreading Mode (STL PARALLEL EXECUTION/MANUAL THREAD POOL)\033[0m\n\n";
}

void Renderer::RenderParallelSTL(Scene* pScene, const std::vector<Material*>& materials,
                                 const std::vector<Light>& lights, uint32_t totalPixels, float fov, const Matrix& cameraToWorld,
                                 const Vector3& cameraOrigin)
{
	// Create a vector of pixel indices
	std::vector<uint32_t> pixelIndices(totalPixels);
	std::iota(pixelIndices.begin(), pixelIndices.end(), 0u);

	// Use parallel execution policy
	std::for_each(std::execution::par_unseq,
		pixelIndices.begin(),
		pixelIndices.end(),
		[this, pScene, &materials, &lights, fov, &cameraToWorld, &cameraOrigin](uint32_t pixelIndex) {
			RenderPixel(pScene, materials, lights, pixelIndex, fov, cameraToWorld, cameraOrigin);
		});
}

void Renderer::RenderParallelThreadPool(Scene* pScene, const std::vector<Material*>& materials,
	const std::vector<Light>& lights, uint32_t totalPixels, float fov, const Matrix& cameraToWorld,
	const Vector3& cameraOrigin)
{
	const uint32_t numThreads = std::thread::hardware_concurrency();
	const uint32_t pixelsPerThread = totalPixels / numThreads;
	const uint32_t remainder = totalPixels % numThreads;

	std::vector<std::future<void>> futures;
	futures.reserve(numThreads);

	for (uint32_t threadId = 0; threadId < numThreads; ++threadId) {
		const uint32_t startPixel = threadId * pixelsPerThread;
		const uint32_t endPixel = startPixel + pixelsPerThread + (threadId < remainder ? 1 : 0);

		futures.emplace_back(
			std::async(std::launch::async, [this, pScene, &materials, &lights, fov, &cameraToWorld, &cameraOrigin, startPixel, endPixel]() {
				for (uint32_t pixelIndex = startPixel; pixelIndex < endPixel; ++pixelIndex) {
					RenderPixel(pScene, materials, lights, pixelIndex, fov, cameraToWorld, cameraOrigin);
				}
				})
		);
	}

	// Wait for all threads to complete
	for (auto& future : futures) {
		future.wait();
	}
}

void dae::Renderer::RenderPixel(Scene* pScene, const std::vector<Material*>& materials, const std::vector<Light>& lights, uint32_t pixelIndex, float fov, const Matrix& cameraToWorld, const Vector3& cameraOrigin) const
{
	const uint32_t px = pixelIndex % m_Width;
	const uint32_t py = pixelIndex / m_Width;

	const float rx = (px + 0.5f) * m_InvWidth;
	const float ry = (py + 0.5f) * m_InvHeight;

	const float Cx = (2.0f * rx - 1.0f) * m_AspectRatio * fov;
	const float Cy = (1.0f - 2.0f * ry) * fov;

	Vector3 rayDirection{ Cx, Cy, 1.0f };
	rayDirection = cameraToWorld.TransformVector(rayDirection).Normalized();

	const Ray viewRay{ cameraOrigin, rayDirection };

	ColorRGB finalColor{};
	HitRecord closestHit{};

	// ===== PRIMARY RAY INTERSECTION (BVH vs Traditional) =====
	if (IsUsingBVH())
	{
		m_BVH.IntersectClosest(viewRay, closestHit);
	}
	else
	{
		pScene->GetClosestHit(viewRay, closestHit);
	}


	if (closestHit.didHit) {
		// Cache frequently accessed values
		const bool shadowsEnabled = m_ShadowsEnabled.load(std::memory_order_relaxed);
		const LightingMode currentMode = m_CurrentLightingMode.load(std::memory_order_relaxed);

		// pre-compute shared values
		const Vector3& hitPoint = closestHit.origin;
		const Vector3& normal = closestHit.normal;
		const Material* material = materials[closestHit.materialIndex];

		for (const auto& light : lights) {
			// fast light culling
			Vector3 lightDirection = LightUtils::GetDirectionToLight(light, hitPoint);
			const float distanceToLightSq = lightDirection.SqrMagnitude();

			// skip lights that are too far away
			if (distanceToLightSq > Light::maxDistanceSq) continue;

			const float distanceToLight = std::sqrt(distanceToLightSq);
			lightDirection /= distanceToLight; // normalize using pre-comp distance

			// early NdotL rejection
			const float lambertFactor = Vector3::Dot(normal, lightDirection);
			if (lambertFactor <= 0.0001f) continue; // early exit


			// ===== SHADOW RAY TESTING (BVH vs Traditional) =====
			bool inShadow = false;
			if (shadowsEnabled && currentMode != LightingMode::ObservedArea)
			{
				// bias the shadow ray start point aggressively
				const Vector3 shadowRayOrigin = hitPoint + normal * 0.001f; // large bias
				const Ray shadowRay{ shadowRayOrigin, lightDirection, 0.001f, distanceToLight - 0.001f };

				if (IsUsingBVH())
				{
					inShadow = m_BVH.IntersectShadow(shadowRay);
				}
				else
				{
					// specialized shadow ray function
					inShadow = pScene->DoesHitShadow(shadowRayOrigin, lightDirection, 0.001f, distanceToLight - 0.001f);
				}

				if (inShadow && currentMode != LightingMode::Combined) continue;
			}

			// compute lightning components only when needed
			switch (currentMode)
			{
			case LightingMode::ObservedArea:
			{
				finalColor += ColorRGB{ lambertFactor, lambertFactor, lambertFactor };
				break;
			}



			case LightingMode::Radiance:
			{
				if (inShadow) continue;

				// cache radiance calculation
				const ColorRGB radiance = LightUtils::GetRadiance(light, hitPoint, distanceToLightSq);
				finalColor += radiance;
				break;
			}



			case LightingMode::BRDF:
			{
				if (inShadow) continue;
				// Fast BRDF evaluation
				const ColorRGB BRDF = material->Shade(closestHit, lightDirection, rayDirection);
				finalColor += BRDF;
				break;
			}



			case LightingMode::Combined:
			{
				// combined calculation in 1 pass
				const ColorRGB radiance = LightUtils::GetRadiance(light, hitPoint, distanceToLightSq);
				const ColorRGB BRDF = material->Shade(closestHit, lightDirection, rayDirection);
				const ColorRGB contribution = radiance * BRDF * lambertFactor;

				if (inShadow)
				{
					// apply shadow falloff instead of complete occlusion
					finalColor += contribution * 0.1f; // ambient contribution
				}
				else
				{
					finalColor += contribution;
				}
				break;
			}


			}
		}

		finalColor.MaxToOne();
	}

	// fast color conversion
	const uint32_t pixelColor = PackColor(finalColor);
	m_pBufferPixels[pixelIndex] = pixelColor;
}

uint32_t Renderer::PackColor(const ColorRGB& color) const
{
	// use bit manipulation
	const uint32_t r = static_cast<uint32_t>(std::min(color.r * 255.0f, 255.0f));
	const uint32_t g = static_cast<uint32_t>(std::min(color.g * 255.0f, 255.0f));
	const uint32_t b = static_cast<uint32_t>(std::min(color.b * 255.0f, 255.0f));
	return (r << 16) | (g << 8) | b;
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBuffer, "RayTracing_Buffer.bmp");
}

void dae::Renderer::CheckModeChange()
{
	const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);
	const uint8_t f1 = pKeyboardState[SDL_SCANCODE_F1];
	const uint8_t f2 = pKeyboardState[SDL_SCANCODE_F2];
	const uint8_t f3 = pKeyboardState[SDL_SCANCODE_F3];

	const uint8_t f5 = pKeyboardState[SDL_SCANCODE_F5];
	const uint8_t f6 = pKeyboardState[SDL_SCANCODE_F6];


	if (f1 && !m_KeyPressed)
	{
		m_PrintFPS = !m_PrintFPS;
		std::cout << "\033[32mFPS Output: " << (m_PrintFPS ? "ON" : "OFF") << "\033[0m\n";
		m_KeyPressed = true;
		return;
	}

	if (f2 && !m_KeyPressed)
	{
		ToggleShadows();
		m_KeyPressed = true;
		return;
	}

	if (f3 && !m_KeyPressed)
	{
		CycleLightingMode();
		m_KeyPressed = true;
		return;
	}

	if (f5 && !m_KeyPressed)
	{
		ToggleBVH();
		std::cout << "\033[32mBVH Mode: " << (m_UseBVH ? "ON" : "OFF") << "\033[0m\n";
		m_KeyPressed = true;
		return;
	}

	if (f6 && !m_KeyPressed)
	{
		CycleMultithreadingMode();
		m_KeyPressed = true;
		return;
	}

	if (!f1 && !f2 && !f3 && !f5 && !f6)
	{
		m_KeyPressed = false;
		return;
	}
}

void dae::Renderer::CycleLightingMode()
{
	switch (m_CurrentLightingMode)
	{
	case dae::Renderer::LightingMode::ObservedArea:
		m_CurrentLightingMode = LightingMode::Radiance;
		std::cout << "\033[32mLighting Mode: Radiance\033[0m\n";
		break;

	case dae::Renderer::LightingMode::Radiance:
		m_CurrentLightingMode = LightingMode::BRDF;
		std::cout << "\033[32mLighting Mode: BRDF\033[0m\n";
		break;

	case dae::Renderer::LightingMode::BRDF:
		m_CurrentLightingMode = LightingMode::Combined;
		std::cout << "\033[32mLighting Mode: Combined\033[0m\n";
		break;

	case dae::Renderer::LightingMode::Combined:
		m_CurrentLightingMode = LightingMode::ObservedArea;
		std::cout << "\033[32mLighting Mode: Observed Area\033[0m\n";
		break;

	default:
		break;
	}
}

void dae::Renderer::ToggleShadows()
{
	m_ShadowsEnabled = !m_ShadowsEnabled;
	std::cout << "\033[32mShadows: " << (m_ShadowsEnabled ? "ON" : "OFF") << "\033[0m\n";
}

void Renderer::CycleMultithreadingMode()
{
	m_ManualThreadPoolMode = !m_ManualThreadPoolMode;

	std::cout << "\033[32mMultithreading Mode: "
		<< (m_ManualThreadPoolMode ? "MANUAL THREAD POOL" : "STL PARALLEL EXECUTION") << "\033[0m\n";
}

void Renderer::PrintFPS(float fps) const
{
	if (m_PrintFPS)
	{
		std::cout << "\033[32mFPS: " << fps << "\033[0m\n";
	}
}
