#pragma once
#include "ヘッダー ファイル/engine/base/SrvManager.h"
#include "ヘッダー ファイル/engine/base/DirectXCommon.h"

class ParticleManager
{
public:

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);

private:
	DirectXCommon* dxCommon;
	SrvManager* srvManager;

};

