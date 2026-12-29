#pragma once
#include <string>
#include <cstdint>
#include "ヘッダー ファイル/engine/math/Function.h" 
#include "ヘッダー ファイル/engine/2d/ParticleManager.h"

class ParticleManager;

class ParticleEmitter
{
public:

	ParticleEmitter(
		ParticleManager* particleManager,
		const std::string& name,
		const WorldTransform& transform,
		uint32_t count,
		float frequency
	);

	void Update(float deltaTime = 1.0f / 60.0f);
	void Emit();

	//=============================================================================
	// Setters
	//=============================================================================
	void SetParticleEmitterSettings(const ParticleManager::ParticleEmitterSettings& settings) { settings_ = settings; }
	void SetTranslate(const Vector3& translate) { transform_.translate = translate; }
	void SetTransform(const WorldTransform& transform) { transform_ = transform; }
	void SetCount(uint32_t count) { count_ = count; }
	void SetFrequency(float frequency) { frequency_ = frequency; }
	void SetActive(bool isActive) { isActive_ = isActive; }

	//=============================================================================
	// Getters
	//=============================================================================
	ParticleManager::ParticleEmitterSettings& GetSettings() { return settings_; }
	const ParticleManager::ParticleEmitterSettings& GetSettings() const { return settings_; }
	const Vector3& GetTranslate() const { return transform_.translate; }
	uint32_t GetCount() const { return count_; }
	float GetFrequency() const { return frequency_; }
	bool IsActive() const { return isActive_; }

private:
	ParticleManager* particleManager_ = nullptr;
	std::string name_;
	WorldTransform transform_{};
	ParticleManager::ParticleEmitterSettings settings_{};
	
	uint32_t count_ = 3;
	float frequency_ = 0.5f;
	float frequencyTime_ = 0.0f;
	bool isActive_ = true;
};

