#include "pch.h"
#include "Camera.h"

#include <algorithm>

//---------------------------
// Constructor & Destructor
//---------------------------
Camera::Camera(const Vector3& origin, float fovAngleDeg, float aspectRatio) :
	m_Origin(origin),
	m_FovRadians(fovAngleDeg * TO_RADIANS),
	m_Aspect(aspectRatio),
	m_TotalPitch(asinf(m_Forward.y)),
	m_TotalYaw(atan2f(m_Forward.x, m_Forward.z))
{
}

Camera::~Camera() = default;

//---------------------------
// Member functions
//---------------------------
void Camera::Update(float deltaTime)
{
    bool dirty = false;

    const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);
    float movementSpeed = m_MovementSpeed * (pKeyboardState[SDL_SCANCODE_LSHIFT] ? 2.f : 1.f);

    // Keyboard movement (WASD + Arrow Keys)
    if (pKeyboardState[SDL_SCANCODE_W] || pKeyboardState[SDL_SCANCODE_UP])
        m_Origin += m_Forward * deltaTime * movementSpeed;

    if (pKeyboardState[SDL_SCANCODE_S] || pKeyboardState[SDL_SCANCODE_DOWN])
        m_Origin -= m_Forward * deltaTime * movementSpeed;

    if (pKeyboardState[SDL_SCANCODE_D] || pKeyboardState[SDL_SCANCODE_RIGHT])
        m_Origin += m_Right * deltaTime * movementSpeed;

    if (pKeyboardState[SDL_SCANCODE_A] || pKeyboardState[SDL_SCANCODE_LEFT])
        m_Origin -= m_Right * deltaTime * movementSpeed;

    // Mouse input
    int mouseX{}, mouseY{};
    const uint32_t mouseState = SDL_GetRelativeMouseState(&mouseX, &mouseY);

    bool rightDown = mouseState & SDL_BUTTON(SDL_BUTTON_RIGHT);
    bool leftDown = mouseState & SDL_BUTTON(SDL_BUTTON_LEFT);

    if (rightDown && leftDown)
    {
        if (mouseY != 0)
        {
            dirty = true;
            OnMouseBothMove(mouseX, mouseY); // Move world up/down
        }
    }
    else
    {
        if (rightDown && (mouseX != 0 || mouseY != 0))
        {
            dirty = true;
            OnMouseRightMove(mouseX, mouseY); // Yaw (X) + Pitch (Y)
        }

        if (leftDown && (mouseX != 0 || mouseY != 0))
        {
            dirty = true;
            OnMouseLeftMove(mouseX, mouseY); // Forward/Backward (Y) + Yaw (X)
        }
    }

    // Only recalc forward/right/up if rotation changed
    if (dirty)
    {
        const Matrix finalRotation =
            Matrix::CreateRotationX(m_TotalPitch) *
            Matrix::CreateRotationY(m_TotalYaw);

        m_Forward = finalRotation.TransformVector(Vector3::UnitZ).Normalized();
    }

    CalculateViewMatrix();
    CalculateProjectionMatrix();
}


Matrix Camera::GetViewMatrix() const { return m_ViewMatrix; }
Matrix Camera::GetProjectionMatrix() const { return m_ProjectionMatrix; }
const Vector3& Camera::GetCameraPosition() const { return m_Origin; }

//---------------------------
// Mouse handlers
//---------------------------
void Camera::OnMouseRightMove(int deltaX, int deltaY)
{
    float rotationSpeed = m_RotationSpeed;
    m_TotalYaw += deltaX * rotationSpeed; // Rotate yaw
    m_TotalPitch -= deltaY * rotationSpeed; // Rotate pitch

    constexpr float limit = TO_RADIANS * 89.f;
    m_TotalPitch = std::clamp(m_TotalPitch, -limit, limit);
}

void Camera::OnMouseLeftMove(int deltaX, int deltaY)
{
    float rotationSpeed = m_RotationSpeed;
    float moveSpeed = m_MovementSpeedMouse;

    m_Origin -= m_Forward * (moveSpeed * static_cast<float>(deltaY)); // Move local forward/back
    m_TotalYaw += deltaX * rotationSpeed; // Rotate yaw
}

void Camera::OnMouseBothMove(int, int deltaY)
{
    float moveSpeed = m_MovementSpeedMouse;
    m_Origin.y += moveSpeed * static_cast<float>(deltaY); // Move world up/down
}


//---------------------------
// Math helpers
//---------------------------
void Camera::CalculateViewMatrix()
{

    m_Right = Vector3::Cross(Vector3::UnitY, m_Forward).Normalized();
    m_Up = Vector3::Cross(m_Forward, m_Right).Normalized();


    m_ViewMatrix = Matrix{
        {m_Right.x,   m_Right.y,   m_Right.z,   0.f},
        {m_Up.x,      m_Up.y,      m_Up.z,      0.f},
        {m_Forward.x, m_Forward.y, m_Forward.z, 0.f},
        {m_Origin.x,  m_Origin.y,  m_Origin.z,  1.f}
    }.Inverse();
}

void Camera::CalculateProjectionMatrix()
{
    float tanHalfFov = tanf(m_FovRadians / 2.f);

    m_ProjectionMatrix = Matrix
    {
        Vector4{ 1.0f / (m_Aspect * tanHalfFov), 0.0f, 0.0f, 0.0f },
        Vector4{ 0.0f, 1.0f / tanHalfFov,        0.0f, 0.0f },
        Vector4{ 0.0f, 0.0f, m_zFar / (m_zFar - m_zNear), 1.0f },
        Vector4{ 0.0f, 0.0f, -(m_zFar * m_zNear) / (m_zFar - m_zNear), 0.0f }
    };
}