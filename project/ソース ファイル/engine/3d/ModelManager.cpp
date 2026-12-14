#include "ヘッダー ファイル/engine/3d/ModelManager.h"

ModelManager* ModelManager::instance = nullptr;

ModelManager* ModelManager::GetInstance()
{


}

void ModelManager::Initialize(DirectXCommon* dxCommon)
{
	modelCommon = new ModelCommon();
	modelCommon->Initialize(dxCommon);

}

void ModelManager::Finalize()
{
}

void ModelManager::LoadModel(const std::string& filePath)
{
	if (models.contains(filePath)) { return; }

	std::unique_ptr<Model> model = std::make_unique<Model>();
	model->Initialize(modelCommon, "resources", filePath);

	models.insert(std::make_pair(filePath, std::move(model)));



	//---------------------------------------------

	auto it = std::find_if(
		models.begin(),
		models.end(),
		[&](ModelData& modelData) { return modelData.filePath == filePath; }
	);

	if (it != models.end()) { return; }

	assert(dxCommon_ && "ModelManager::Initialize must be called first");

	DirectX::ScratchImage image{};
	std::wstring wpath = StringUtility::ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(wpath.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);
	assert(SUCCEEDED(hr));

	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_SRGB, 0, mipImages);
	assert(SUCCEEDED(hr));

	const DirectX::TexMetadata& metadata = mipImages.GetMetadata();

	//textureDatas.resize(textureDatas.size() + 1); // Increase the size of the vector to accommodate the new texture
	//TextureData& textureData = textureDatas.back(); // Get a reference to the newly added TextureData
	ModelData modelData{};
	modelData.filePath = filePath;
	modelData.metadata = metadata;
	modelData.resource = dxCommon_->CreateTextureResource(modelData.metadata);
	assert(modelData.resource);

	//uint32_t srvIndex = static_cast<uint32_t>(textureDatas.size() - 1) + kSRVIndexTop;
	uint32_t srvIndex = static_cast<uint32_t>(models.size()) + kSRVIndexTop;
	assert(models.size() + kSRVIndexTop < DirectXCommon::kMaxSRVCount);

	modelData.srvHandleCPU = dxCommon_->GetSRVCPUDescriptorHandle(srvIndex);
	modelData.srvHandleGPU = dxCommon_->GetSRVGPUDescriptorHandle(srvIndex);


	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = metadata.format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = static_cast<UINT>(metadata.mipLevels);

	dxCommon_->GetDevice()->CreateShaderResourceView(modelData.resource.Get(), &srvDesc, modelData.srvHandleCPU);

	modelData.intermediateResource = dxCommon_->UploadTextureData(modelData.resource.Get(), mipImages);

	models.push_back(std::move(modelData));

}

Model* ModelManager::FindModel(const std::string& filePath)
{
	if (models.contains(filePath)) {
		return models.at(filePath).get();
	}

	return nullptr;
}
