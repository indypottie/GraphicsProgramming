//---------------------------
// Include Files
//---------------------------
#include "pch.h"
#include "Mesh.h"

#include <cassert>
#include <numbers>

//---------------------------
// Constructor & Destructor
//---------------------------
Mesh::Mesh(ID3D11Device* pDevice, const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices, std::unique_ptr<BaseEffect> pEffect, const std::string& diffuseMapFilePath, const std::string& normalMapFilePath, const std::string& specularMapFilePath, const std::string& glossinessMapFilePath) :
	m_Vertices(vertices),
	m_Indices(indices),
	m_NumIndices(static_cast<uint32_t>(indices.size()))
{

	D3D11_RASTERIZER_DESC rasterDesc{};
	rasterDesc.FillMode = D3D11_FILL_SOLID;

	//No Culling
	rasterDesc.CullMode = D3D11_CULL_NONE;
	pDevice->CreateRasterizerState(&rasterDesc, &m_pNoneCulling);

	//Back Face Culling
	rasterDesc.CullMode = D3D11_CULL_BACK;
	pDevice->CreateRasterizerState(&rasterDesc, &m_pBackFaceFulling);

	//Front Face Culling
	rasterDesc.CullMode = D3D11_CULL_FRONT;
	pDevice->CreateRasterizerState(&rasterDesc, &m_pFrontFaceCulling);


	m_pEffect = std::move(pEffect);

	m_pTechnique = m_pEffect->GetTechnique();

	// set effect resources
	SetResources(pDevice, diffuseMapFilePath, normalMapFilePath, specularMapFilePath, glossinessMapFilePath);

	//create vertex layout
	static constexpr uint32_t numElements{ 4 };
	D3D11_INPUT_ELEMENT_DESC vertexDesc[numElements]{};

	vertexDesc[0].SemanticName = "POSITION";
	vertexDesc[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertexDesc[0].AlignedByteOffset = 0;
	vertexDesc[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	vertexDesc[1].SemanticName = "TEXCOORD";
	vertexDesc[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	vertexDesc[1].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	vertexDesc[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	vertexDesc[2].SemanticName = "NORMAL";
	vertexDesc[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertexDesc[2].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	vertexDesc[2].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	vertexDesc[3].SemanticName = "TANGENT";
	vertexDesc[3].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertexDesc[3].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	vertexDesc[3].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	// create input layout
	D3DX11_PASS_DESC passDesc{};
	m_pTechnique->GetPassByIndex(0)->GetDesc(&passDesc);


	const HRESULT result = pDevice->CreateInputLayout(
		vertexDesc,
		numElements,
		passDesc.pIAInputSignature,
		passDesc.IAInputSignatureSize,
		&m_pInputLayout);

	if (FAILED(result))
		assert(false);


	// create vertex buffer
	D3D11_BUFFER_DESC bd = {};

	bd.Usage = D3D11_USAGE_IMMUTABLE;
	bd.ByteWidth = sizeof(Vertex) * static_cast<uint32_t>(vertices.size());
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = 0;
	bd.MiscFlags = 0;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = vertices.data();

	const HRESULT resultVertexBuffer = pDevice->CreateBuffer(&bd, &initData, &m_pVertexBuffer);
	if (FAILED(resultVertexBuffer))
		assert(false);


	// create index buffer
	bd.Usage = D3D11_USAGE_IMMUTABLE;
	bd.ByteWidth = sizeof(uint32_t) * m_NumIndices;
	bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
	bd.CPUAccessFlags = 0;
	bd.MiscFlags = 0;
	initData.pSysMem = indices.data();

	const HRESULT resultIndexBuffer = pDevice->CreateBuffer(&bd, &initData, &m_pIndexBuffer);
	if (FAILED(resultIndexBuffer))
		assert(false);


}

Mesh::~Mesh()
{
	m_pInputLayout->Release();
	m_pIndexBuffer->Release();
	m_pVertexBuffer->Release();
	m_pBackFaceFulling->Release();
	m_pFrontFaceCulling->Release();
	m_pNoneCulling->Release();
}

//---------------------------
// Member functions
//---------------------------
void Mesh::Render(ID3D11DeviceContext* pDeviceContext, Camera* pCamera)
{
	//1. set primitive topology
	pDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	//2. set input layout
	pDeviceContext->IASetInputLayout(m_pInputLayout);

	//3. set vertexBuffer
	constexpr UINT stride = sizeof(Vertex);
	constexpr UINT offset = 0;
	pDeviceContext->IASetVertexBuffers(0, 1, &m_pVertexBuffer, &stride, &offset);


	Matrix view = pCamera->GetViewMatrix();
	Matrix proj = pCamera->GetProjectionMatrix();
	const Matrix worldViewProjectionMatrix = m_WorldMatrix * view * proj;

	m_pEffect->Update(worldViewProjectionMatrix, m_WorldMatrix, pCamera->GetCameraPosition());

	//4. set indexbuffer
	pDeviceContext->IASetIndexBuffer(m_pIndexBuffer, DXGI_FORMAT_R32_UINT, 0);

	pDeviceContext->GenerateMips(m_pDiffuseMap->GetSRV());

	//5. draw
	D3DX11_TECHNIQUE_DESC techDesc{};

	m_pEffect->GetTechnique()->GetDesc(&techDesc);
	for (UINT p = 0; p < techDesc.Passes; ++p)
	{
		m_pEffect->GetTechnique()->GetPassByIndex(p)->Apply(0, pDeviceContext);

		SetCullingMode(pDeviceContext);
		pDeviceContext->DrawIndexed(m_NumIndices, 0, 0);
	}
}

void Mesh::Render(float* pDepthBufferPixels, SDL_Surface* pFrontBuffer, SDL_Surface* pBackBuffer, uint32_t* pBackBufferPixels, SDL_Window* pWindow, const Camera* pCamera, const int& windowWidth, const int& windowHeight)
{
	SDL_LockSurface(pBackBuffer);

	for (int px{}; px < windowWidth; ++px)
	{
		for (int py{}; py < windowHeight; ++py)
		{
			const uint32_t color = m_ShouldShowUniformColor ? 0x191919 : 0x636363;
			pBackBufferPixels[px + py * windowWidth] = color;
			pDepthBufferPixels[py + windowHeight * px] = FLT_MAX;
		}
	}
	VertexTransformationFunction(m_Vertices, m_VerticesOut, m_WorldMatrix, pCamera);

	for (int vertexIdx{ 0 }; vertexIdx < m_VerticesOut.size(); ++vertexIdx)
	{
		const float x = (m_VerticesOut[vertexIdx].position.x + 1) / 2 * static_cast<float>(windowWidth);
		const float y = (1 - m_VerticesOut[vertexIdx].position.y) / 2 * static_cast<float>(windowHeight);

		m_VerticesOut[vertexIdx].position.x = x;
		m_VerticesOut[vertexIdx].position.y = y;
	}


	if (m_TopologyMode == PrimitiveTopology::TriangleList)
	{
		for (int triangleIdx = 0; triangleIdx < m_Indices.size(); triangleIdx += 3)
		{
			int idx0 = m_Indices[triangleIdx];
			int idx1 = m_Indices[triangleIdx + 1];
			int idx2 = m_Indices[triangleIdx + 2];
			RenderTriangle(m_VerticesOut, idx0, idx1, idx2, pDepthBufferPixels, pBackBuffer, pBackBufferPixels, pCamera, windowWidth, windowHeight);
		}
	}
	else if (m_TopologyMode == PrimitiveTopology::TriangleStrip)
	{
		for (int triangleIdx = 0; triangleIdx < m_Indices.size() - 2; ++triangleIdx)
		{
			int idx0 = m_Indices[triangleIdx];
			int idx1 = m_Indices[triangleIdx + 1];
			int idx2 = m_Indices[triangleIdx + 2];
			if (triangleIdx % 2 == 0) std::swap(idx1, idx2);
			RenderTriangle(m_VerticesOut, idx0, idx1, idx2, pDepthBufferPixels, pBackBuffer, pBackBufferPixels, pCamera, windowWidth, windowHeight);
		}
	}

	//@END
	//Update SDL Surface
	SDL_UnlockSurface(pBackBuffer);
	SDL_BlitSurface(pBackBuffer, nullptr, pFrontBuffer, nullptr);
	SDL_UpdateWindowSurface(pWindow);
}

Matrix Mesh::GetWorldMatrix()
{
	return m_WorldMatrix;
}

void Mesh::RotateObject(float degsPerSec, float deltaTime)
{
	const float rotation{ degsPerSec * TO_RADIANS * deltaTime };
	Matrix rotMat = Matrix::CreateRotationY(rotation);
	m_WorldMatrix *= rotMat;
}

void Mesh::ToggleUniformColor()
{
	m_ShouldShowUniformColor = !m_ShouldShowUniformColor;
}

void Mesh::CycleTechniques() const
{
	m_pEffect->CycleTechnique();
}

void Mesh::CycleCullingMode()
{
	switch (m_CullMode)
	{
	case CullMode::backface:
		m_CullMode = CullMode::frontface;
		std::cout << "\033[33m**(SHARED) CullMode = FRONT\033[0m\n";
		break;


	case CullMode::frontface:
		m_CullMode = CullMode::none;
		std::cout << "\033[33m**(SHARED) CullMode = NONE\033[0m\n";
		break;

	case CullMode::none:
		m_CullMode = CullMode::backface;
		std::cout << "\033[33m**(SHARED) CullMode = BACK\033[0m\n";
		break;

	default:
		break;
	}
}

void Mesh::CycleShadingMode()
{
	switch (m_CurrentShadingMode)
	{
	case ShadingMode::observedArea:
		m_CurrentShadingMode = ShadingMode::diffuse;
		std::cout << "\033[35m**(SOFTWARE) Shading Mode = DIFFUSE\033[0m\n";
		break;

	case ShadingMode::diffuse:
		m_CurrentShadingMode = ShadingMode::specular;
		std::cout << "\033[35m**(SOFTWARE) Shading Mode = SPECULAR\033[0m\n";
		break;

	case ShadingMode::specular:
		m_CurrentShadingMode = ShadingMode::combined;
		std::cout << "\033[35m**(SOFTWARE) Shading Mode = COMBINED\033[0m\n";
		break;

	case ShadingMode::combined:
		m_CurrentShadingMode = ShadingMode::observedArea;
		std::cout << "\033[35m**(SOFTWARE) Shading Mode = OBSERVED_AREA\033[0m\n";
		break;
	}
}

void Mesh::ToggleDepthBufferVisualization()
{
	m_ShouldShowDepthBuffer = !m_ShouldShowDepthBuffer;
	m_ShouldShowDepthBuffer ? std::cout << "\033[35m**(SOFTWARE) DepthBuffer Visualization ON\033[0m\n" : std::cout << "\033[35m**(SOFTWARE) DepthBuffer Visualization OFF\033[0m\n";
}

void Mesh::ToggleNormalMap()
{
	m_NormalMapOn = !m_NormalMapOn;
	m_NormalMapOn ? std::cout << "\033[35m**(SOFTWARE) NormalMap ON\033[0m\n" : std::cout << "\033[35m**(SOFTWARE) NormalMap OFF\033[0m\n";
}

void Mesh::ToggleBoundingBoxVisualization()
{
	m_ShouldShowBoundingBoxes = !m_ShouldShowBoundingBoxes;
	m_ShouldShowBoundingBoxes ? std::cout << "\033[35m**(SOFTWARE) BoundingBox Visualization ON\033[0m\n" : std::cout << "\033[35m**(SOFTWARE) BoundingBox Visualization OFF\033[0m\n";
}

void Mesh::SetResources(ID3D11Device* pDevice, const std::string& diffuseMapFilePath, const std::string& normalMapFilePath, const std::string& specularMapFilePath, const std::string& glossinessMapFilePath)
{
	m_pDiffuseMap = Texture::LoadFromFile(diffuseMapFilePath, pDevice);
	m_pEffect->SetDiffuseMap(m_pDiffuseMap.get());


	if (!normalMapFilePath.empty())
	{
		m_pNormalMap = Texture::LoadFromFile(normalMapFilePath, pDevice);
		m_pEffect->SetNormalMap(m_pNormalMap.get());
	}

	if (!specularMapFilePath.empty())
	{
		m_pSpecularMap = Texture::LoadFromFile(specularMapFilePath, pDevice);
		m_pEffect->SetSpecularMap(m_pSpecularMap.get());
	}

	if (!glossinessMapFilePath.empty())
	{
		m_pGlossinessMap = Texture::LoadFromFile(glossinessMapFilePath, pDevice);
		m_pEffect->SetGlossinessMap(m_pGlossinessMap.get());
	}
}

void Mesh::SetCullingMode(ID3D11DeviceContext* deviceContext)
{
	switch (m_CullMode)
	{
	case CullMode::none:
		deviceContext->RSSetState(m_pNoneCulling);
		break;
	case CullMode::frontface:
		deviceContext->RSSetState(m_pFrontFaceCulling);
		break;
	case CullMode::backface:
		deviceContext->RSSetState(m_pBackFaceFulling);
		break;
	}
}

void Mesh::VertexTransformationFunction(const std::vector<Vertex>& vertices_in, std::vector<Vertex_Out>& vertices_out, const Matrix& worldMatrix, const Camera* pCamera)
{
	vertices_out.clear();
	vertices_out.reserve(vertices_in.size());

	Matrix worldViewProjectionMatrix = worldMatrix * pCamera->GetViewMatrix() * pCamera->GetProjectionMatrix();

	for (int vertexIdx{ 0 }; vertexIdx < vertices_in.size(); ++vertexIdx)
	{
		Vertex_Out outVertex{};
		Vector4 outPoint = worldViewProjectionMatrix.TransformPoint(vertices_in[vertexIdx].position.ToPoint4());

		outPoint.x /= outPoint.w;
		outPoint.y /= outPoint.w;
		outPoint.z /= outPoint.w;

		outVertex.position		= outPoint;
		outVertex.worldPosition = worldMatrix.TransformPoint(vertices_in[vertexIdx].position.ToPoint4());
		outVertex.uv			= vertices_in[vertexIdx].uv;
		outVertex.normal		= worldMatrix.TransformVector(vertices_in[vertexIdx].normal);
		outVertex.tangent		= worldMatrix.TransformVector(vertices_in[vertexIdx].tangent);

		vertices_out.emplace_back(outVertex);
	}
}

void Mesh::RenderTriangle(const std::vector<Vertex_Out>& screenSpaceVertices, int idx0, int idx1, int idx2, float* pDepthBufferPixels, SDL_Surface* pBackBuffer, uint32_t* pBackBufferPixels,const Camera* pCamera, const int& windowWidth, const int& windowHeight)
{
	const Vector4 v0 = screenSpaceVertices[idx0].position;
	const Vector4 v1 = screenSpaceVertices[idx1].position;
	const Vector4 v2 = screenSpaceVertices[idx2].position;

	if (v0 == v1 || v1 == v2 || v2 == v0) return;

	if (!(v0.z > 0 && v0.z < 1) || !(v1.z > 0 && v1.z < 1) || !(v2.z > 0 && v2.z < 1)) return;

	const Vector2 t0 = v0.GetXY();
	const Vector2 t1 = v1.GetXY();
	const Vector2 t2 = v2.GetXY();

	const Vector2 E0 = t1 - t0;
	const Vector2 E1 = t2 - t1;
	const Vector2 E2 = t0 - t2;

	const float normMagnitude = Vector2::Cross(E0, t2 - t0);


	if ((m_CullMode == CullMode::backface && normMagnitude < 0.0f) || (m_CullMode == CullMode::frontface && normMagnitude > 0.0f))
	{
		return;
	}
	const float invMagnitude = 1 / normMagnitude;

	const Vector2 boundingBoxTopLeft{ (std::min)((std::min)(t0.x, t1.x), t2.x), (std::min)((std::min)(t0.y, t1.y), t2.y) }; // std::floor to make sure to floor to the nearest pixel to account for float precision issues
	const Vector2 boundingBoxBottomRight{ std::ceil((std::max)((std::max)(t0.x, t1.x), t2.x)), std::ceil((std::max)((std::max)(t0.y, t1.y), t2.y)) }; // std::ceil to make sure to ceil to the nearest pixel to account for float precision issues

	const int minPx{ (std::max)(static_cast<int>(boundingBoxTopLeft.x), 0) };
	const int maxPx{ (std::min)(static_cast<int>(boundingBoxBottomRight.x), windowWidth) };
	const int minPy{ (std::max)(static_cast<int>(boundingBoxTopLeft.y), 0) };
	const int maxPy{ (std::min)(static_cast<int>(boundingBoxBottomRight.y), windowHeight) };


	for (int px{ minPx }; px < maxPx; ++px)
	{
		for (int py{ minPy }; py < maxPy; ++py)
		{
			if (m_ShouldShowBoundingBoxes)
			{
				ColorRGB boundingBoxColor = { 1.f, 1.f, 1.f };
				boundingBoxColor.MaxToOne();

				//Update Color in Buffer
				pBackBufferPixels[px + py * windowWidth] = SDL_MapRGB(pBackBuffer->format,
				static_cast<uint8_t>(boundingBoxColor.r * 255),
				static_cast<uint8_t>(boundingBoxColor.g * 255),
				static_cast<uint8_t>(boundingBoxColor.b * 255));
				continue;
			}

			Vector2 pixel{ static_cast<float>(px) + 0.5f, static_cast<float>(py) + 0.5f };

			const Vector2 p0 = pixel - t0;
			const Vector2 p1 = pixel - t1;
			const Vector2 p2 = pixel - t2;


			const float W0 = Vector2::Cross(E1, p1) * invMagnitude;
			if (W0 < 0.f) continue;

			const float W1 = Vector2::Cross(E2, p2) * invMagnitude;
			if (W1 < 0.f) continue;

			const float W2 = Vector2::Cross(E0, p0) * invMagnitude;
			if (W2 < 0.f) continue;


			const Vector3 weightedPos = v0 * W0 + v1 * W1 + v2 * W2;

			if (weightedPos.z < pDepthBufferPixels[py + windowHeight * px] && weightedPos.z >= FLT_EPSILON)
			{
				const float interpolatedZ = 1 / (W0 / v0.z + W1 / v1.z + W2 / v2.z);

				if (interpolatedZ > 0 && interpolatedZ < 1)
				{
					const float interpolatedW = 1 / (W0 / v0.w + W1 / v1.w + W2 / v2.w);

					Vector2 uv = (screenSpaceVertices[idx0].uv / v0.w * W0 + screenSpaceVertices[idx1].uv / v1.w * W1 + screenSpaceVertices[idx2].uv / v2.w * W2) * interpolatedW;

					uv.x = std::clamp(uv.x, 0.f, 1.f);
					uv.y = std::clamp(uv.y, 0.f, 1.f);

					ColorRGB finalColor = { 0.025f, 0.025f, 0.025f };

					if (!m_ShouldShowDepthBuffer)
					{
						const Vector4 worldPosition = (screenSpaceVertices[idx0].worldPosition	/ v0.w * W0 + screenSpaceVertices[idx1].worldPosition	/ v1.w * W1 + screenSpaceVertices[idx2].worldPosition	/ v2.w * W2) * interpolatedW;
						const Vector3 normal		= (screenSpaceVertices[idx0].normal			/ v0.w * W0 + screenSpaceVertices[idx1].normal			/ v1.w * W1 + screenSpaceVertices[idx2].normal			/ v2.w * W2) * interpolatedW;
						const Vector3 tangent		= (screenSpaceVertices[idx0].tangent		/ v0.w * W0 + screenSpaceVertices[idx1].tangent			/ v1.w * W1 + screenSpaceVertices[idx2].tangent			/ v2.w * W2) * interpolatedW;

						const Vertex_Out pixelVertex{ {}, worldPosition, uv, normal, tangent };

						finalColor += PixelShading(pixelVertex, pCamera);
					}
					else
					{
						const float remapedInterpolatedZ = Remap(interpolatedZ, 0.985f, 1.f);
						finalColor = { remapedInterpolatedZ, remapedInterpolatedZ, remapedInterpolatedZ };
					}

					finalColor.MaxToOne();
					//Update Color in Buffer
					pBackBufferPixels[px + py * windowWidth] = SDL_MapRGB(pBackBuffer->format,
					                                                      static_cast<uint8_t>(finalColor.r * 255),
					                                                      static_cast<uint8_t>(finalColor.g * 255),
					                                                      static_cast<uint8_t>(finalColor.b * 255));
					pDepthBufferPixels[py + windowHeight * px] = interpolatedZ;

				}

			}

		}
	}
	
}

ColorRGB Mesh::PixelShading(const Vertex_Out& v, const Camera* pCamera)
{
	Vector3 normalToUse{ v.normal };

	// normal maps
	if (m_NormalMapOn)
	{
		const Vector3 crossNormal{ Vector3::Cross(v.normal, v.tangent) };

		const Matrix tangentSpaceAxis{ v.tangent, crossNormal, v.normal, Vector3::Zero };
		const ColorRGB sampledNormal{ m_pNormalMap->Sample(v.uv, SampleMode::kNormalMap) };

		Vector3 _normal{ sampledNormal.r, sampledNormal.g, sampledNormal.b };

		_normal = 2.f * _normal - Vector3{ 1.f, 1.f, 1.f };

		Vector3 transformedNormal{ tangentSpaceAxis.TransformVector(_normal) };
		transformedNormal.Normalize();
		normalToUse = transformedNormal;
	}

	switch (m_CurrentShadingMode)
	{
	case ShadingMode::observedArea:
	{
		const float observedArea{ (std::max)(Vector3::Dot(normalToUse, m_InvLightDirection), 0.f) };
		return { colors::White * observedArea };

		break;
	}
	case ShadingMode::diffuse:
	{
		ColorRGB diffuseColor = m_pDiffuseMap->Sample(v.uv);
		return{ m_Kd * diffuseColor / static_cast<float>(std::numbers::pi) };

		break;
	}
	case ShadingMode::specular:
	{
		const Vector3 viewDirection = Vector3(v.worldPosition.GetXYZ() - pCamera->GetCameraPosition()).Normalized();

		const float glossiness = m_pGlossinessMap->Sample(v.uv).r * m_Shininess;
		const ColorRGB specularColor = m_pSpecularMap->Sample(v.uv);

		const Vector3 reflect = Vector3::Reflect(m_InvLightDirection, normalToUse);
		const float angle = Vector3::Dot(reflect, viewDirection);

		if (angle <= 1.f && angle >= 0.f) // Do this check instead of clamping the angle between 0 and 1 to possibly avoid an unnecessary calculation
		{
			const ColorRGB specReflection = specularColor * powf(angle, glossiness);
			return specReflection;
		}
		return {};

		break;
	}
	case ShadingMode::combined:
	{
		ColorRGB diffuseColor = m_pDiffuseMap->Sample(v.uv);
		//Lambert
		const ColorRGB lambertDiffuse = m_Kd * diffuseColor / static_cast<float>(std::numbers::pi);
		const float observedArea = (std::max)(Vector3::Dot(normalToUse, m_InvLightDirection), 0.f);

		//Phong
		const Vector3 viewDirection = Vector3(v.worldPosition.GetXYZ() - pCamera->GetCameraPosition()).Normalized();
		const float glossiness = m_pGlossinessMap->Sample(v.uv).r * m_Shininess;
		const ColorRGB specularColor = m_pSpecularMap->Sample(v.uv);

		const Vector3 reflect = Vector3::Reflect(m_InvLightDirection, normalToUse);
		const float angle = Vector3::Dot(reflect, viewDirection);

		ColorRGB phong{};

		if (angle <= 1.f && angle >= 0.f) // Do this check instead of clamping the angle between 0 and 1 to possibly avoid an unnecessary calculation
		{
			const ColorRGB specReflection = specularColor * powf(angle, glossiness);
			phong = specReflection;
		}

		return{ (lambertDiffuse * observedArea + phong) };

		break;
	}

	default:
		return {};
		break;
	}
}

float Mesh::Remap(float value, float newMin, float newMax)
{
	return ((std::max)(value, newMin) - newMin) / (newMax - newMin);
}
