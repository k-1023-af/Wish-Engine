#pragma once
//#include <d3d12.h>
//#include <wrl.h>
//#include <string>
#include "ヘッダー ファイル/engine/math/Function.h"
#include "ヘッダー ファイル/engine/base/WinApp.h"
#include "ヘッダー ファイル/engine/base/TextureManager.h"

class ModelCommon;

class Model
{
public:
	void Initialize(ModelCommon* modelCommon);
	void Draw();

private:
	ModelCommon* modelCommon_ = nullptr;
	Material* materialData = nullptr;

	void VertexResource();
	void MaterialResource();

	
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;

	

};

