#pragma once
//#include <d3d12.h>
//#include <wrl.h>
//#include <string>
#include "ヘッダー ファイル/engine/math/Function.h"
#include "ヘッダー ファイル/engine/base/TextureManager.h"
#include "ヘッダー ファイル/engine/base/WinApp.h"
#include "ヘッダー ファイル/engine/Camera.h"
#include "ヘッダー ファイル/engine/3d/Model.h"
#include <ヘッダー ファイル/engine/3d/ModelManager.h>

class Object3dCommon;

class Object3d
{
public:
	struct TransformationMatrix {
		Matrix4x4 WVP;
		Matrix4x4 World;
	};
	struct DirectionalLight {
		Vector4 color;
		Vector3 direction;
		float intensity;
	};

	//===============================================================================
	//	Main Loop
	//===============================================================================
	void Initialize(Object3dCommon* object3dCommon, const std::string& directoryPath, const std::string& filename);
	void Update();
	void Draw();
	
	//===============================================================================
	//	Setter
	//===============================================================================
	void SetModel(Model* model) { this->model = model; }
	void SetModel(const std::string& filePath);
	void SetTexture(const std::string& textureFilePath);
	void SetColor(const Vector4& color);
	void SetScale(const Vector3& scale) { this->transform.scale = scale; }
	void SetRotate(const Vector3& rotate) { this->transform.rotate = rotate; }
	void SetTranslate(const Vector3& translate) { this->transform.translate = translate; }
	void SetCamera(Camera* camera) { this->camera = camera; }
	void SetCameraTransform(const WorldTransform& camera) { this->cameraTransform = camera; }

	//===============================================================================
	//	Getter
	//===============================================================================
	const Vector3& GetScale() const { return transform.scale; }
	const Vector3& GetRotate() const { return transform.rotate; }
	const Vector3& GetTranslate() const { return transform.translate; }

private:
	Object3dCommon* object3dCommon = nullptr;
	Model* model = nullptr;
	Camera* camera = nullptr;
	WorldTransform transform;
	WorldTransform cameraTransform;

	void TransformationMatrixResource();
	void DirectionalLightResource();

	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;

	TransformationMatrix* transformationMatrixData = nullptr;
	DirectionalLight* light = nullptr;

};

