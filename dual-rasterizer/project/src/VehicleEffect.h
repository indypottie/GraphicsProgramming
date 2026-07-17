#pragma once

//-----------------------------------------------------
// Include Files
//-----------------------------------------------------
#include "BaseEffect.h"

//-----------------------------------------------------
// VehicleEffect Class									 
//-----------------------------------------------------
class VehicleEffect final : public BaseEffect
{
public:
	VehicleEffect(ID3D11Device* pDevice, const std::wstring& assetFile);				// Constructor
	~VehicleEffect() override;															// Destructor

	// -------------------------
	// Copy/move constructors and assignment operators
	// -------------------------    
	VehicleEffect(const VehicleEffect& other) = default;
	VehicleEffect(VehicleEffect&& other) noexcept = default;
	VehicleEffect& operator=(const VehicleEffect& other) = default;
	VehicleEffect& operator=(VehicleEffect&& other) noexcept = default;

	//-------------------------------------------------
	// Member functions						
	//-------------------------------------------------
	void Update(const dae::Matrix& worldViewProjMatrix, const dae::Matrix& worldMatrix, const dae::Vector3& cameraPosition) override;

	ID3DX11Effect* GetEffect()								const;
	ID3DX11EffectTechnique* GetTechnique()					const override;
	ID3DX11EffectMatrixVariable* GetWorldViewProjMatrix()	const;
	ID3DX11EffectMatrixVariable* GetWorldMatrix()			const;

	ID3DX11EffectVariable* GetCameraPosition()				const;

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
	ID3DX11EffectMatrixVariable* m_pWorldMatrixVariable;

	// camera
	ID3DX11EffectVariable* m_pCameraPositionVariable;

	// resources
	ID3DX11EffectShaderResourceVariable* m_pDiffuseMapVariable;
	ID3DX11EffectShaderResourceVariable* m_pNormalMapVariable;
	ID3DX11EffectShaderResourceVariable* m_pSpecularMapVariable;
	ID3DX11EffectShaderResourceVariable* m_pGlossinessMapVariable;

	// techniques
	ID3DX11EffectTechnique* m_pTechnique;
	ID3DX11EffectTechnique* m_pPointTechnique;
	ID3DX11EffectTechnique* m_pLinearTechnique;
	ID3DX11EffectTechnique* m_pAnisotropicTechnique;

	TechniqueMode m_TechniqueMode;
};
