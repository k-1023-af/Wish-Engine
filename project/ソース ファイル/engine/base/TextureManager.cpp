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
	//auto it = std::find_if(
	//	textureDatas.begin(),
	//	textureDatas.end(),
	//	[&](TextureData& textureData) { return textureData.filePath == filePath; }
	//);
	//if (it != textureDatas.end()) { return; }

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

	//uint32_t srvIndex = static_cast<uint32_t>(textureDatas.size() - 1) + kSRVIndexTop;
	//uint32_t srvIndex = static_cast<uint32_t>(textureDatas.size()) + kSRVIndexTop;
	//assert(textureDatas.size() + kSRVIndexTop < DirectXCommon::kMaxSRVCount);

	textureData.srvIndex = srvManager_->Allocate();
	textureData.srvHandleCPU = srvManager_->GetCPUDescriptorHandle(textureData.srvIndex);
	textureData.srvHandleGPU = srvManager_->GetGPUDescriptorHandle(textureData.srvIndex);
	//textureData.srvHandleCPU = dxCommon_->GetSRVCPUDescriptorHandle(srvIndex);
	//textureData.srvHandleGPU = dxCommon_->GetSRVGPUDescriptorHandle(srvIndex);

	srvManager_->CreateSRVforTexture2D(textureData.srvIndex, textureData.resource.Get(), metadata.format, static_cast<UINT>(metadata.mipLevels));

	//D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	//srvDesc.Format = metadata.format;
	//srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	//srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	//srvDesc.Texture2D.MipLevels = static_cast<UINT>(metadata.mipLevels);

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
	//auto it = std::find_if(
	//	textureDatas.begin(),
	//	textureDatas.end(),
	//	[&](TextureData& textureData) { return textureData.filePath == filePath; }
	//);
	//if (it != textureDatas.end()) {
	//	uint32_t textureIndex = static_cast<uint32_t>(std::distance(textureDatas.begin(), it));
	//	return textureIndex;
	//}
	//
	//assert(0);
	//return 0;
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
