#include "ヘッダー ファイル/engine/Camera.h"
#include <ヘッダー ファイル/engine/base/WinApp.h>

Camera::Camera()
	: transform({ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } })
	, fovY(0.45f)
	, aspectRatio(float(kClientWidth) / float(kClientHeight))
	, nearClip(0.1f)
	, farClip(100.0f)
	, worldMatrix(MakeAffineMatrix(transform.scale, transform.rotate, transform.translate))
	, viewMatrix(Inverse(worldMatrix))
	, projectionMatrix(MakePerspectiveFovMatrix(fovY, aspectRatio, nearClip, farClip))
	, viewProjectionmatrix(Multiply(viewMatrix, projectionMatrix))
{}

void Camera::Update()
{

	worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	viewMatrix = Inverse(worldMatrix);
	projectionMatrix = MakePerspectiveFovMatrix(fovY, aspectRatio, nearClip, farClip);
	viewProjectionmatrix = Multiply(viewMatrix, projectionMatrix);
}
