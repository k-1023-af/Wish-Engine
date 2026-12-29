#include "ヘッダー ファイル/engine/2d/ParticleEmitter.h"
//#include "ヘッダー ファイル/engine/2d/ParticleManager.h"
#include <cassert>

ParticleEmitter::ParticleEmitter(ParticleManager* particleManager, const std::string& name, const WorldTransform& transform, uint32_t count, float frequency)
	: particleManager_(particleManager)
	, name_(name)
	, transform_(transform)
	, count_(count)
	, frequency_(frequency)
	, frequencyTime_(0.0f)
{
	assert(particleManager_);
}

void ParticleEmitter::Update(float deltaTime)
{
	if (!isActive_) { return; }

	frequencyTime_ += deltaTime;
	if (frequency_ <= frequencyTime_) {
		Emit();
		frequencyTime_ -= frequency_; //in order to preserve remainder to timing stays accurate
	}
}

void ParticleEmitter::Emit()
{
	if (particleManager_ && count_ > 0) {
		particleManager_->Emit(name_, transform_.translate, count_, settings_);
	}
}
