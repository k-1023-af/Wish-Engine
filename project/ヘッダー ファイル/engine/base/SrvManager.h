#pragma once
#include "ヘッダー ファイル/engine/base/DirectXCommon.h"
#include <d3d12.h>
#include <wrl/client.h>

class SrvManager
{
	void Initialize(/*DirectXCommon* dxCommon*/);

	void CreateSRVforTexture2D(uint32_t srvIndex, ID3D12Resource* pResource, DXGI_FORMAT Format, UINT MipLevels);
	void CreateSRVforStructuredBuffer(uint32_t srvIndex, ID3D12Resource* pResource, UINT numElements, UINT structureByteStride);
	void PreDraw();
	void SetGraphicsRootDescriptorTable(UINT RootParameterIndex, uint32_t srvIndex);

	uint32_t Allocate();
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(uint32_t index);
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(uint32_t index);

private:
	static const uint32_t kMaxSRVCount;
	uint32_t descriptorSize;
	uint32_t useIndex = 0;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap;

	

	DirectXCommon* directXCommon = nullptr;
};

