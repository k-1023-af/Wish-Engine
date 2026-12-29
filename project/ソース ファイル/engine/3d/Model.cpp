#include "ヘッダー ファイル/engine/3d/Model.h"
#include "ヘッダー ファイル/engine/3d/ModelCommon.h"
#include <fstream>
#include <sstream>
#include <cassert>

Model::MaterialData Model::LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename)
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

Model::ModelData Model::LoadObjFile(const std::string& directoryPath, const std::string& filename)
{
	ModelData modelData;
	std::vector<Vector4> positions;
	std::vector<Vector3> normals;
	std::vector<Vector2> texcoords;
	std::string line;

	//std::ifstream file(directoryPath + "/" + filename);
	std::string fullPath = directoryPath + "/" + filename;
	OutputDebugStringA(("Trying to open: " + fullPath + "\n").c_str());

	std::ifstream file(fullPath);
	if (!file.is_open()) {
		OutputDebugStringA("FAILED to open file!\n");
	}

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

void Model::Initialize(ModelCommon* modelCommon, const std::string& directoryPath, const std::string& filename)
{
	assert(modelCommon);
	this->modelCommon = modelCommon;

	if (filename == "sphere.obj") {
		SphereMesh sphere = DrawSphere(16, 1.0f);
		modelData.vertices = std::move(sphere.vertices);
		modelData.material.textureFilePath = "Resources/uvChecker.png";
	}
	else {
		modelData = LoadObjFile(directoryPath, filename);
	}
	assert(!modelData.vertices.empty());
	
	VertexResource();
	MaterialResource();

	if (!modelData.material.textureFilePath.empty()) {
		TextureManager::GetInstance()->LoadTexture(modelData.material.textureFilePath);
		//modelData.material.textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(modelData.material.textureFilePath);
	}
}

void Model::Draw()
{
	//Vertex Buffer settings
	//Material Constant Buffer location settings
	//SRV DescriptorTable header settings
	//DrawCall

	// Root signature layout (object path):
	// [0] CBV b0 VS	→ TransformationMatrix (WVP + World)
	// [1] CBV b0 PS	→ Material
	// [2] Table t0 PS	→ Texture
	// [3] CBV b1 PS	→ DirectionalLight

	if (!modelCommon || !vertexResource_ || !materialResource_) { return; }

	ID3D12GraphicsCommandList* cmd = modelCommon->GetDxCommon()->GetCommandList();

	cmd->IASetVertexBuffers(0, 1, &vertexBufferView);
	cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	cmd->SetGraphicsRootConstantBufferView(1, materialResource_->GetGPUVirtualAddress());

	extern D3D12_GPU_DESCRIPTOR_HANDLE g_fallbackTexture;
	D3D12_GPU_DESCRIPTOR_HANDLE texHandle = g_fallbackTexture;
	
	//if (!modelData.material.textureFilePath.empty()) {
	//	texHandle = TextureManager::GetInstance()->GetSrvHandleGPU(modelData.material.textureFilePath);
	//}

	std::string activeTexture = overrideTextureFilePath_.empty()
		? modelData.material.textureFilePath
		: overrideTextureFilePath_;
	if (!activeTexture.empty()) {
		texHandle = TextureManager::GetInstance()->GetSrvHandleGPU(activeTexture);
	}
	
	cmd->SetGraphicsRootDescriptorTable(2, texHandle);

	cmd->DrawInstanced(static_cast<UINT>(modelData.vertices.size()), 1, 0, 0);
}

void Model::SetTexture(const std::string& textureFilePath)
{
	overrideTextureFilePath_ = textureFilePath;
}

void Model::SetColor(const Vector4& color)
{
	if (materialData) {
		materialData->color = color;
	}
}

void Model::VertexResource()
{
	size_t vertexCount = modelData.vertices.size();
	assert(vertexCount > 0 && "Model has no vertices");

	vertexResource_ = modelCommon->GetDxCommon()->CreateBufferResource(sizeof(VertexData) * vertexCount);
	vertexResource_->SetName(L"vertexResourceSprite");

	vertexBufferView.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = static_cast<UINT>(sizeof(VertexData) * vertexCount);
	vertexBufferView.StrideInBytes = sizeof(VertexData);

	VertexData* mapped = nullptr;
	HRESULT hr = vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&mapped));
	std::memcpy(mapped, modelData.vertices.data(), sizeof(VertexData) * modelData.vertices.size());
}

void Model::MaterialResource()
{
	//Material Resource copied from Object3d class
	materialResource_ = modelCommon->GetDxCommon()->CreateBufferResource(sizeof(Material));
	materialResource_->SetName(L"materialResourceObject3d");
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

	materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f }; //Lighting color
	materialData->enableLighting = 0;
	materialData->lightingMode = 1;
	materialData->halfLambertPower = 2.0f;
	materialData->uvTransform;
	MakeIdentity4x4(materialData->uvTransform);
}
