#pragma once
#include <string>
#include <wrl.h>
#include <unordered_map>
#include <externals/DirectXTex/d3dx12.h>
#include <externals/DirectXTex/DirectXTex.h>
#include <ヘッダー ファイル/engine/base/DirectXCommon.h>

class SrvManager;

class TextureManager
{
public:
	static TextureManager* GetInstance();

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);
	void Finalize();

	void LoadTexture(const std::string& filePath);
	void ReleaseIntermediateResources();

	//=======================================================================
	// Getters
	//=======================================================================
	uint32_t GetTextureIndexByFilePath(const std::string& filePath);
	uint32_t GetSrvIndex(const std::string& filePath);
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(const std::string& filePath);
	const DirectX::TexMetadata& GetMetaData(const std::string& filePath);
	ID3D12Resource* GetTextureResource(const std::string& filePath) const;

private:
	static TextureManager* instance;
	static uint32_t kSRVIndexTop;

	DirectXCommon* dxCommon_ = nullptr;
	SrvManager* srvManager_ = nullptr;

	struct TextureData {
		std::string filePath;
		DirectX::TexMetadata metadata;
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource;
		uint32_t srvIndex;
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
	};
	//std::vector<TextureData> textureDatas;
	std::unordered_map<std::string, TextureData> textureDatas;

	TextureManager() = default;
	~TextureManager() = default;
	TextureManager(TextureManager&) = delete;
	TextureManager& operator=(TextureManager&) = delete;

};

