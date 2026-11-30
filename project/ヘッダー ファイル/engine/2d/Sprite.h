#pragma once
#include "ヘッダー ファイル/engine/math/Function.h"
#include "ヘッダー ファイル/engine/base/WinApp.h"

class SpriteCommon;

class Sprite
{
public:

	struct VertexData {
		Vector4 position;
		Vector2 texcoord;
		Vector3 normal;
	};
	struct TransformationMatrix {
		Matrix4x4 WVP;
		Matrix4x4 World;
	};
	struct Material {
		Vector4 color;
		int32_t enableLighting;
		float padding[3];
		Matrix4x4 uvTransform;
	};

	void Initialize(SpriteCommon* spriteCommon);
	void Update();
	void Draw();

	Microsoft::WRL::ComPtr<ID3D12Resource> GetMaterialResource() const { return materialResource_; }
	WorldTransform& GetTransform() { return transform_; }
	void SetTransform(const WorldTransform& t) { transform_ = t; }

private:
	SpriteCommon* spriteCommon = nullptr;

	//Buffer Resource
	//VertexResource(VertexBuffer)
	void VertexResource();
	void CreateVertexData();

	//IndexResource(IndexBuffer)
	void IndexResource();
	void CreateIndexData();

	void MaterialResource(); //Constant Buffer
	void TransformationMatrixResource();	//Constant Buffer
	
	VertexData* vertexData = nullptr;
	uint32_t* indexData = nullptr;
	Material* materialData = nullptr;
	TransformationMatrix* transformationMatrixData = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView;
	D3D12_INDEX_BUFFER_VIEW indexBufferView;

	
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;

	
	WorldTransform transform_{ {1,1,1}, {0,0,0}, {0,0,0} };
	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle_{};   // for the texture

};

