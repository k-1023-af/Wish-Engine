#include "ヘッダー ファイル/engine/2d/Sprite.h"
#include "ヘッダー ファイル/engine/2d/SpriteCommon.h"

void Sprite::Initialize(SpriteCommon* spriteCommon, std::string textureFilePath, uint32_t textureIndex)
{
	this->spriteCommon = spriteCommon;
	TextureManager::GetInstance()->LoadTexture(textureFilePath);
	textureIndex_ = TextureManager::GetInstance()->GetTextureIndexByFilePath(textureFilePath);

	if (textureIndex != UINT32_MAX) {
		textureIndex_ = textureIndex;
		AdjustTextureSize();

		size_ = textureSize_;
	}

	VertexResource();
	IndexResource();
	MaterialResource();
	TransformationMatrixResource();

	CreateVertexData();
	CreateIndexData();

	AdjustTextureSize();
}

void Sprite::Update()
{
	//overwrite VertexResource data
	//overwrite IndexResource data

	//create Transform information
	//create Transform to WorldMatrix
	//Create ViewMatrix and assign MakeIdentity
	//Create ProjectionMatrix and write parallel projection onto it


	float left = 0.0f - anchorPoint_.x;
	float right = 1.0f - anchorPoint_.x;
	float top = 0.0f - anchorPoint_.y;
	float bottom = 1.0f - anchorPoint_.y;

	if (isFlipX_) {
		left = -left;
		right = -right;
	}
	if (isFlipY_) {
		top = -top;
		bottom = -bottom;
	}

	vertexData[0].position = { left, bottom, 0.0f, 1.0f };
	vertexData[1].position = { left, top, 0.0f, 1.0f };
	vertexData[2].position = { right, bottom, 0.0f, 1.0f };
	vertexData[3].position = { right, top, 0.0f, 1.0f };

	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex_);

	
	float tex_left = textureLeftTop_.x / metadata.width;
	float tex_right = (textureLeftTop_.x + textureSize_.x) / metadata.width;
	float tex_top = textureLeftTop_.y / metadata.height;
	float tex_bottom = (textureLeftTop_.y + textureSize_.y) / metadata.height;

	vertexData[0].texcoord = { tex_left, tex_bottom };
	vertexData[1].texcoord = { tex_left, tex_top };
	vertexData[2].texcoord = { tex_right, tex_bottom };
	vertexData[3].texcoord = { tex_right, tex_top };
	

	transform_.scale = { size_.x, size_.y, 1.0f };
	transform_.rotate = { 0.0f, 0.0f, rotation_ };
	transform_.translate = { position_.x, position_.y, 0.0f };


	Matrix4x4 viewMatrix; 
	MakeIdentity4x4(viewMatrix);
	
	////WVP Matrix を作って書き込む
	Matrix4x4 worldMatrix = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
	Matrix4x4 projectionMatrix = MakeOrthographicMatrix(0.0f, 0.0f, float(kClientWidth), float(kClientHeight), 0.0f, 100.0f);
	Matrix4x4 worldViewProjectionMatrix = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));

	transformationMatrixData->WVP = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));
	transformationMatrixData->World = worldMatrix;
}

void Sprite::Draw()
{
	ID3D12GraphicsCommandList* cmd = spriteCommon->GetDxCommon()->GetCommandList();

	//VertexBufferView & IndexBufferView settings
	cmd->IASetVertexBuffers(0, 1, &vertexBufferView);
	cmd->IASetIndexBuffer(&indexBufferView);

	//TransformationResource & MaterialResource Constant Buffer location settings
	cmd->SetGraphicsRootConstantBufferView(0, transformationMatrixResource_->GetGPUVirtualAddress());
	cmd->SetGraphicsRootConstantBufferView(1, materialResource_->GetGPUVirtualAddress());
	
	////Safety check for textureSrvHandle_ before setting the descriptor table
	//if (textureSrvHandle_.ptr == 0) {
	//	// use default texture or skip drawing. 
	//	// //(OutputDebugStringA("Sprite::Draw - textureSrvHandle_ is not set.\n");
	//	return;
	//}

	// Texture //SRV DescriptorTable header settings
	//cmd->SetGraphicsRootDescriptorTable(2, textureSrvHandle_);
	cmd->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex_));

	// Draw
	cmd->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

void Sprite::VertexResource()
{
	vertexResource_ = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(VertexData) * 4);
	vertexResource_->SetName(L"vertexResourceSprite");

	vertexBufferView.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = sizeof(VertexData) * 4;
	vertexBufferView.StrideInBytes = sizeof(VertexData);

	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
}

void Sprite::CreateVertexData()
{
	vertexData[0].position = { 0.0f, 1.0f, 0.0f, 1.0f };
	vertexData[0].texcoord = { 0.0f, 1.0f };
	vertexData[0].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[1].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	vertexData[1].texcoord = { 0.0f, 0.0f };
	vertexData[1].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[2].position = { 1.0f, 1.0f, 0.0f, 1.0f };
	vertexData[2].texcoord = { 1.0f, 1.0f };
	vertexData[2].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[3].position = { 1.0f, 0.0f, 0.0f, 1.0f };
	vertexData[3].texcoord = { 1.0f, 0.0f };
	vertexData[3].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[4].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	vertexData[4].texcoord = { 0.0f, 0.0f };
	vertexData[4].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[5].position = { 1.0f, 1.0f, 0.0f, 1.0f };
	vertexData[5].texcoord = { 1.0f, 1.0f };
	vertexData[5].normal = { 0.0f, 0.0f, -1.0f };
}

void Sprite::IndexResource()
{
	//Index (combine 2 triangles)
	indexResource_ = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(uint32_t) * 6);
	indexResource_->SetName(L"indexResourceSprite");

	indexBufferView.BufferLocation = indexResource_->GetGPUVirtualAddress();
	indexBufferView.SizeInBytes = sizeof(uint32_t) * 6;
	indexBufferView.Format = DXGI_FORMAT_R32_UINT;

	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));
}

void Sprite::CreateIndexData()
{
	indexData_[0] = 0;
	indexData_[1] = 1;
	indexData_[2] = 2;
	indexData_[3] = 1;
	indexData_[4] = 3;
	indexData_[5] = 2;
}

void Sprite::MaterialResource()
{
	//Material Resource for Lighting 
	materialResource_ = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(Material));
	materialResource_->SetName(L"materialResourceSprite");

	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));
	materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f }; //Lighting color
	materialData->enableLighting = 0;
	materialData->uvTransform;
	MakeIdentity4x4(materialData->uvTransform);
}

void Sprite::TransformationMatrixResource()
{
	////transform 
	transformationMatrixResource_ = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
	transformationMatrixResource_->SetName(L"transformationMatrixResourceSprite");
	
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));
	
	transformationMatrixData->WVP = MakeIdentity4x4(transformationMatrixData->WVP);
	transformationMatrixData->World;
	MakeIdentity4x4(transformationMatrixData->World);
}

void Sprite::AdjustTextureSize()
{
	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex_);

	textureLeftTop_ = { 0.0f ,0.0f };
	textureSize_.x = static_cast<float>(metadata.width);
	textureSize_.y = static_cast<float>(metadata.height);

}
