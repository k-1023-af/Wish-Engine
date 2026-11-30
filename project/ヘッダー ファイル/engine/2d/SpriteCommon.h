#pragma once
#include <ヘッダー ファイル/engine/base/DirectXCommon.h>


class SpriteCommon
{
public:
	void Initialize(DirectXCommon* dxCommon);

	void CommonDrawSettings();

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

private:

	DirectXCommon* dxCommon_;

	void RootSignature();
	void GraphicsPipeline();
};

