#pragma once
#include "BaseEffect.h"

//-----------------------------------------------------
// Include Files
//-----------------------------------------------------


//-----------------------------------------------------
// FireEffect Class									 
//-----------------------------------------------------
class FireEffect final : public BaseEffect
{
public:
	FireEffect(ID3D11Device* pDevice, const std::wstring& assetFile);						// Constructor
	~FireEffect() override;																	// Destructor

	// -------------------------
	// Copy/move constructors and assignment operators
	// -------------------------    
	FireEffect(const FireEffect& other) = default;
	FireEffect(FireEffect&& other) noexcept = default;
	FireEffect& operator=(const FireEffect& other) = default;
	FireEffect& operator=(FireEffect&& other) noexcept = default;

	//-------------------------------------------------
	// Member functions						
	//-------------------------------------------------
	void Update(const dae::Matrix& worldViewProjMatrix, const dae::Matrix& worldMatrix, const dae::Vector3& cameraPosition) override;

	ID3DX11Effect* GetEffect()								const;
	ID3DX11EffectTechnique* GetTechnique()					const override;
	ID3DX11EffectMatrixVariable* GetWorldViewProjMatrix()	const;

	void SetDiffuseMap(const Texture* pDiffuseTexture)		const override;

	void SetNormalMap(const Texture* pNormalMapTexture)		const override;
	void SetSpecularMap(const Texture* pSpecularMapTexture) const override;
	void SetGlossinessMap(const Texture* pGlossMapTexture)	const override;

	void CycleTechnique() override;

private:
	//-------------------------------------------------
	// Private member functions								
	//-------------------------------------------------


	//-------------------------------------------------
	// Datamembers								
	//-------------------------------------------------
	ID3DX11Effect* m_pEffect;

	// matrices
	ID3DX11EffectMatrixVariable* m_pMatWorldViewProjVariable;


	// resources
	ID3DX11EffectShaderResourceVariable* m_pDiffuseMapVariable;


	// techniques
	ID3DX11EffectTechnique* m_pTechnique;
	ID3DX11EffectTechnique* m_pPointTechnique;
	ID3DX11EffectTechnique* m_pLinearTechnique;
	ID3DX11EffectTechnique* m_pAnisotropicTechnique;

	TechniqueMode m_TechniqueMode;
};


