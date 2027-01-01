#include "ヘッダー ファイル/engine/3d/Object3d.h"
#include "ヘッダー ファイル/engine/3d/Object3dCommon.h"

void Object3d::Initialize(Object3dCommon* object3dCommon, const std::string& directoryPath, const std::string& filename)
{
	assert(object3dCommon);
	this->object3dCommon = object3dCommon;
	this->camera = object3dCommon->GetDefaultCamera();

	TransformationMatrixResource();
	DirectionalLightResource();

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
}

void Object3d::Update()
{
	////WVP Matrix を作って書き込む
	Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	Matrix4x4 cameraMatrix = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
	Matrix4x4 viewMatrix = Inverse(cameraMatrix);
	Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, float(kClientWidth) / float(kClientHeight), 0.1f, 100.0f);

	Matrix4x4 worldViewProjectionMatrix;
	if (camera) {
		const Matrix4x4& viewProjectionMatrix = camera->GetViewProjectionMatrix();
		worldViewProjectionMatrix = Multiply(worldMatrix, viewProjectionMatrix);
	}
	else {
		Matrix4x4 viewProjectionMatrix = Multiply(viewMatrix, projectionMatrix);
		worldViewProjectionMatrix = Multiply(worldMatrix, projectionMatrix);
	}

	transformationMatrixData->WVP = worldViewProjectionMatrix;
	transformationMatrixData->World = worldMatrix;
}

void Object3d::Draw()
{
	// VertexBuffer settings
	//TransformationResource & MaterialResource Constant Buffer location settings
	//SRV DescriptorTable header settings
	//Directional Light CBuffer location settings
	//DrawCall

	// Root signature layout (object path):
	// [0] CBV b0 VS	→ TransformationMatrix (WVP + World)
	// [1] CBV b0 PS	→ Material
	// [2] Table t0 PS	→ Texture
	// [3] CBV b1 PS	→ DirectionalLight

	if (!object3dCommon || !model || !transformationMatrixResource_) { return; } 

	ID3D12GraphicsCommandList* cmd = object3dCommon->GetDxCommon()->GetCommandList();

	cmd->SetGraphicsRootConstantBufferView(0, transformationMatrixResource_->GetGPUVirtualAddress());

	if (directionalLightResource_) {
		cmd->SetGraphicsRootConstantBufferView(3, directionalLightResource_->GetGPUVirtualAddress());
	}
		model->Draw();
}

void Object3d::SetModel(const std::string& filePath)
{
	model = ModelManager::GetInstance()->FindModel(filePath);
}

void Object3d::SetTexture(const std::string& textureFilePath)
{
	if (model) {
		model->SetTexture(textureFilePath);
	}
}

void Object3d::SetColor(const Vector4& color)
{
	if (model) {
		model->SetColor(color);
	}
}

void Object3d::TransformationMatrixResource()
{
	////transform 
	transformationMatrixResource_ = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
	transformationMatrixResource_->SetName(L"transformationMatrixResourceObject3d");
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));

	transformationMatrixData->WVP;
	transformationMatrixData->World;
	MakeIdentity4x4(transformationMatrixData->WVP);
	MakeIdentity4x4(transformationMatrixData->World);
}

void Object3d::DirectionalLightResource()
{
	//Material Resource for Lighting 
	directionalLightResource_ = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(DirectionalLight));
	directionalLightResource_->SetName(L"directionalLightResource");

	//Material* materialData = nullptr;
	directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&light));
	light->color		= { 1.0f, 1.0f, 1.0f, 1.0f }; //Lighting color
	light->direction	= { 0.0f, -1.0f, 1.0f };
	light->intensity	= 1.0f;
}
