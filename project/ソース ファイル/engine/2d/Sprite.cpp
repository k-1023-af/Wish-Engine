#include "ヘッダー ファイル/engine/2d/Sprite.h"
#include "ヘッダー ファイル/engine/2d/SpriteCommon.h"

void Sprite::Initialize(SpriteCommon* spriteCommon)
{
	this->spriteCommon = spriteCommon;

	VertexResource();
	IndexResource();
	MaterialResource();
	TransformationMatrixResource();

	//VertexBufferView	(simply set the values)
	vertexBufferView.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = sizeof(VertexData) * 6;
	vertexBufferView.StrideInBytes = sizeof(VertexData);
	
	//IndexBufferView	(simply set the values)
	indexBufferView.BufferLocation = indexResource_->GetGPUVirtualAddress();
	indexBufferView.SizeInBytes = sizeof(uint32_t) * 6;
	indexBufferView.Format = DXGI_FORMAT_R32_UINT;

	materialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);;
	materialData->enableLighting = false;
	materialData->uvTransform = MakeIdentity4x4(materialData->uvTransform);
	transformationMatrixData->WVP = MakeIdentity4x4(transformationMatrixData->WVP);
	transformationMatrixData->World = MakeIdentity4x4(transformationMatrixData->World);

	//VertexResource	(obtain address for overwriting VertexResource and write it to vertexData)
	//IndexResource		(obtain address for overwriting IndexResource and write it to IndexData)
	//MaterialResource	(obtain address for overwriting MaterialResource and write it to materialData)
	//TransformationResource	(obtain address for overwriting TransformationResource and write it to transformationMatrixData)

	CreateVertexData();
	CreateIndexData();
}

void Sprite::Update()
{
	//overwrite VertexResource data
	//overwrite IndecResource data

	//create Transform information
	//create Transform to WorldMatrix
	//Create ViewMatrix and assign MakeIdentity
	//Create ProjectionMatrix and write parallel projection onto it

	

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
	//VertexBufferView settings
	//IndexBufferView settings
	
	//Materaial Constant Buffer location settings
	//TransformationMatrix Constant Buffer location settings

	//SRV DescriptorTable header settings
	// Draw!	(DrawCall)

	ID3D12GraphicsCommandList* cmd = spriteCommon->GetDxCommon()->GetCommandList();

	cmd->IASetVertexBuffers(0, 1, &vertexBufferView);
	cmd->IASetIndexBuffer(&indexBufferView);

	cmd->SetGraphicsRootConstantBufferView(0, transformationMatrixResource_->GetGPUVirtualAddress());
	cmd->SetGraphicsRootConstantBufferView(1, materialResource_->GetGPUVirtualAddress());
	
	cmd->SetGraphicsRootDescriptorTable(2, textureSrvHandle_);
	cmd->DrawInstanced(6, 1, 0, 0);
}

void Sprite::VertexResource()
{

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(VertexData) * 6);
	vertexResource->SetName(L"vertexResourceSprite");

	/*D3D12_VERTEX_BUFFER_VIEW vertexBufferViewSprite{};
	vertexBufferViewSprite.BufferLocation = vertexResourceSprite->GetGPUVirtualAddress();
	vertexBufferViewSprite.SizeInBytes = sizeof(VertexData) * 6;
	vertexBufferViewSprite.StrideInBytes = sizeof(VertexData);*/

	
	vertexResource->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
	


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
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(uint32_t) * 6);
	indexResource->SetName(L"indexResourceSprite");
	D3D12_INDEX_BUFFER_VIEW indexBufferView{};
	indexBufferView.BufferLocation = indexResource->GetGPUVirtualAddress();
	indexBufferView.SizeInBytes = sizeof(uint32_t) * 6;
	indexBufferView.Format = DXGI_FORMAT_R32_UINT;

	indexResource->Map(0, nullptr, reinterpret_cast<void**>(&indexData));
	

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
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResourceSprite = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(Material));
	materialResourceSprite->SetName(L"materialResourceSprite");
	Material* materialSpriteData = nullptr;
	materialResourceSprite->Map(0, nullptr, reinterpret_cast<void**>(&materialSpriteData));
	materialSpriteData->color = { 1.0f, 1.0f, 1.0f, 1.0f }; //Lighting color
	materialSpriteData->enableLighting = 0;
	//materialSpriteData->lightingMode = 1;
	//materialSpriteData->halfLambertPower = 2.0f;

}

void Sprite::TransformationMatrixResource()
{

	////transform 
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource = spriteCommon->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
	transformationMatrixResource->SetName(L"transformationMatrixResourceSprite");
	Matrix4x4* transformationMatrixData = nullptr;
	transformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));
	*transformationMatrixData = MakeIdentity4x4(*transformationMatrixData);

	WorldTransform transformSprite{ { 1.0f, 1.0f, 1.0f}, { 0.0f, 0.0f, 0.0f }, {0.0f, 0.0f, 0.0f} };
}
