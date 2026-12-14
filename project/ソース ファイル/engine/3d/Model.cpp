#include "ヘッダー ファイル/engine/3d/Model.h"
#include "ヘッダー ファイル/engine/3d/ModelCommon.h"

void Model::Initialize(ModelCommon* modelCommon, const std::string& directorypath, const std::string& filename)
{
	this->modelCommon = modelCommon;
	modelData = LoadObjFile(directorypath, filename);
	
	VertexResource();
	MaterialResource();

	TextureManager::GetInstance()->LoadTexture(modelData.material.textureFilePath);
	modelData.material.textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(modelData.material.textureFilePath);

}

void Model::Draw()
{
	//Vertex Buffer settings
	//Material Constant Buffer location settings
	//SRV DescriptorTable header settings
	//DrawCall

	ID3D12GraphicsCommandList* cmd = modelCommon->GetDxCommon()->GetCommandList();

	cmd->IASetVertexBuffers(0, 1, &vertexBufferView);

	//cmd->SetGraphicsRootConstantBufferView(0, transformationMatrixResource_->GetGPUVirtualAddress());
	cmd->SetGraphicsRootConstantBufferView(3, materialResource_->GetGPUVirtualAddress());

	cmd->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(modelData.material.textureIndex));
	//cmd->SetGraphicsRootConstantBufferView(0, directionalLightResource_->GetGPUVirtualAddress());

	cmd->DrawIndexedInstanced(6, 1, 0, 0, 0);

	//if (model) {
	//	model->Draw();
	//}
}

void Model::VertexResource()
{
	vertexResource_ = modelCommon->GetDxCommon()->CreateBufferResource(sizeof(VertexData) * 4);
	vertexResource_->SetName(L"vertexResourceSprite");

	vertexBufferView.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = sizeof(VertexData) * 4;
	vertexBufferView.StrideInBytes = sizeof(VertexData);

	//vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
}

void Model::MaterialResource()
{
	//Material Resource copied from Object3d class
	materialResource_ = modelCommon->GetDxCommon()->CreateBufferResource(sizeof(Material));
	materialResource_->SetName(L"materialResourceObject3d");
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

	materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f }; //Lighting color
	materialData->enableLighting = 0;
	materialData->uvTransform;
	MakeIdentity4x4(materialData->uvTransform);
}
