#include "ヘッダー ファイル/engine/2d/SpriteCommon.h"

void SpriteCommon::Initialize(DirectXCommon* dxCommon)
{
	dxCommon_ = dxCommon;

	GraphicsPipeline();

}

void SpriteCommon::CommonDrawSettings()
{

	//RootSignature Command set
	
	// assert(dxCommon->particleRootSignature);
	
	//GraphicsPipelineState Command set
	// assert(dxCommon->particlePipelineStates[currentBlendMode]);
	
	//Primitive Topology Command set

	ID3D12GraphicsCommandList* cmd = dxCommon_->GetCommandList();

	cmd->SetGraphicsRootSignature(dxCommon_->rootSignature.Get());
	cmd->SetPipelineState(dxCommon_->graphicsPipelineStates[dxCommon_->currentBlendMode].Get());
	
	//cmd->SetGraphicsRootConstantBufferView(3, materialResourceLight->GetGPUVirtualAddress());
	cmd->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void SpriteCommon::RootSignature()
{
	HRESULT hr;
	//---------------------------------------------------------
	//	Particle Root Signature
	//----------------------------------------------------------
	D3D12_DESCRIPTOR_RANGE particleRangeVS[1] = {};
	particleRangeVS[0].BaseShaderRegister = 0;
	particleRangeVS[0].NumDescriptors = 1;
	particleRangeVS[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	particleRangeVS[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_DESCRIPTOR_RANGE particleRangePS[1] = {};
	particleRangePS[0].BaseShaderRegister = 0;
	particleRangePS[0].NumDescriptors = 1;
	particleRangePS[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	particleRangePS[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_ROOT_PARAMETER particleRootParams[3] = {};
	// [0] VS : StructuredBuffer<<TransformationMatrix> t0
	particleRootParams[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	particleRootParams[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	particleRootParams[0].DescriptorTable.pDescriptorRanges = particleRangeVS;
	particleRootParams[0].DescriptorTable.NumDescriptorRanges = 1;
	// [1] PS : Material CBV b0
	particleRootParams[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	particleRootParams[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	particleRootParams[1].Descriptor.ShaderRegister = 0;
	// [2] PS Texture t0
	particleRootParams[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	particleRootParams[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	particleRootParams[2].DescriptorTable.pDescriptorRanges = particleRangePS;
	particleRootParams[2].DescriptorTable.NumDescriptorRanges = 1;

	D3D12_STATIC_SAMPLER_DESC particleSamplers[1] = {};
	particleSamplers[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	particleSamplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	particleSamplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	particleSamplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	particleSamplers[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	particleSamplers[0].MaxLOD = D3D12_FLOAT32_MAX;
	particleSamplers[0].ShaderRegister = 0;
	particleSamplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	D3D12_ROOT_SIGNATURE_DESC particleRootSigDesc{};
	particleRootSigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
	particleRootSigDesc.pParameters = particleRootParams;
	particleRootSigDesc.NumParameters = _countof(particleRootParams);
	particleRootSigDesc.pStaticSamplers = particleSamplers;
	particleRootSigDesc.NumStaticSamplers = _countof(particleSamplers);

	ID3DBlob* particleSigBlob = nullptr;
	ID3DBlob* particleErrBlob = nullptr;
	hr = D3D12SerializeRootSignature(&particleRootSigDesc, D3D_ROOT_SIGNATURE_VERSION_1, &particleSigBlob, &particleErrBlob);
	assert(SUCCEEDED(hr));

	//Microsoft::WRL::ComPtr<ID3D12RootSignature> particleRootSignature;
	hr = dxCommon_->GetDevice()->CreateRootSignature(0, particleSigBlob->GetBufferPointer(), particleSigBlob->GetBufferSize(), IID_PPV_ARGS(&dxCommon_->particleRootSignature));
	assert(SUCCEEDED(hr));

}

void SpriteCommon::GraphicsPipeline()
{
	RootSignature();

	D3D12_RASTERIZER_DESC rasterizerDesc{};
	rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;
	rasterizerDesc.CullMode = D3D12_CULL_MODE_NONE;		//D3D12_CULL_MODE_BACK;
	rasterizerDesc.FrontCounterClockwise = FALSE;
	rasterizerDesc.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
	rasterizerDesc.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
	rasterizerDesc.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
	rasterizerDesc.DepthClipEnable = TRUE;
	rasterizerDesc.MultisampleEnable = FALSE;
	rasterizerDesc.AntialiasedLineEnable = FALSE;
	rasterizerDesc.ForcedSampleCount = 0;
	rasterizerDesc.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
}
