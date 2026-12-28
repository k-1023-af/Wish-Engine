#pragma once
#include "ヘッダー ファイル/engine/base/SrvManager.h"
#include "ヘッダー ファイル/engine/base/DirectXCommon.h"
#include "ヘッダー ファイル/engine/math/Function.h"
#include <ヘッダー ファイル/engine/base/TextureManager.h>
#include <ヘッダー ファイル/engine/base/WinApp.h>
#include <ヘッダー ファイル/engine/Camera.h>

class ParticleManager
{
public:
	static const uint32_t kNumMaxInstance = 100;

	struct ParticleGroup {
		//MaterialData textureFilePath and SRV Index;
		std::string textureFilePath;
		uint32_t srvIndex = 0;
		
		std::list<Particle> particles;

		//Instancing Resource
		Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource;
		uint32_t numInstance = 0;
		uint32_t instancingSrvIndex = 0;

		//Instancing data stored pointer
		ParticleForGPU* instancingData = nullptr;
	};

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);
	void Update();
	void Draw();

	void CreateParticleGroup(const std::string name, const std::string textureFilePath);
	void Emit(const std::string name, const Vector3& position, uint32_t count);

	void SetCamera(Camera* camera) { this->camera = camera; }

private:
	DirectXCommon* dxCommon;
	SrvManager* srvManager;
	Camera* camera = nullptr;

	std::unordered_map<std::string, ParticleGroup> particleGroups;

	void CreatePipeline();
	void InitializeVertexData();
	void CreateVertexResource();
	void VertexBufferView();
	void WriteVertexDataToVertexResource();

	VertexData* vertexData = nullptr;
	uint32_t* indexData = nullptr;
	uint32_t textureIndex = 0;
	std::string textureFilePath;
	Material* materialData = nullptr;
	TransformationMatrix* transformationMatrixData = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView;
	D3D12_INDEX_BUFFER_VIEW indexBufferView;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	//Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	//Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	//Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;

	//Vector2 size_ = { 640.0f, 360.0f };
	//float rotation_ = 0.0f;
	//Vector2 position_ = { 0.0f, 0.0f };
	//Vector2 anchorPoint_ = { 0.0f, 0.0f };
	//Vector2 textureLeftTop_ = { 0.0f, 0.0f };
	//Vector2 textureSize_ = { 100.0f, 100.0f };
	//WorldTransform transform_{ { 1,1,1 },{ 0,0,0 },{ 0,0,0 } };
	//D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle_{};   // for the texture

	bool isFlipX_ = false;
	bool isFlipY_ = false;
};

