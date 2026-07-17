#pragma once
#include "Texture.h"

//-----------------------------------------------------
// Include Files
//-----------------------------------------------------


//-----------------------------------------------------
// BaseEffect Class									 
//-----------------------------------------------------
class BaseEffect
{
public:
	BaseEffect()		  = default;				// Constructor
	virtual	~BaseEffect() = default;				// Destructor

	// -------------------------
	// Copy/move constructors and assignment operators
	// -------------------------    
	BaseEffect(const BaseEffect& other)					= default;
	BaseEffect(BaseEffect&& other) noexcept				= default;
	BaseEffect& operator=(const BaseEffect& other)		= default;
	BaseEffect& operator=(BaseEffect&& other) noexcept	= default;

	//-------------------------------------------------
	// Member functions						
	//-------------------------------------------------
	static ID3DX11Effect* LoadEffect(ID3D11Device* pDevice, const std::wstring& assetFile);

	virtual void Update(const dae::Matrix& worldViewProjMatrix, const dae::Matrix& worldMatrix, const dae::Vector3& cameraPosition) = 0;

	virtual void SetDiffuseMap(const Texture* pDiffuseTexture)			const = 0;
	virtual void SetNormalMap(const Texture* pNormalMapTexture)			const = 0;
	virtual void SetSpecularMap(const Texture* pSpecularMapTexture)		const = 0;
	virtual void SetGlossinessMap(const Texture* pGlossinessMapTexture)	const = 0;

	virtual ID3DX11EffectTechnique* GetTechnique() const = 0;

	virtual void CycleTechnique() = 0;


	enum class TechniqueMode : uint8_t
	{
		Point,
		Linear,
		Anisotropic
	};

	static constexpr std::string_view ToString(TechniqueMode mode);

private: 
	//-------------------------------------------------
	// Private member functions								
	//-------------------------------------------------


	//-------------------------------------------------
	// Datamembers								
	//-------------------------------------------------

	
};

constexpr std::string_view BaseEffect::ToString(TechniqueMode mode)
{
	switch (mode)
	{
	case TechniqueMode::Point:       return "POINT";
	case TechniqueMode::Linear:      return "LINEAR";
	case TechniqueMode::Anisotropic: return "ANISOTROPIC";
	}

	return "FAILED";
}