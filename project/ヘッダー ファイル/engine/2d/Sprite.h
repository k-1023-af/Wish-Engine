#pragma once
//#include <d3d12.h>
//#include <wrl.h>
//#include <string>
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

	void Initialize(SpriteCommon* spriteCommon, std::string textureFilePath, uint32_t textureIndex = UINT32_MAX);
	void Update();
	void Draw();
	void ChangeTexture(std::string textureFilePath);

	//===========================================================================================================
	// Setters
	//===========================================================================================================
	void SetSize(const Vector2& size) { this->size_ = size; }
	void SetRotation(float rotation) { this->rotation_ = rotation; }
	void SetPosition(const Vector2& position) { this->position_ = position; }
	void SetAnchorPoint(const Vector2& anchorPoint) { this->anchorPoint_ = anchorPoint; }
	void SetTextureLeftTop(const Vector2& textureLeftTop) { this->textureLeftTop_ = textureLeftTop; }
	void SetTextureSize(const Vector2& textureSize) { this->textureSize_ = textureSize; }
	void SetTransform(const WorldTransform& t) { transform_ = t; }
	void SetColor(const Vector4& color) { materialData->color = color; }
	//void SetTexture(D3D12_GPU_DESCRIPTOR_HANDLE srvHandle) {
	//	textureSrvHandle_ = srvHandle;
	//}
	void SetTexture(const std::string& textureFilePath) { textureFilePath_ = textureFilePath; }
	void SetFlipX(const bool& isFlipX) { this->isFlipX_ = isFlipX; }
	void SetFlipY(const bool& isFlipY) { this->isFlipY_ = isFlipY; }
	

	//===========================================================================================================
	// Getters
	//===========================================================================================================
	Microsoft::WRL::ComPtr<ID3D12Resource> GetMaterialResource() const { return materialResource_; }
	D3D12_GPU_DESCRIPTOR_HANDLE GetTexture() const { return textureSrvHandle_; }
	float GetRotation() const { return rotation_; }
	const Vector2& GetSize() const { return size_; }
	const Vector2& GetPosition() const { return position_; }
	const Vector2& GetAnchorPoint() const { return anchorPoint_; }
	const Vector2& GetTextureLeftTop() const { return textureLeftTop_; }
	const Vector2& GetTextureSize() const { return textureSize_; }
	
	WorldTransform& GetTransform() { return transform_; }
	const Vector4& GetColor() { return materialData->color; }
	bool GetFlipX() const { return isFlipX_; }
	bool GetFlipY() const { return isFlipY_; }


private:
	SpriteCommon* spriteCommon = nullptr;

	void VertexResource();
	void CreateVertexData();
	void IndexResource();
	void CreateIndexData();
	void MaterialResource(); 
	void TransformationMatrixResource();
	void AdjustTextureSize();
	
	VertexData* vertexData = nullptr;
	uint32_t* indexData_ = nullptr;
	uint32_t textureIndex_ = 0;
	std::string textureFilePath_;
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
	Vector2 anchorPoint_ = { 0.0f, 0.0f };
	Vector2 textureLeftTop_ = { 0.0f, 0.0f };
	Vector2 textureSize_ = { 100.0f, 100.0f };
	WorldTransform transform_{ {1,1,1}, {0,0,0}, {0,0,0} };
	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandle_{};   // for the texture

	bool isFlipX_ = false;
	bool isFlipY_ = false;
};

