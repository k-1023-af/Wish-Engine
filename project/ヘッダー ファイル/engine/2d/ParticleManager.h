#pragma once
#include "ヘッダー ファイル/engine/base/SrvManager.h"
#include "ヘッダー ファイル/engine/base/DirectXCommon.h"
#include "ヘッダー ファイル/engine/math/Function.h"
#include <ヘッダー ファイル/engine/base/TextureManager.h>
#include <ヘッダー ファイル/engine/base/WinApp.h>
#include <ヘッダー ファイル/engine/Camera.h>
#include <random>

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
	struct ParticleEmitterSettings {
		Vector3 spawnRangeMin = { -1.0f, -1.0f, -1.0f };
		Vector3 spawnRangeMax = {  1.0f,  1.0f,  1.0f };

		Vector3 velocityMin = { -1.0f, -1.0f, -1.0f };
		Vector3 velocityMax = {  1.0f,  1.0f,  1.0f };

		Vector3 scale = { 1.0f,  1.0f,  1.0f };

		Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		bool randomColor = true;

		float lifeTimeMin = 1.0f;
		float lifeTimeMax = 3.0f;
	};

	ParticleManager() = default;

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);
	void Update();
	void Draw();

	void CreateParticleGroup(const std::string name, const std::string textureFilePath);
	void Emit(const std::string name, const Vector3& position, uint32_t count, const ParticleEmitterSettings& settings);

	//==============================================================================================
	// Setters
	//==============================================================================================
	
	void SetParticleEmitterSettings(const ParticleEmitterSettings& settings) { settings_ = settings; }
	void SetTexture(const std::string& groupName, const std::string& texturePath) {
		auto it = particleGroups.find(groupName);
		if (it != particleGroups.end() && it->second.textureFilePath != texturePath) {
			it->second.textureFilePath = texturePath;
			TextureManager::GetInstance()->LoadTexture(texturePath);
			it->second.srvIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(texturePath);
		}
	}
	void SetCamera(Camera* camera) { this->camera = camera; }
	void SetUseBillboard(bool enable) { useBillboard = enable; }
	void SetAccelerationField(const AccelerationField& field) { accelerationField = field; }

	//==============================================================================================
	// Getters
	//==============================================================================================

	ParticleEmitterSettings& GetSettings() { return settings_; }
	const ParticleEmitterSettings& GetSettings() const { return settings_; }
	uint32_t GetParticleCount(const std::string& groupName) const {
		auto it = particleGroups.find(groupName);
		if (it != particleGroups.end()) {
			return it->second.numInstance;
		}
		return 0;
	}

private:
	DirectXCommon* dxCommon = nullptr;
	SrvManager* srvManager = nullptr;
	Camera* camera = nullptr;

	std::unordered_map<std::string, ParticleGroup> particleGroups;
	AccelerationField accelerationField;
	ParticleEmitterSettings settings_{};

	void CreatePipeline();
	void InitializeVertexData();
	void CreateVertexResource();
	void CreateMaterialResource();

	VertexData* vertexData = nullptr;
	uint32_t* indexData = nullptr;
	uint32_t textureIndex = 0;
	std::string textureFilePath;
	std::string groupName_;
	std::string texturePath_;
	Material* materialData = nullptr;
	TransformationMatrix* transformationMatrixData = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView;
	D3D12_INDEX_BUFFER_VIEW indexBufferView;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	
	std::mt19937 randomEngine;

	bool isFlipX_ = false;
	bool isFlipY_ = false;
	bool useBillboard = true;
};

