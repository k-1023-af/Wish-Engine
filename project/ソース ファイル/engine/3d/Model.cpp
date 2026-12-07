#include "ヘッダー ファイル/engine/3d/Model.h"

void Model::Initialize(ModelCommon* modelCommon)
{
	this->modelCommon_ = modelCommon;

	//TextureManager::GetInstance()->LoadTexture(textureFilePath);
	//textureIndex_ = TextureManager::GetInstance()->GetTextureIndexByFilePath(textureFilePath);

	VertexResource();
	MaterialResource();

	//Texture Read
	//Get Texture number, overwrite variable
}

void Model::Draw()
{
	//Vertex Buffer settings
	//Material Constant Buffer location settings
	//SRV DescriptorTable header settings
	//DrawCall
}
