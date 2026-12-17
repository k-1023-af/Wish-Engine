#include "ヘッダー ファイル/engine/3d/Object3d.h"
#include "ヘッダー ファイル/engine/3d/Object3dCommon.h"


Object3d::MaterialData Object3d::LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename)
{
	MaterialData materialData;
	std::string line;
	std::ifstream file(directoryPath + "/" + filename);
	assert(file.is_open());

	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream s(line);
		s >> identifier;

		if (identifier == "map_Kd") {
			std::string textureFilename;
			s >> textureFilename;
			materialData.textureFilePath = directoryPath + "/" + textureFilename;
		}
	}
	return materialData;
}

Object3d::ModelData Object3d::LoadObjFile(const std::string& directoryPath, const std::string& filename)
{
	ModelData modelData;
	std::vector<Vector4> positions;
	std::vector<Vector3> normals;
	std::vector<Vector2> texcoords;
	std::string line;

	std::ifstream file(directoryPath + "/" + filename);
	assert(file.is_open());

	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream s(line);
		s >> identifier;

		if (identifier == "v") {
			Vector4 position;
			s >> position.x >> position.y >> position.z;
			position.w = 1.0f;
			positions.push_back(position);
		}
		else if (identifier == "vt") {
			Vector2 texcoord;
			s >> texcoord.x >> texcoord.y;
			texcoords.push_back(texcoord);
		}
		else if (identifier == "vn") {
			Vector3 normal;
			s >> normal.x >> normal.y >> normal.z;
			normals.push_back(normal);
		}
		else if (identifier == "f") {
			std::vector<VertexData> faceVerts;
			std::string vertexDefinition;

			while (s >> vertexDefinition) {
				std::istringstream v(vertexDefinition);
				uint32_t elementIndices[3] = { 0, 0, 0 };

				for (int32_t element = 0; element < 3; ++element) {
					std::string index;
					std::getline(v, index, '/');
					if (!index.empty()) {
						try {
							elementIndices[element] = static_cast<uint32_t>(std::stoi(index));
						}
						catch (...) {
							elementIndices[element] = 0;
						}
					}
				}
				if (elementIndices[0] == 0 || elementIndices[0] > positions.size()) {
					continue;
				}
				Vector4 position = positions[elementIndices[0] - 1];
				Vector2 texcoord = { 0.0f, 0.0f };
				if (elementIndices[1] > 0 && elementIndices[1] <= texcoords.size()) {
					texcoord = texcoords[elementIndices[1] - 1];
					texcoord.y = 1.0f - texcoord.y; //flip
				}
				Vector3 normal = { 0.0f, 0.0f, 1.0f };
				if (elementIndices[2] > 0 && elementIndices[2] <= normals.size()) {
					normal = normals[elementIndices[2] - 1];
					normal.x *= -1.0f;
				}
				faceVerts.push_back({ position, texcoord, normal });
			}
			for (size_t i = 1; i + 1 < faceVerts.size(); ++i) {
				VertexData v0 = faceVerts[0];
				VertexData v1 = faceVerts[i];
				VertexData v2 = faceVerts[i + 1];

				//front
				modelData.vertices.push_back(v0);
				modelData.vertices.push_back(v2);
				modelData.vertices.push_back(v1);

				//back face (flipped normals + opposite winding)
				VertexData b0 = v0; b0.normal = { -b0.normal.x, -b0.normal.y, -b0.normal.z };
				VertexData b1 = v1; b1.normal = { -b1.normal.x, -b1.normal.y, -b1.normal.z };
				VertexData b2 = v2; b2.normal = { -b2.normal.x, -b2.normal.y, -b2.normal.z };

				modelData.vertices.push_back(b0);
				modelData.vertices.push_back(b1);
				modelData.vertices.push_back(b2);
			}
		}
		else if (identifier == "mtllib") {
			std::string materialFilename;
			s >> materialFilename;
			modelData.material = LoadMaterialTemplateFile(directoryPath, materialFilename);
		}
	}
	return modelData;
}

void Object3d::Initialize(Object3dCommon* object3dCommon, const std::string& directoryPath, const std::string& filename)
{
	assert(object3dCommon);
	this->object3dCommon = object3dCommon;


	modelData = LoadObjFile("Resources", filename);
	assert(!modelData.vertices.empty());

	// Create Resources
	VertexResource();
	MaterialResource();
	TransformationMatrixResource();
	DirectionalLightResource();

	// Texture
	if (!modelData.material.textureFilePath.empty()) {
		TextureManager::GetInstance()->LoadTexture(modelData.material.textureFilePath);
		modelData.material.textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(modelData.material.textureFilePath);
	}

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

	if (!object3dCommon || !vertexResource_ || !transformationMatrixResource_ || !materialResource_) { return; } 

	ID3D12GraphicsCommandList* cmd = object3dCommon->GetDxCommon()->GetCommandList();

	cmd->IASetVertexBuffers(0, 1, &vertexBufferView);
	cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Root signature layout (object path):
	// [0] CBV b0 VS  → TransformationMatrix (WVP + World)
	// [1] CBV b0 PS  → Material
	// [2] Table t0 PS → Texture
	// [3] CBV b1 PS  → DirectionalLight

	cmd->SetGraphicsRootConstantBufferView(0, transformationMatrixResource_->GetGPUVirtualAddress());
	cmd->SetGraphicsRootConstantBufferView(1, materialResource_->GetGPUVirtualAddress());

	if (directionalLightResource_) {
		cmd->SetGraphicsRootConstantBufferView(3, directionalLightResource_->GetGPUVirtualAddress());
	}

	
	extern D3D12_GPU_DESCRIPTOR_HANDLE g_fallbackTexture;

	cmd->SetGraphicsRootDescriptorTable(2, g_fallbackTexture);


	if (model) {
		model->Draw();
	}
	else {
		cmd->DrawInstanced(static_cast<UINT>(modelData.vertices.size()), 1, 0, 0);
	}

	//if (!modelData.material.textureFilePath.empty()) {
	//	TextureManager::GetInstance()->LoadTexture(modelData.material.textureFilePath);
	//	modelData.material.textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(modelData.material.textureFilePath);
	//
	//	OutputDebugStringA(std::format("Loaded texture: {} → index {}\n",
	//		modelData.material.textureFilePath,
	//		modelData.material.textureIndex).c_str());
	//}
}

void Object3d::SetModel(const std::string& filePath)
{
	model = ModelManager::GetInstance()->FindModel(filePath);
}

void Object3d::VertexResource()
{
	// 1. create buffer with vertex count
	size_t vertexCount = modelData.vertices.size();
	assert(vertexCount > 0 && "No vertices loaded from OBJ");

	vertexResource_ = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(VertexData) * vertexCount);
	vertexResource_->SetName(L"vertexResourceObject3d");

	// 2. set up view
	vertexBufferView.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = static_cast<UINT>(sizeof(VertexData) * vertexCount);
	vertexBufferView.StrideInBytes = sizeof(VertexData);

	// 3. upload data
	VertexData* mapped = nullptr;
	HRESULT hr = vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&mapped));
	std::memcpy(mapped, modelData.vertices.data(), sizeof(VertexData) * vertexCount);
	//vertexResource_->Unmap(0, nullptr);

}

void Object3d::MaterialResource()
{
	//Material Resource for Lighting 
	materialResource_ = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(Material));
	materialResource_->SetName(L"materialResourceObject3d");
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

	materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f }; //Lighting color
	materialData->enableLighting = 0;
	materialData->lightingMode = 1;
	materialData->halfLambertPower = 2.0f;
	materialData->uvTransform;
	MakeIdentity4x4(materialData->uvTransform);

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
