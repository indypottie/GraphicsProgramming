//---------------------------
// Include Files
//---------------------------
#include "pch.h"
#include "Texture.h"

#include <cassert>

//---------------------------
// Constructor & Destructor
//---------------------------
Texture::Texture(SDL_Surface* pSurface, ID3D11Device* pDevice) :
	m_pSurface(pSurface),
	m_pSurfacePixels(static_cast<uint32_t*>(pSurface->pixels))
{
	DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;
	D3D11_TEXTURE2D_DESC desc{};
	desc.Width = pSurface->w;
	desc.Height = pSurface->h;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = format;
	desc.SampleDesc.Count = 1;
	desc.SampleDesc.Quality = 0;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
	desc.CPUAccessFlags = 0;
	desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

	D3D11_SUBRESOURCE_DATA initData;
	initData.pSysMem = pSurface->pixels;
	initData.SysMemPitch = static_cast<UINT>(pSurface->pitch);
	initData.SysMemSlicePitch = static_cast<UINT>(pSurface->h * pSurface->pitch);

	HRESULT hr = pDevice->CreateTexture2D(&desc, &initData, &m_pResource);
	assert(!FAILED(hr));

	D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc{};
	SRVDesc.Format = format;
	SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	SRVDesc.Texture2D.MipLevels = 1;

	hr = pDevice->CreateShaderResourceView(m_pResource, &SRVDesc, &m_pSRV);
	assert(!FAILED(hr));
}

Texture::~Texture()
{
	if (m_pSurface)
	{
		SDL_FreeSurface(m_pSurface);
		m_pSurface = nullptr;
	}

	m_pSRV->Release();
	m_pResource->Release();
}



//---------------------------
// Member functions
//---------------------------
std::unique_ptr<Texture> Texture::LoadFromFile(const std::string& filePath, ID3D11Device* pDevice)
{
	SDL_Surface* surface = IMG_Load(filePath.c_str());

	if (surface == nullptr)
	{
		std::wcout << L"failed to load image\n";
	}

	return std::unique_ptr<Texture>(new Texture(surface, pDevice));
}

ID3D11ShaderResourceView* Texture::GetSRV() const
{
	return m_pSRV;
}

ColorRGB Texture::Sample(const Vector2& uv, SampleMode sampleMode) const
{
	const int width	 = m_pSurface->w;
	const int height = m_pSurface->h;

	const int px = width  * uv.x;
	const int py = height * uv.y;

	const int pixelCoord{ px + py * width };

	uint8_t r{};
	uint8_t g{};
	uint8_t b{};
	SDL_GetRGB(m_pSurfacePixels[pixelCoord], m_pSurface->format, &r, &g, &b);

	switch (sampleMode)
	{
	case SampleMode::kRegular:
		return ColorRGB{ static_cast<float>(r) * m_To255, static_cast<float>(g) * m_To255, static_cast<float>(b) * m_To255 };
		break;

	case SampleMode::kNormalMap:
		return ColorRGB{ static_cast<float>(r) * m_To255, static_cast<float>(g) * m_To255, static_cast<float>(b) * m_To255 };
		break;

	case SampleMode::kNone:
		return ColorRGB{ static_cast<float>(r), static_cast<float>(g), static_cast<float>(b) };
		break;

	default:
		return {};
		break;
	}
}
