#include "ヘッダー ファイル/engine/2d/Sprite.h"
#include "ヘッダー ファイル/engine/2d/SpriteCommon.h"

void Sprite::Initialize(SpriteCommon* spriteCommon)
{
	this->spriteCommon = spriteCommon;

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

	Matrix4x4 viewMatrix = MakeIdentity4x4(viewMatrix);
	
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
	
	// Texture //SRV DescriptorTable header settings
	cmd->SetGraphicsRootDescriptorTable(2, textureSrvHandle_);

	// Draw
	cmd->DrawInstanced(6, 1, 0, 0);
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
	vertexData[0].position = { 0.0f, 360.0f, 0.0f, 1.0f };
	vertexData[0].texcoord = { 0.0f, 1.0f };
	vertexData[0].normal.x = vertexData[0].position.x;
	vertexData[0].normal.y = vertexData[0].position.y;
	vertexData[0].normal.z = vertexData[0].position.z;

	vertexData[1].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	vertexData[1].texcoord = { 0.0f, 0.0f };
	vertexData[1].normal.x = vertexData[1].position.x;
	vertexData[1].normal.y = vertexData[1].position.y;
	vertexData[1].normal.z = vertexData[1].position.z;

	vertexData[2].position = { 640.0f, 360.0f, 0.0f, 1.0f };
	vertexData[2].texcoord = { 1.0f, 1.0f };
	vertexData[2].normal.x = vertexData[2].position.x;
	vertexData[2].normal.y = vertexData[2].position.y;
	vertexData[2].normal.z = vertexData[2].position.z;

	vertexData[3].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	vertexData[3].texcoord = { 0.0f, 0.0f };
	vertexData[3].normal.x = vertexData[3].position.x;
	vertexData[3].normal.y = vertexData[3].position.y;
	vertexData[3].normal.z = vertexData[3].position.z;

	vertexData[4].position = { 640.0f, 0.0f, 0.0f, 1.0f };
	vertexData[4].texcoord = { 1.0f, 0.0f };
	vertexData[4].normal.x = vertexData[4].position.x;
	vertexData[4].normal.y = vertexData[4].position.y;
	vertexData[4].normal.z = vertexData[4].position.z;

	vertexData[5].position = { 640.0f, 360.0f, 0.0f, 1.0f };
	vertexData[5].texcoord = { 1.0f, 1.0f };
	vertexData[5].normal.x = vertexData[5].position.x;
	vertexData[5].normal.y = vertexData[5].position.y;
	vertexData[5].normal.z = vertexData[5].position.z;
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
	materialData->uvTransform = MakeIdentity4x4(materialData->uvTransform);
}

void Sprite::TransformationMatrixResource()
{
	////transform 
	transformationMatrixResource_ = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
	transformationMatrixResource_->SetName(L"transformationMatrixResourceSprite");
	
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));
	
	transformationMatrixData->WVP = MakeIdentity4x4(transformationMatrixData->WVP);
	transformationMatrixData->World = MakeIdentity4x4(transformationMatrixData->World);
}
