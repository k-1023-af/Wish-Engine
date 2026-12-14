#pragma once
//#include <d3d12.h>
//#include <wrl.h>
//#include <string>
#include "ヘッダー ファイル/engine/math/Function.h"
#include "ヘッダー ファイル/engine/base/TextureManager.h"
#include "ヘッダー ファイル/engine/base/WinApp.h"
#include "ヘッダー ファイル/engine/3d/Model.h"
#include <ヘッダー ファイル/engine/3d/ModelManager.h>

class Object3dCommon;

class Object3d
{
public:
	struct MaterialData {
		std::string textureFilePath;
		uint32_t textureIndex = 0;
	};
	struct VertexData {
		Vector4 position;
		Vector2 texcoord;
		Vector3 normal;
	};
	struct ModelData {
		std::vector<VertexData> vertices;
		MaterialData material;
	};
	struct Material {
		Vector4 color;
		int32_t enableLighting;
		float padding[3];
		Matrix4x4 uvTransform;
	};
	struct TransformationMatrix {
		Matrix4x4 WVP;
		Matrix4x4 World;
	};
	struct DirectionalLight {
		Vector4 color;
		Vector3 direction;
		float intensity;
	};

	static MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);
	static ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);

	void Initialize(Object3dCommon* object3dCommon, std::string textureFilePath);
	void Update();
	void Draw();

	void SetModel(Model* model) { this->model = model; }
	void SetModel(const std::string& filePath);

private:
	Object3dCommon* object3dCommon = nullptr;
	Model* model = nullptr;
	ModelData modelData;
	WorldTransform transform;
	WorldTransform cameraTransform;

	void VertexResource();
	void CreateVertexData();
	void MaterialResource();
	void TransformationMatrixResource();
	void DirectionalLightResource();


	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;


	VertexData* vertexData = nullptr;
	Material* materialData = nullptr;
	TransformationMatrix* transformationMatrixData = nullptr;
	DirectionalLight* light = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView;

};

