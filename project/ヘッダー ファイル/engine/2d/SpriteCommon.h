#pragma once
#include <ヘッダー ファイル/engine/base/DirectXCommon.h>
#include "ヘッダー ファイル/engine/base/TextureManager.h"
#include <d3d12.h>

class SpriteCommon
{
public:
	~SpriteCommon() = default;
	void Initialize(DirectXCommon* dxCommon);

	void CommonDrawSettings();

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

private:
	DirectXCommon* dxCommon_ = nullptr;

	void RootSignature();
	void GraphicsPipeline();
};

