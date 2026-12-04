#include "ヘッダー ファイル/engine/2d/Sprite.h"
#include "ヘッダー ファイル/engine/2d/SpriteCommon.h"

void Sprite::Initialize(SpriteCommon* spriteCommon, std::string textureFilePath)
{
	this->spriteCommon = spriteCommon;
	TextureManager::GetInstance()->LoadTexture(textureFilePath);
	textureIndex = TextureManager::GetInstance()->GetTectureIndexByFilePath(textureFilePath);
	
	//textureSrvHandle_ = 

	VertexResource();
	IndexResource();
	MaterialResource();
	TransformationMatrixResource();

	CreateVertexData();
	CreateIndexData();
}

void Sprite::Update()
{
	//overwrite VertexResource data
	//overwrite IndexResource data

	//create Transform information
	//create Transform to WorldMatrix
	//Create ViewMatrix and assign MakeIdentity
	//Create ProjectionMatrix and write parallel projection onto it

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
	cmd->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex));

	// Draw
	cmd->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

void Sprite::VertexResource()
{
	vertexResource_ = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(VertexData) * 6);
	vertexResource_->SetName(L"vertexResourceSprite");

	vertexBufferView.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = sizeof(VertexData) * 6;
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

	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData));
}

void Sprite::CreateIndexData()
{
	indexData[0] = 0;
	indexData[1] = 1;
	indexData[2] = 2;
	indexData[3] = 1;
	indexData[4] = 3;
	indexData[5] = 2;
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
