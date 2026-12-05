#pragma once
#include <string>
#include <wrl.h>
#include <externals/DirectXTex/d3dx12.h>
#include <externals/DirectXTex/DirectXTex.h>
#include <ヘッダー ファイル/engine/base/DirectXCommon.h>


class TextureManager
{
public:
	static TextureManager* GetInstance();

	void Initialize(DirectXCommon* dxCommon);
	void Finalize();

	void LoadTexture(const std::string& filePath);
	void ReleaseIntermediateResources();
	uint32_t GetTextureIndexByFilePath(const std::string& filePath);
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(uint32_t textureIndex);
	const DirectX::TexMetadata& GetMetaData(uint32_t textureIndex);
	ID3D12Resource* GetTextureResource(uint32_t textureIndex) const;

private:
	static TextureManager* instance;
	static uint32_t kSRVIndexTop;

	DirectXCommon* dxCommon_;

	struct TextureData {
		std::string filePath;
		DirectX::TexMetadata metadata;
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource;
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
	};
	std::vector<TextureData> textureDatas;

	TextureManager() = default;
	~TextureManager() = default;
	TextureManager(TextureManager&) = delete;
	TextureManager& operator=(TextureManager&) = delete;

};

