#pragma once
//#include <d3d12.h>
//#include <wrl.h>
//#include <string>
#include "ヘッダー ファイル/engine/math/Function.h"
#include "ヘッダー ファイル/engine/base/WinApp.h"
#include "ヘッダー ファイル/engine/base/TextureManager.h"

class ModelCommon;

class Model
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
		int32_t lightingMode;
		float halfLambertPower;
		float padding;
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

	void Initialize(ModelCommon* modelCommon, const std::string& directorypath, const std::string& filename);
	void Draw();

	//===============================================================================
	//	Setter
	//===============================================================================

	void SetScale(const Vector3& scale) { this->wt.scale = scale; }
	void SetRotate(const Vector3& rotate) { this->wt.rotate = rotate; }
	void SetTranslate(const Vector3& translate) { this->wt.translate = translate; }

	//===============================================================================
	//	Getter
	//===============================================================================

	const Vector3& GetScale() const { return wt.scale; }
	const Vector3& GetRotate() const { return wt.rotate; }
	const Vector3& GetTranslate() const { return wt.translate; }

private:
	ModelCommon* modelCommon = nullptr;
	ModelData modelData;
	Material* materialData = nullptr;
	WorldTransform wt = {};

	void VertexResource();
	void MaterialResource();
	
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
};

