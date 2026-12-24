#pragma once
#include <ヘッダー ファイル/engine/base/DirectXCommon.h>
#include "ヘッダー ファイル/engine/Camera.h"
#include <d3d12.h>

class Object3dCommon
{

public:
	void Initialize(DirectXCommon* dxCommon);
	void CommonDrawSettings();

	void SetDefaultCamera(Camera* camera) { this->defaultCamera_ = camera; }
	
	DirectXCommon* GetDxCommon() const { return dxCommon_; }
	Camera* GetDefaultCamera() const { return defaultCamera_; }

private:
	DirectXCommon* dxCommon_;
	Camera* defaultCamera_ = nullptr;

	void RootSignature();
	void GraphicsPipelineState();

};

