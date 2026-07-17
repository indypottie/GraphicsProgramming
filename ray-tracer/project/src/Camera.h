#pragma once
#include <SDL_keyboard.h>
#include <SDL_mouse.h>


#include "Maths.h"
#include "Timer.h"

namespace dae
{
	struct Camera
	{
		Camera() = default;

		Camera(const Vector3& _origin, float _fovAngle) :
			origin{ _origin },
			fovAngle{ _fovAngle }
		{
			CalculateFov();
		}

		Vector3 origin{};
		float fovAngle{ 90.f };
		float fov{};
		Vector3 forward{ Vector3::UnitZ };
		Vector3 up{ Vector3::UnitY };
		Vector3 right{ Vector3::UnitX };
		float totalPitch{ 0.f };
		float totalYaw{ 0.f };
		Matrix cameraToWorld{};
		const float movementSpeed{ 15.f };
		const float rotationSpeed{ 5.f };

		void CalculateFov()
		{
			fov = tanf(fovAngle * (M_PI / 180) / 2);
		}

		Matrix CalculateCameraToWorld()
		{
			right = Vector3::Cross(Vector3::UnitY, forward);
			right.Normalize();
			up = Vector3::Cross(forward, right);
			up.Normalize();

			return Matrix{
				{ right.x, right.y, right.z, 0.f },
				{ up.x, up.y, up.z, 0.f },
				{ forward.x, forward.y, forward.z, 0.f },
				{ origin.x, origin.y, origin.z, 1.f }
			};
		}

        void Update(const Timer* pTimer)
        {
            cameraToWorld = CalculateCameraToWorld();
            const float deltaTime = pTimer->GetElapsed();

            // Keyboard Input
            const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);

            // Mouse Input Handling
            int mouseX{}, mouseY{};
            const uint32_t mouseState = SDL_GetRelativeMouseState(&mouseX, &mouseY);
            const float MouseSpeed = 10.f;

            bool dirty = false;

            // Handle mouse movements
            if (mouseState == 5) // Left and right mouse button both pressed down
            {
                origin.y += rotationSpeed * mouseY * deltaTime;
                dirty = true;
            }
            else if (mouseState == 1) // Left mouse button pressed down
            {
                origin -= forward.Normalized() * movementSpeed * mouseY * deltaTime;
                totalYaw -= (mouseX * rotationSpeed * deltaTime) * M_PI / 180;
                dirty = true;
            }
            else if (mouseState == 4) // Right mouse button pressed down
            {
                totalYaw -= (mouseX * rotationSpeed * deltaTime) * M_PI / 180;
                totalPitch -= (mouseY * rotationSpeed * deltaTime) * M_PI / 180;
                dirty = true;
            }

            // Apply combined rotation matrix if there was any mouse movement
            if (dirty)
            {
                const Matrix rotMat = Matrix::CreateRotation(TO_RADIANS * totalPitch, TO_RADIANS * totalYaw, 0);
                forward = rotMat.TransformVector(Vector3::UnitZ).Normalized();
            }

            // Handle movement based on keyboard input (W, A, S, D)
            if (pKeyboardState[SDL_SCANCODE_W])
                origin += forward.Normalized() * movementSpeed * deltaTime;
            else if (pKeyboardState[SDL_SCANCODE_S])
                origin -= forward.Normalized() * movementSpeed * deltaTime;
            else if (pKeyboardState[SDL_SCANCODE_A])
                origin -= right * movementSpeed * deltaTime;
            else if (pKeyboardState[SDL_SCANCODE_D])
                origin += right * movementSpeed * deltaTime;
        }
	};
}
