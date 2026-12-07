#pragma once
#include <ヘッダー ファイル/engine/base/DirectXCommon.h>
#include <d3d12.h>

class Object3dCommon
{

public:
	void Initialize(DirectXCommon* dxCommon);
	void CommonDrawSettings();

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

private:
	DirectXCommon* dxCommon_;

	void RootSignature();
	void GraphicsPipelineState();

};

