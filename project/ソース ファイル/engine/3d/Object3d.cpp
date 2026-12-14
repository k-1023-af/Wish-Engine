#include "ヘッダー ファイル/engine/3d/Object3d.h"
#include "ヘッダー ファイル/engine/3d/Object3dCommon.h"


void Object3d::Initialize(Object3dCommon* object3dCommon, std::string textureFilePath)
{
	this->object3dCommon = object3dCommon;
	TextureManager::GetInstance()->LoadTexture(modelData.material.textureFilePath);
	modelData.material.textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(modelData.material.textureFilePath);

	transform = {
		{1.0f, 1.0f, 1.0f},		// scale
		{0.0f, 0.0f, 0.0f},		// rotation
		{0.0f, 0.0f, 0.0f}		// translation
	};
	cameraTransform = {
		{1.0f, 1.0f, 1.0f},		// scale
		{0.3f, 0.0f, 0.0f},		// rotation
		{0.0f, 4.0f, -10.0f}	// translation
	};

	modelData = LoadObjFile("resources", "plane.obj");

	VertexResource();
	CreateVertexData();
	MaterialResource();
	TransformationMatrixResource();
}

void Object3d::Update()
{
	////WVP Matrix を作って書き込む
	Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	Matrix4x4 cameraMatrix = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
	Matrix4x4 viewMatrix = MakeIdentity4x4(cameraMatrix);
	Matrix4x4 projectionMatrix = MakeOrthographicMatrix(0.0f, 0.0f, float(kClientWidth), float(kClientHeight), 0.0f, 100.0f);

	transformationMatrixData->WVP = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));
	transformationMatrixData->World = worldMatrix;
}

void Object3d::Draw()
{
	// VertexBuffer settings
	//TransformationResource & MaterialResource Constant Buffer location settings
	//SRV DescriptorTable header settings
	//Directional Light CBuffer location settings
	//DrawCall

	ID3D12GraphicsCommandList* cmd = object3dCommon->GetDxCommon()->GetCommandList();

	cmd->IASetVertexBuffers(0, 1, &vertexBufferView);

	cmd->SetGraphicsRootConstantBufferView(0, transformationMatrixResource_->GetGPUVirtualAddress());
	cmd->SetGraphicsRootConstantBufferView(3, materialResource_->GetGPUVirtualAddress());

	cmd->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(modelData.material.textureIndex));
	cmd->SetGraphicsRootConstantBufferView(0, directionalLightResource_->GetGPUVirtualAddress());

	cmd->DrawIndexedInstanced(6, 1, 0, 0, 0);

	if (model) {
		model->Draw();
	}
}

void Object3d::SetModel(const std::string& filePath)
{
	model = ModelManager::GetInstance()->FindModel(filePath);
}

void Object3d::VertexResource()
{
	vertexResource_ = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(VertexData) * 4);
	vertexResource_->SetName(L"vertexResourceSprite");

	vertexBufferView.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = sizeof(VertexData) * 4;
	vertexBufferView.StrideInBytes = sizeof(VertexData);

	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

}

void Object3d::CreateVertexData()
{


}

void Object3d::MaterialResource()
{
	//Material Resource for Lighting 
	materialResource_ = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(Material));
	materialResource_->SetName(L"materialResourceObject3d");
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

	materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f }; //Lighting color
	materialData->enableLighting = 0;
	materialData->uvTransform;
	MakeIdentity4x4(materialData->uvTransform);

}

void Object3d::TransformationMatrixResource()
{
	////transform 
	transformationMatrixResource_ = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
	transformationMatrixResource_->SetName(L"transformationMatrixResourceSprite");
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));

	transformationMatrixData->WVP = MakeIdentity4x4(transformationMatrixData->WVP);
	transformationMatrixData->World;
	MakeIdentity4x4(transformationMatrixData->World);
}

void Object3d::DirectionalLightResource()
{
	//Material Resource for Lighting 
	Microsoft::WRL::ComPtr<ID3D12Resource> DirectionalLightResource = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(Material));
	DirectionalLightResource->SetName(L"materialResourceSprite");

	//Material* materialData = nullptr;
	DirectionalLightResource->Map(0, nullptr, reinterpret_cast<void**>(&materialData));
	materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f }; //Lighting color
	materialData->enableLighting = 0;
	//materialSpriteData->lightingMode = 1;
	//materialSpriteData->halfLambertPower = 2.0f;
	//materialSpriteData->uvTransform = {
	//	 1.0f, 1.0f, 1.0f,
	//	 0.0f, 0.0f, 0.0f,
	//	 0.0f, 0.0f, 0.0f 
	//};

	//Directional light values
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResourceLight = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(DirectionalLight));
	materialResourceLight->SetName(L"materialResourceLight");
	DirectionalLight* directionalLightData = nullptr;
	materialResourceLight->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData));
	directionalLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData->direction = { 0.0f, -1.0f, 2.0f };
	directionalLightData->intensity = 1.0f;
	float halfLambertPower = 2.0f;

}
