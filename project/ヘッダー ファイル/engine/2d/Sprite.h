#pragma once
#include <d3d12.h>
#include <wrl.h>
#include "ヘッダー ファイル/engine/math/Function.h"
#include "ヘッダー ファイル/engine/base/WinApp.h"
#include "ヘッダー ファイル/engine/base/TextureManager.h"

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

	void Initialize(SpriteCommon* spriteCommon, std::string textureFilePath);
	void Update();
	void Draw();
	void ChangeTexture(std::string textureFilePath);

	Microsoft::WRL::ComPtr<ID3D12Resource> GetMaterialResource() const { return materialResource_; }
	const Vector2& GetSize() const { return size_; }
	void SetSize(const Vector2& size) { this->size_ = size; }
	float GetRotation() const { return rotation_; }
	void SetRotation(float rotation) { this->rotation_ = rotation; }
	const Vector2& GetPosition() const { return position_; }
	void SetPosition(const Vector2& position) { this->position_ = position; }
	WorldTransform& GetTransform() { return transform_; }
	void SetTransform(const WorldTransform& t) { transform_ = t; }
	const Vector4& GetColor() { return materialData->color; }
	void SetColor(const Vector4& color) { materialData->color = color; }
	void SetTexture(D3D12_GPU_DESCRIPTOR_HANDLE srvHandle) {
		textureSrvHandle_ = srvHandle;
	}
	D3D12_GPU_DESCRIPTOR_HANDLE GetTexture() const { return textureSrvHandle_; }

private:
	SpriteCommon* spriteCommon = nullptr;

	void VertexResource();
	void CreateVertexData();
	void IndexResource();
	void CreateIndexData();
	void MaterialResource(); 
	void TransformationMatrixResource();
	
	VertexData* vertexData = nullptr;
	uint32_t* indexData = nullptr;
	uint32_t textureIndex = 0;
	Material* materialData = nullptr;
	TransformationMatrix* transformationMatrixData = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView;
	D3D12_INDEX_BUFFER_VIEW indexBufferView;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;

	Vector2 size_ = { 640.0f, 360.0f };
	float rotation_ = 0.0f;
	Vector2 position_ = { 0.0f, 0.0f };
	WorldTransform transform_{ {1,1,1}, {0,0,0}, {0,0,0} };
	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle_{};   // for the texture
};

