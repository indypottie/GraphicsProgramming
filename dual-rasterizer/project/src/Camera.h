#pragma once

//-----------------------------------------------------
// Include Files
//-----------------------------------------------------


//-----------------------------------------------------
// Camera Class									 
//-----------------------------------------------------
using namespace  dae;

class Camera final
{
public:
	Camera(const Vector3& origin, float fovAngle, float aspectRatio);				// Constructor
	~Camera();				// Destructor

	// -------------------------
	// Copy/move constructors and assignment operators
	// -------------------------    
	Camera(const Camera& other)					= default;
	Camera(Camera&& other) noexcept				= default;
	Camera& operator=(const Camera& other)		= default;
	Camera& operator=(Camera&& other) noexcept	= default;

	//-------------------------------------------------
	// Member functions						
	//-------------------------------------------------
	void Update(float deltaTime);

	Matrix GetViewMatrix()		 const;
	Matrix GetProjectionMatrix() const;

	const Vector3& GetCameraPosition() const;

	void OnMouseRightMove(int deltaX, int deltaY);
	void OnMouseLeftMove( int deltaX, int deltaY);
	void OnMouseBothMove( int deltaX, int deltaY);


	//-------------------------------------------------
	// CONSTANTS						
	//-------------------------------------------------
	const float	m_zNear	{   .1f	};
	const float	m_zFar	{ 100.f };

	const float m_MovementSpeed		{  50.f };
	const float m_MovementSpeedMouse{  0.5f };
	const float m_RotationSpeed		{  0.005f };

private: 
	//-------------------------------------------------
	// Private member functions								
	//-------------------------------------------------
	void CalculateViewMatrix();
	void CalculateProjectionMatrix();

	//-------------------------------------------------
	// Datamembers								
	//-------------------------------------------------
	Matrix	m_ViewMatrix;
	Matrix	m_ProjectionMatrix;


	Vector3	m_Forward{ Vector3::UnitZ };
	Vector3	m_Up{ Vector3::UnitY };
	Vector3	m_Right{ Vector3::UnitX };
	Vector3	m_Origin;


	float	m_Fov;
	float	m_FovAngle;
	float	m_FovRadians;
	float	m_Aspect;
	float	m_TotalPitch;
	float	m_TotalYaw;
};
