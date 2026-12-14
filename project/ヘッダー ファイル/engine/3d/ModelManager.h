#pragma once
#include <map>
#include <string>
#include <wrl.h>
#include <externals/DirectXTex/d3dx12.h>
#include <externals/DirectXTex/DirectXTex.h>
#include "ヘッダー ファイル/engine/math/Function.h"
#include "ヘッダー ファイル/engine/base/WinApp.h"
#include "ヘッダー ファイル/engine/base/TextureManager.h"
#include "ヘッダー ファイル/engine/3d/Model.h"
#include "ヘッダー ファイル/engine/3d/ModelCommon.h"
#include "ヘッダー ファイル/engine/base/DirectXCommon.h"

class ModelManager
{
public:
	static ModelManager* GetInstance();

	void Initialize(DirectXCommon* dxCommon);

	void Finalize();


	void LoadModel(const std::string& filePath);
	Model* FindModel(const std::string& filePath);

private:
	static ModelManager* instance;
	static uint32_t kSRVIndexTop;

	struct ModelData {
		std::string filePath;
		DirectX::TexMetadata metadata;
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource;
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
	};

	ModelCommon* modelCommon = nullptr;
	std::map < std::string, std::unique_ptr<Model>> models;


	ModelManager() = default;
	~ModelManager() = default;
	ModelManager(const ModelManager&) = delete;
	ModelManager& operator=(const ModelManager&) = delete;
};

