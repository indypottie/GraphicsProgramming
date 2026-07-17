//---------------------------
// Include Files
//---------------------------
#include "pch.h"
#include "VehicleEffect.h"

//---------------------------
// Constructor & Destructor
//---------------------------
VehicleEffect::VehicleEffect(ID3D11Device* pDevice, const std::wstring& assetFile)
{
	m_pEffect = LoadEffect(pDevice, assetFile);

	m_TechniqueMode = TechniqueMode::Point;

	m_pPointTechnique = m_pEffect->GetTechniqueByName("PointTechnique");
	m_pLinearTechnique = m_pEffect->GetTechniqueByName("LinearTechnique");
	m_pAnisotropicTechnique = m_pEffect->GetTechniqueByName("AnisotropicTechnique");

	m_pTechnique = m_pEffect->GetTechniqueByName("PointTechnique");
	if (!m_pTechnique->IsValid()) std::wcout << L"Technique not valid\n";


	// matrices
	m_pMatWorldViewProjVariable = m_pEffect->GetVariableByName("gWorldViewProj")->AsMatrix();
	if (!m_pMatWorldViewProjVariable->IsValid()) std::wcout << L"m_pMatWorldViewProjVariable not valid\n";

	m_pWorldMatrixVariable = m_pEffect->GetVariableByName("gWorldMatrix")->AsMatrix();
	if (!m_pWorldMatrixVariable->IsValid()) std::wcout << L"m_pWorldMatrixVariable not valid\n";


	// camera
	m_pCameraPositionVariable = m_pEffect->GetVariableByName("gCameraPos")->AsVector();
	if (!m_pCameraPositionVariable->IsValid()) std::wcout << L"m_pCameraPositionVariable not valid\n";


	//resources
	m_pDiffuseMapVariable = m_pEffect->GetVariableByName("gDiffuseMap")->AsShaderResource();		// diffuse
	if (!m_pDiffuseMapVariable->IsValid()) std::wcout << L"m_pDiffuseMapVariable not valid\n";

	m_pNormalMapVariable = m_pEffect->GetVariableByName("gNormalMap")->AsShaderResource();			// normal
	if (!m_pNormalMapVariable->IsValid()) std::wcout << L"m_pNormalMapVariable not valid\n";

	m_pSpecularMapVariable = m_pEffect->GetVariableByName("gSpecularMap")->AsShaderResource();		// specular
	if (!m_pSpecularMapVariable->IsValid()) std::wcout << L"m_pSpecularMapVariable not valid\n";

	m_pGlossinessMapVariable = m_pEffect->GetVariableByName("gGlossinessMap")->AsShaderResource();	// glossiness
	if (!m_pGlossinessMapVariable->IsValid()) std::wcout << L"m_pGlossinessMapVariable not valid\n";


}

VehicleEffect::~VehicleEffect()
{
	m_pGlossinessMapVariable->Release();
	m_pSpecularMapVariable->Release();
	m_pNormalMapVariable->Release();
	m_pDiffuseMapVariable->Release();
	m_pCameraPositionVariable->Release();
	m_pWorldMatrixVariable->Release();
	m_pMatWorldViewProjVariable->Release();
	m_pTechnique->Release();
	m_pPointTechnique->Release();
	m_pLinearTechnique->Release();
	m_pAnisotropicTechnique->Release();
	m_pEffect->Release();
}


//---------------------------
// Member functions
//---------------------------

void VehicleEffect::Update(const dae::Matrix& worldViewProjMatrix, const dae::Matrix& worldMatrix, const dae::Vector3& cameraPosition)
{
	m_pMatWorldViewProjVariable->SetMatrix(reinterpret_cast<const float*>(&worldViewProjMatrix));
	m_pWorldMatrixVariable->SetMatrix(reinterpret_cast<const float*>(&worldMatrix));
	m_pCameraPositionVariable->AsVector()->SetFloatVector(reinterpret_cast<const float*>(&cameraPosition));
}

ID3DX11Effect* VehicleEffect::GetEffect() const
{
	return m_pEffect;
}

ID3DX11EffectTechnique* VehicleEffect::GetTechnique() const
{
	return m_pTechnique;
}

ID3DX11EffectMatrixVariable* VehicleEffect::GetWorldViewProjMatrix() const
{
	return m_pMatWorldViewProjVariable;
}

ID3DX11EffectMatrixVariable* VehicleEffect::GetWorldMatrix() const
{
	return m_pWorldMatrixVariable;
}

ID3DX11EffectVariable* VehicleEffect::GetCameraPosition() const
{
	return m_pCameraPositionVariable;
}

void VehicleEffect::SetDiffuseMap(const Texture* pDiffuseTexture) const
{
	const HRESULT result = m_pDiffuseMapVariable->SetResource(pDiffuseTexture->GetSRV());

	if (FAILED(result))
	{
		std::wcout << L"Setting the m_pDiffuseMapVariable resource failed\n";
	}
}

void VehicleEffect::SetNormalMap(const Texture* pNormalMapTexture) const
{
	const HRESULT result = m_pNormalMapVariable->SetResource(pNormalMapTexture->GetSRV());

	if (FAILED(result))
	{
		std::wcout << L"Setting the m_pNormalMapVariable resource failed\n";
	}
}

void VehicleEffect::SetSpecularMap(const Texture* pSpecularMapTexture) const
{
	const HRESULT result = m_pSpecularMapVariable->SetResource(pSpecularMapTexture->GetSRV());

	if (FAILED(result))
	{
		std::wcout << L"Setting the m_pSpecularMapVariable resource failed\n";
	}
}

void VehicleEffect::SetGlossinessMap(const Texture* pGlossMapTexture) const
{
	const HRESULT result = m_pGlossinessMapVariable->SetResource(pGlossMapTexture->GetSRV());

	if (FAILED(result))
	{
		std::wcout << L"Setting the m_pGlossinessMapVariable resource failed\n";
	}
}

void VehicleEffect::CycleTechnique()
{
	if (m_TechniqueMode == TechniqueMode::Point)
	{
		m_pTechnique = m_pLinearTechnique;
		m_TechniqueMode = TechniqueMode::Linear;
	}
	else if (m_TechniqueMode == TechniqueMode::Linear)
	{
		m_pTechnique = m_pAnisotropicTechnique;
		m_TechniqueMode = TechniqueMode::Anisotropic;
	}
	else if (m_TechniqueMode == TechniqueMode::Anisotropic)
	{
		m_pTechnique = m_pPointTechnique;
		m_TechniqueMode = TechniqueMode::Point;
	}


	std::cout << "\033[32m**(HARDWARE) Sampler State = " << ToString(m_TechniqueMode) << " \033[0m\n";
}