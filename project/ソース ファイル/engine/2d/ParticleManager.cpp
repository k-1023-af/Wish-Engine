#include "ヘッダー ファイル/engine/2d/ParticleManager.h"
#include <random>

void ParticleManager::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager)
{
	assert(dxCommon);
	this->dxCommon = dxCommon;
	assert(srvManager);
	this->srvManager = srvManager;

	// random engine
	std::random_device seedGenerator;
	std::mt19937 randomEngine(seedGenerator());


	// pipeline 

	// Vertex Data (Initialization)
	// Vertex Resources
	// Vertex Buffer view
	// Vertex Resource Vertex Data overwrite

}
