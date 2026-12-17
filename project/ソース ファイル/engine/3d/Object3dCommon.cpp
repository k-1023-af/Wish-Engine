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

	ID3D12GraphicsCommandList* cmd = dxCommon_->GetCommandList();

	cmd->SetGraphicsRootSignature(dxCommon_->rootSignature.Get());
	cmd->SetPipelineState(dxCommon_->graphicsPipelineStates[dxCommon_->currentBlendMode].Get());
	cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void Object3dCommon::RootSignature()
{
	//dxCommon_->rootSignature
}

void Object3dCommon::GraphicsPipelineState()
{
	//dxCommon_->graphicsPipelineStates[];
}
