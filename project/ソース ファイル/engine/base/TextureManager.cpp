#include "ヘッダー ファイル/engine/base/TextureManager.h"
#include "ヘッダー ファイル/engine/base/SrvManager.h"
#include <cassert>

using namespace StringUtility;

TextureManager* TextureManager::instance = nullptr;
uint32_t TextureManager::kSRVIndexTop = 1;

TextureManager* TextureManager::GetInstance()
{
	if (!instance)
	{
		instance = new TextureManager();
	}
	return instance;
}

void TextureManager::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager)
{
	assert(dxCommon);
	assert(srvManager);
	dxCommon_ = dxCommon;
	srvManager_ = srvManager;
	textureDatas.reserve(SrvManager::kMaxSRVCount); 
}

void TextureManager::Finalize()
{
	if (instance)
	{
		delete instance;
		instance = nullptr;
	}
}

void TextureManager::LoadTexture(const std::string& filePath)
{
	assert(dxCommon_ && "TextureManager::Initialize must be called first");

	if (textureDatas.contains(filePath)) {
		return;
	}

	assert(srvManager_->CanAllocate());

	DirectX::ScratchImage image{};
	std::wstring wpath = ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(wpath.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);
	assert(SUCCEEDED(hr));

	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_SRGB, 0, mipImages);
	assert(SUCCEEDED(hr));

	const DirectX::TexMetadata& metadata = mipImages.GetMetadata();

	//textureDatas.resize(textureDatas.size() + 1); // Increase the size of the vector to accommodate the new texture
	//TextureData& textureData = textureDatas.back(); // Get a reference to the newly added TextureData
	TextureData& textureData = textureDatas[filePath];
	textureData.filePath = filePath;
	textureData.metadata = metadata;
	textureData.resource = dxCommon_->CreateTextureResource(textureData.metadata);
	assert(textureData.resource);

	textureData.srvIndex = srvManager_->Allocate();
	textureData.srvHandleCPU = srvManager_->GetCPUDescriptorHandle(textureData.srvIndex);
	textureData.srvHandleGPU = srvManager_->GetGPUDescriptorHandle(textureData.srvIndex);

	srvManager_->CreateSRVforTexture2D(textureData.srvIndex, textureData.resource.Get(), metadata.format, static_cast<UINT>(metadata.mipLevels));

	//dxCommon_->GetDevice()->CreateShaderResourceView(textureData.resource.Get(), &srvDesc, textureData.srvHandleCPU);

	textureData.intermediateResource = dxCommon_->UploadTextureData(textureData.resource.Get(), mipImages);

	//textureDatas.push_back(std::move(textureData));
}

void TextureManager::ReleaseIntermediateResources()
{
	for (auto& [key, textureData] : textureDatas) {
		textureData.intermediateResource.Reset();
	}
}

uint32_t TextureManager::GetTextureIndexByFilePath(const std::string& filePath)
{
	assert(textureDatas.contains(filePath));
	return textureDatas.at(filePath).srvIndex;
}

uint32_t TextureManager::GetSrvIndex(const std::string& filePath)
{
	assert(textureDatas.contains(filePath));
	return textureDatas.at(filePath).srvIndex;
}

D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(const std::string& filePath)
{
	assert(textureDatas.contains(filePath));
	return textureDatas.at(filePath).srvHandleGPU;
}

ID3D12Resource* TextureManager::GetTextureResource(const std::string& filePath) const
{
	assert(textureDatas.contains(filePath));
	return textureDatas.at(filePath).resource.Get();
}

const DirectX::TexMetadata& TextureManager::GetMetaData(const std::string& filePath)
{
	assert(textureDatas.contains(filePath));
	return textureDatas.at(filePath).metadata;
}
