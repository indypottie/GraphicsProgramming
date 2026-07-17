#pragma once

//-----------------------------------------------------
// Include Files
//-----------------------------------------------------
#include <string>

//-----------------------------------------------------
// Texture Class									 
//-----------------------------------------------------

enum class SampleMode : uint8_t
{
	kRegular,
	kNormalMap,
	kNone
};

using namespace dae;

class Texture final
{
public:
	~Texture();				// Destructor

	// -------------------------
	// Copy/move constructors and assignment operators
	// -------------------------    
	Texture(const Texture& other) = default;
	Texture(Texture&& other) noexcept = default;
	Texture& operator=(const Texture& other) = default;
	Texture& operator=(Texture&& other) noexcept = default;

	//-------------------------------------------------
	// Member functions						
	//-------------------------------------------------
	static std::unique_ptr<Texture> LoadFromFile(const std::string& filePath, ID3D11Device* pDevice);

	ID3D11ShaderResourceView* GetSRV() const;


	//software
	ColorRGB Sample(const Vector2& uv, SampleMode sampleMode = SampleMode::kRegular) const;

private:
	//-------------------------------------------------
	// Private member functions								
	//-------------------------------------------------
	Texture(SDL_Surface* pSurface, ID3D11Device* pDevice);

	//-------------------------------------------------
	// Datamembers								
	//-------------------------------------------------
	SDL_Surface* m_pSurface			{ nullptr };
	uint32_t*	 m_pSurfacePixels	{ nullptr };

	ID3D11Texture2D* m_pResource;
	ID3D11ShaderResourceView* m_pSRV;


	// Software
	const float m_To255{ 1.f / 255.f };

};