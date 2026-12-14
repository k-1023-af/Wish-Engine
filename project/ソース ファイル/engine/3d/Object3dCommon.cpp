#include "ヘッダー ファイル/engine/3d/Object3dCommon.h"

void Object3dCommon::Initialize(DirectXCommon* dxCommon)
{
	assert(dxCommon);
	dxCommon_ = dxCommon;

	RootSignature();
	GraphicsPipelineState();
}

void Object3dCommon::CommonDrawSettings()
{
	//RootSignature Command set

	//GraphicsPipelineState Command set

	//Primitive Topology Command set

}

void Object3dCommon::RootSignature()
{
}

void Object3dCommon::GraphicsPipelineState()
{
}
