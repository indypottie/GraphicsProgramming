//---------------------------
// Include Files
//---------------------------
#include "pch.h"
#include "FireEffect.h"

//---------------------------
// Constructor & Destructor
//---------------------------
FireEffect::FireEffect(ID3D11Device* pDevice, const std::wstring& assetFile)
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


	//resources
	m_pDiffuseMapVariable = m_pEffect->GetVariableByName("gDiffuseMap")->AsShaderResource();		// diffuse
	if (!m_pDiffuseMapVariable->IsValid()) std::wcout << L"m_pDiffuseMapVariable not valid\n";
}

FireEffect::~FireEffect()
{
	m_pDiffuseMapVariable->Release();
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

void FireEffect::Update(const dae::Matrix& worldViewProjMatrix, const dae::Matrix& worldMatrix, const dae::Vector3& cameraPosition)
{
	m_pMatWorldViewProjVariable->SetMatrix(reinterpret_cast<const float*>(&worldViewProjMatrix));
}

ID3DX11Effect* FireEffect::GetEffect() const
{
	return m_pEffect;
}

ID3DX11EffectTechnique* FireEffect::GetTechnique() const
{
	return m_pTechnique;
}

ID3DX11EffectMatrixVariable* FireEffect::GetWorldViewProjMatrix() const
{
	return m_pMatWorldViewProjVariable;
}

void FireEffect::SetDiffuseMap(const Texture* pDiffuseTexture) const
{
	const HRESULT result = m_pDiffuseMapVariable->SetResource(pDiffuseTexture->GetSRV());

	if (FAILED(result))
	{
		std::wcout << L"Setting the m_pDiffuseMapVariable resource failed\n";
	}
}

void FireEffect::SetNormalMap(const Texture* pNormalMapTexture) const
{
	return;
}

void FireEffect::SetSpecularMap(const Texture* pSpecularMapTexture) const
{
	return;
}

void FireEffect::SetGlossinessMap(const Texture* pGlossMapTexture) const
{
	return;
}

void FireEffect::CycleTechnique()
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
}
