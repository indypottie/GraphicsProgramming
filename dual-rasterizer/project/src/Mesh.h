#pragma once

//-----------------------------------------------------
// Include Files
//-----------------------------------------------------
#include "BaseEffect.h"
#include "Camera.h"
#include "DataTypes.h"
#include "Texture.h"

// enums

enum class ViewMode : uint8_t
{
	finalColor,
	depthBuffer
};

enum class ShadingMode : uint8_t
{
	observedArea,
	diffuse,
	specular,
	combined
};

enum class CullMode : uint8_t
{
	backface,
	frontface,

	none
};


using namespace dae;
//-----------------------------------------------------
// Mesh Class									 
//-----------------------------------------------------
class Mesh final
{
public:
	Mesh(ID3D11Device* pDevice, const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices, std::unique_ptr<BaseEffect>  pEffect, const std::string& diffuseMapFilePath, const std::string& normalMapFilePath = {}, const std::string& specularMapFilePath = {}, const std::string& glossinessMapFilePath = {});				// Constructor
	~Mesh();				// Destructor

	// -------------------------
	// Copy/move constructors and assignment operators
	// -------------------------    
	Mesh(const Mesh& other)					= delete;
	Mesh(Mesh&& other) noexcept				= default;
	Mesh& operator=(const Mesh& other)		= delete;
	Mesh& operator=(Mesh&& other) noexcept	= default;

	//-------------------------------------------------
	// Member functions						
	//-------------------------------------------------
	void Render(ID3D11DeviceContext* pDeviceContext, Camera* pCamera);
	void Render(float* pDepthBufferPixels, SDL_Surface* pFrontBuffer, SDL_Surface* pBackBuffer, uint32_t* pBackBufferPixels, SDL_Window* pWindow, const Camera* pCamera, const int& windowWidth, const int& windowHeight);

	//shared
	Matrix GetWorldMatrix();
	void RotateObject(float degsPerSec, float deltaTime);
	void ToggleUniformColor();

	// directX
	void CycleTechniques() const;
	void CycleCullingMode();

	// software
	void CycleShadingMode();
	void ToggleDepthBufferVisualization();
	void ToggleNormalMap();
	void ToggleBoundingBoxVisualization();

private: 
	//-------------------------------------------------
	// Private member functions								
	//-------------------------------------------------

	// shared

	// directX
	void SetResources(ID3D11Device* pDevice, const std::string& diffuseMapFilePath, const std::string& normalMapFilePath = {}, const std::string& specularMapFilePath = {}, const std::string& glossinessMapFilePath = {});
	void SetCullingMode(ID3D11DeviceContext* deviceContext);

	// software
	void VertexTransformationFunction(const std::vector<Vertex>& vertices_in, std::vector<Vertex_Out>& vertices_out, const Matrix& worldMatrix, const Camera* pCamera);

	void RenderTriangle(const std::vector<Vertex_Out>& screenSpaceVertices, int idx0, int idx1, int idx2, float* pDepthBufferPixels, SDL_Surface* pBackBuffer, uint32_t* pBackBufferPixels, const Camera* pCamera, const int& windowWidth, const int& windowHeight);

	ColorRGB PixelShading(const Vertex_Out& v, const Camera* pCamera);

	float Remap(float value, float newMin, float newMax);

	//-------------------------------------------------
	// Datamembers								
	//-------------------------------------------------

	// shared
	CullMode m_CullMode{ CullMode::none };
	Matrix m_WorldMatrix{};

	std::vector<Vertex> m_Vertices{};
	std::vector<uint32_t> m_Indices{};

	std::unique_ptr<Texture> m_pDiffuseMap;
	std::unique_ptr<Texture> m_pNormalMap;
	std::unique_ptr<Texture> m_pSpecularMap;
	std::unique_ptr<Texture> m_pGlossinessMap;

	// directX
	std::unique_ptr<BaseEffect>	m_pEffect;
	ID3DX11EffectTechnique*		m_pTechnique;
	ID3D11InputLayout*			m_pInputLayout;

	ID3D11Buffer*				m_pVertexBuffer;
	ID3D11Buffer*				m_pIndexBuffer;

	ID3D11RasterizerState*		m_pFrontFaceCulling;
	ID3D11RasterizerState*		m_pBackFaceFulling;
	ID3D11RasterizerState*		m_pNoneCulling;

	uint32_t					m_NumIndices;


	// software
	ViewMode m_CurrentViewMode		{ ViewMode::finalColor				};
	ShadingMode m_CurrentShadingMode{ ShadingMode::combined				};
	PrimitiveTopology m_TopologyMode{ PrimitiveTopology::TriangleList	};

	bool m_NormalMapOn				{ true  };
	bool m_ShouldShowBoundingBoxes	{ false };
	bool m_ShouldShowDepthBuffer	{ false };
	bool m_ShouldShowUniformColor	{ false	};

	const Vector3	m_InvLightDirection{ -0.577f, 0.577f, -0.577f };
	const float		m_Kd{ 7.f };
	const float		m_Shininess{ 25.f };

	std::vector<Vertex_Out> m_VerticesOut;
};
