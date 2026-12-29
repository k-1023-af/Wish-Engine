#include "ヘッダー ファイル/engine/2d/ParticleManager.h"

void ParticleManager::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager)
{
	assert(dxCommon);
	this->dxCommon = dxCommon;
	assert(srvManager);
	this->srvManager = srvManager;

	// random engine
	std::random_device seedGenerator;
	randomEngine.seed(seedGenerator());
	accelerationField.acceleration = { 15.0f, 0.0f, 0.0f };
	accelerationField.area.min = { -1.0f, -1.0f, -1.0f };
	accelerationField.area.max = { 1.0f, 1.0f, 1.0f };

	// pipeline 
	// Vertex Data (Initialization) 
	// Vertex Resource
	// Vertex Buffer view
	// Vertex Resource Vertex Data storage

	CreatePipeline();
	CreateVertexResource();
	InitializeVertexData();
	CreateMaterialResource();
	//VertexBufferView();
	//WriteVertexDataToVertexResource();
}

void ParticleManager::Update()
{
	assert(camera);

	const float kDeltaTime = 1.0f / 60.0f;

	// Obtain the view matrix and projection matrix from the camera
	const Matrix4x4& viewMatrix = camera->GetViewMatrix();
	const Matrix4x4& projectionMatrix = camera->GetProjectionMatrix();
	const Matrix4x4 viewProjectionMatrix = Multiply(viewMatrix, projectionMatrix);

	// Billboard Matrix 
	Matrix4x4 backToFrontMatrix = MakeIdentity4x4(backToFrontMatrix);
	
	backToFrontMatrix.m[0][0] = viewMatrix.m[0][0];
	backToFrontMatrix.m[0][1] = viewMatrix.m[1][0];
	backToFrontMatrix.m[0][2] = viewMatrix.m[2][0];
	
	backToFrontMatrix.m[1][0] = viewMatrix.m[0][1];
	backToFrontMatrix.m[1][1] = viewMatrix.m[1][1];
	backToFrontMatrix.m[1][2] = viewMatrix.m[2][1];
	
	backToFrontMatrix.m[2][0] = viewMatrix.m[0][2];
	backToFrontMatrix.m[2][1] = viewMatrix.m[1][2];
	backToFrontMatrix.m[2][2] = viewMatrix.m[2][2];
	
	// Process all particle groups
	for (auto& [name, group] : particleGroups) {
		group.numInstance = 0;

		for (auto it = group.particles.begin(); it != group.particles.end();) {
			Particle& p = *it;

			if (p.currentTime >= p.lifeTime) {
				it = group.particles.erase(it);
				continue;
			}
			// Acceleration Field
			if (IsCollision(accelerationField.area, p.transform.translate)) {
				p.velocity.x += accelerationField.acceleration.x * kDeltaTime;
				p.velocity.y += accelerationField.acceleration.y * kDeltaTime;
				p.velocity.z += accelerationField.acceleration.z * kDeltaTime;
			}

			p.transform.translate.x += p.velocity.x * kDeltaTime;
			p.transform.translate.y += p.velocity.y * kDeltaTime;
			p.transform.translate.z += p.velocity.z * kDeltaTime;
			p.currentTime += kDeltaTime;

			if (group.numInstance < kNumMaxInstance) {
				//world matrix (billboard or regular)
				Matrix4x4 worldMatrix = MakeBillboardWorld(
					p.transform.scale,
					p.transform.rotate,
					p.transform.translate,
					backToFrontMatrix,
					useBillboard
				);

				//Composite WVP matrix
				Matrix4x4 worldViewProjectionMatrix = Multiply(worldMatrix, viewProjectionMatrix);

				float alpha = 1.0f - (p.currentTime / p.lifeTime);

				group.instancingData[group.numInstance].World = worldMatrix;
				group.instancingData[group.numInstance].WVP = worldViewProjectionMatrix;
				group.instancingData[group.numInstance].color = {
					p.color.x,
					p.color.y,
					p.color.z,
					alpha
				};
				++group.numInstance;
			}
			++it;
		}
	}

	// remove from the group if they have reached the end of their lifespan
	// calculate (accelerate) the field's influence
	// movement processing (add velocity to coordinate)
	// add elapsed time
	// calculate world matrix
	// composite world view projection matrix
	// write one instancing data entry


	//process all particles within all particle groups using nested for loops

}

void ParticleManager::Draw()
{
	ID3D12GraphicsCommandList* cmd = dxCommon->GetCommandList();
	//Command: Set root signature
	cmd->SetGraphicsRootSignature(dxCommon->particleRootSignature.Get());
	//Common: Set PSO(Pipeline State Object)
	cmd->SetPipelineState(dxCommon->particlePipelineStates[dxCommon->currentBlendMode].Get());
	//Command: Set primitive topology(drawing shape)
	cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	//Command: Set VBV (Vertext Buffer View)
	cmd->IASetVertexBuffers(0, 1, &vertexBufferView);
	
	//Process all particle groups
	for (auto& [name, group] : particleGroups) {
		if (group.numInstance == 0) {
			continue;
		}

	//Command: Set the Descriptor Table for the Texture's SRV
		cmd->SetGraphicsRootDescriptorTable(0, srvManager->GetGPUDescriptorHandle(group.instancingSrvIndex));
		cmd->SetGraphicsRootConstantBufferView(1, materialResource_->GetGPUVirtualAddress());
	//Command: Set the Descriptor Table for the SRV of the instancing Data
		cmd->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(group.textureFilePath));
	//Command: DrawCall(instancingDrawing)
		cmd->DrawInstanced(6, group.numInstance, 0, 0);
	}
}

void ParticleManager::CreateParticleGroup(const std::string name, const std::string textureFilePath)
{
	//Check if the name is already registered and assert
	assert(!particleGroups.contains(name));
	//Create a new empty particle group and register it to the container
	ParticleGroup& particleGroup = particleGroups[name];

	//new particle group
		//* set the texture file path in the material data
	particleGroup.textureFilePath = textureFilePath;
		//* Load the texture (this can be done beforehand)
	TextureManager::GetInstance()->LoadTexture(textureFilePath);
		//* Record the textures's SRV index in the material data
	particleGroup.srvIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(textureFilePath);
		
	// create Instancing Resource and map it
	particleGroup.instancingResource = dxCommon->CreateBufferResource(sizeof(ParticleForGPU) * kNumMaxInstance);
	particleGroup.instancingResource->Map(0, nullptr, reinterpret_cast<void**>(&particleGroup.instancingData));
	particleGroup.numInstance = 0;

	// Initialize matrices to identity
	for (uint32_t i = 0; i < kNumMaxInstance; ++i) {
		MakeIdentity4x4(particleGroup.instancingData[i].WVP);
		MakeIdentity4x4(particleGroup.instancingData[i].World);
		particleGroup.instancingData[i].color = { 1.0f, 1.0f, 1.0f, 1.0f };
	}

		//* Reserve SRV for instancing and record the SRV index
	particleGroup.instancingSrvIndex = srvManager->Allocate();
		//* SRV generation (structured buffer settings)
	srvManager->CreateSRVforStructuredBuffer(
		particleGroup.instancingSrvIndex, 
		particleGroup.instancingResource.Get(), 
		kNumMaxInstance, sizeof(ParticleForGPU)
	);
}		

void ParticleManager::Emit(const std::string name, const Vector3& position, uint32_t count, const ParticleEmitterSettings& settings)
{
	assert(particleGroups.contains(name));
	ParticleGroup& group = particleGroups[name];

	std::uniform_real_distribution<float> distPosX(settings.spawnRangeMin.x, settings.spawnRangeMax.x);
	std::uniform_real_distribution<float> distPosY(settings.spawnRangeMin.y, settings.spawnRangeMax.y);
	std::uniform_real_distribution<float> distPosZ(settings.spawnRangeMin.z, settings.spawnRangeMax.z);

	std::uniform_real_distribution<float> distVelX(settings.velocityMin.x, settings.velocityMax.x);
	std::uniform_real_distribution<float> distVelY(settings.velocityMin.y, settings.velocityMax.y);
	std::uniform_real_distribution<float> distVelZ(settings.velocityMin.z, settings.velocityMax.z);

	std::uniform_real_distribution<float> distColor(0.0f, 1.0f);
	std::uniform_real_distribution<float> distTime(settings.lifeTimeMin, settings.lifeTimeMax);

	for (uint32_t i = 0; i < count; ++i) {
		Particle particle{};
		particle.transform.scale = settings.scale;
		particle.transform.rotate = { 0.0f, 0.0f, 0.0f };
		particle.transform.translate = {
			position.x + distPosX(randomEngine),
			position.y + distPosY(randomEngine),
			position.z + distPosZ(randomEngine)
		};
		particle.velocity = {
			distVelX(randomEngine),
			distVelY(randomEngine),
			distVelZ(randomEngine)
		};
		if (settings.randomColor) {
			particle.color = {
			distColor(randomEngine),
			distColor(randomEngine),
			distColor(randomEngine)

			};
		}
		else {
			particle.color = settings.color;
		}
		
		particle.lifeTime = distTime(randomEngine);
		particle.currentTime = 0.0f;

		group.particles.push_back(particle);
	}
}

void ParticleManager::CreatePipeline()
{
	ID3D12Device* device = dxCommon->GetDevice();

	D3D12_DESCRIPTOR_RANGE descriptorRange[1] = {};
	descriptorRange[0].BaseShaderRegister = 0;
	descriptorRange[0].NumDescriptors = 1;
	descriptorRange[0].RegisterSpace = 0;
	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_DESCRIPTOR_RANGE textureRange[1] = {};
	textureRange[0].BaseShaderRegister = 0;
	textureRange[0].NumDescriptors = 1;
	textureRange[0].RegisterSpace = 0;
	textureRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	textureRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_ROOT_PARAMETER rootParameters[3] = {};
	// [0] VS : Instancing Structured Buffer
	rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	rootParameters[0].DescriptorTable.pDescriptorRanges = descriptorRange;
	rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	rootParameters[0].DescriptorTable.NumDescriptorRanges = 1;
	// 
	// [1] PS : Material Constant Buffer View
	rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[1].Descriptor.ShaderRegister = 0;
	// [2] PS : Texture SRV
	rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[2].DescriptorTable.pDescriptorRanges = textureRange;
	rootParameters[2].DescriptorTable.NumDescriptorRanges = 1; // _countof(descriptorRange);

	D3D12_STATIC_SAMPLER_DESC staticSamplers[1] = {};
	staticSamplers[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	staticSamplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	staticSamplers[0].MaxLOD = D3D12_FLOAT32_MAX;
	staticSamplers[0].ShaderRegister = 0;
	staticSamplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	
	D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature{};
	descriptionRootSignature.Flags =
		D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
	descriptionRootSignature.pParameters = rootParameters;
	descriptionRootSignature.NumParameters = _countof(rootParameters);
	descriptionRootSignature.pStaticSamplers = staticSamplers;
	descriptionRootSignature.NumStaticSamplers = _countof(staticSamplers);
	
	Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob;
	Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;
	HRESULT hr = D3D12SerializeRootSignature(&descriptionRootSignature,
		D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
	hr = device->CreateRootSignature(0,
		signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(),
		IID_PPV_ARGS(&dxCommon->particleRootSignature));
	assert(SUCCEEDED(hr));

	D3D12_INPUT_ELEMENT_DESC inputElementDescs[3] = {};
	inputElementDescs[0].SemanticName = "POSITION";
	inputElementDescs[0].SemanticIndex = 0;
	inputElementDescs[0].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	inputElementDescs[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	inputElementDescs[1].SemanticName = "TEXCOORD";
	inputElementDescs[1].SemanticIndex = 0;
	inputElementDescs[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	inputElementDescs[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	inputElementDescs[2].SemanticName = "NORMAL";
	inputElementDescs[2].SemanticIndex = 0;
	inputElementDescs[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	inputElementDescs[2].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc{};
	inputLayoutDesc.pInputElementDescs = inputElementDescs;
	inputLayoutDesc.NumElements = _countof(inputElementDescs);

	// Compile Shaders
	ComPtr<IDxcBlob> particleVSBlob = dxCommon->CompileShader(L"Resources/shaders/Particle.VS.hlsl", L"vs_6_0");
	ComPtr<IDxcBlob> particlePSBlob = dxCommon->CompileShader(L"Resources/shaders/Particle.PS.hlsl", L"ps_6_0");
	assert(particleVSBlob != nullptr);
	assert(particlePSBlob != nullptr);

	// Rasterizer & Depth Stencil
	//Rasterizer State
	D3D12_RASTERIZER_DESC rasterizerDesc{};
	rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;
	rasterizerDesc.CullMode = D3D12_CULL_MODE_NONE;		//D3D12_CULL_MODE_BACK;
	rasterizerDesc.DepthClipEnable = TRUE;
	
	D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};
	depthStencilDesc.DepthEnable = true;
	//depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
	depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	depthStencilDesc.StencilEnable = false;

	// Base PSO Desc & Create for each blend mode
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
	psoDesc.pRootSignature = dxCommon->particleRootSignature.Get();
	psoDesc.InputLayout = { inputElementDescs, _countof(inputElementDescs) };
	psoDesc.VS = { particleVSBlob->GetBufferPointer(), particleVSBlob->GetBufferSize() };
	psoDesc.PS = { particlePSBlob->GetBufferPointer(), particlePSBlob->GetBufferSize() };
	psoDesc.RasterizerState = rasterizerDesc;
	psoDesc.NumRenderTargets = 1;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.SampleDesc.Count = 1;
	psoDesc.SampleMask = UINT_MAX;
	psoDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
	
	for (int i = 0; i < kCountOfBlendMode; ++i) {
		D3D12_GRAPHICS_PIPELINE_STATE_DESC iPSOdesc = psoDesc;
		iPSOdesc.BlendState = dxCommon->CreateBlendDesc(i);

		D3D12_DEPTH_STENCIL_DESC ds = depthStencilDesc;
		ds.DepthWriteMask = (i == kBlendModeNone)
			? D3D12_DEPTH_WRITE_MASK_ALL
			: D3D12_DEPTH_WRITE_MASK_ZERO;
		iPSOdesc.DepthStencilState = ds;


		hr = dxCommon->GetDevice()->CreateGraphicsPipelineState(&iPSOdesc, IID_PPV_ARGS(&dxCommon->particlePipelineStates[i]));
		assert(SUCCEEDED(hr));
	}
	
}

void ParticleManager::InitializeVertexData()
{
	vertexData[0].position = { 0.0f, 1.0f, 0.0f, 1.0f };
	vertexData[0].texcoord = { 0.0f, 1.0f };
	vertexData[0].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[1].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	vertexData[1].texcoord = { 0.0f, 0.0f };
	vertexData[1].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[2].position = { 1.0f, 1.0f, 0.0f, 1.0f };
	vertexData[2].texcoord = { 1.0f, 1.0f };
	vertexData[2].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[3].position = { 1.0f, 0.0f, 0.0f, 1.0f };
	vertexData[3].texcoord = { 1.0f, 0.0f };
	vertexData[3].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[4].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	vertexData[4].texcoord = { 0.0f, 0.0f };
	vertexData[4].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[5].position = { 1.0f, 1.0f, 0.0f, 1.0f };
	vertexData[5].texcoord = { 1.0f, 1.0f };
	vertexData[5].normal = { 0.0f, 0.0f, -1.0f };
}

void ParticleManager::CreateVertexResource()
{
	vertexResource_ = dxCommon->CreateBufferResource(sizeof(VertexData) * 6);
	vertexResource_->SetName(L"vertexResourceParticle");

	vertexBufferView.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = sizeof(VertexData) * 6;
	vertexBufferView.StrideInBytes = sizeof(VertexData);

	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
}

void ParticleManager::CreateMaterialResource()
{
	materialResource_ = dxCommon->CreateBufferResource(sizeof(Material));
	materialResource_->SetName(L"materialResourceParticle");
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

	materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	materialData->enableLighting = 0;	// 0 for particles

	//// uvTransform
	//materialData->uvTransform = {
	//	1.0f, 1.0f, 1.0f,
	//	0.0f, 1.0f, 0.0f,
	//	0.0f, 0.0f, 1.0f
	//};
}

//void ParticleManager::VertexBufferView()
//{
//	D3D12_VERTEX_BUFFER_VIEW VertexBufferView{};
//	VertexBufferView.BufferLocation = VertexResource->GetGPUVirtualAddress();
//	VertexBufferView.SizeInBytes = UINT(sizeof(VertexData) * modelDataInstance.vertices.size());
//	VertexBufferView.StrideInBytes = sizeof(VertexData);
//}
//
//void ParticleManager::WriteVertexDataToVertexResource()
//{
//	VertexData* mapped = nullptr;
//	VertexResource->Map(0, nullptr, reinterpret_cast<void**>(&mapped));
//	std::memcpy(mapped, modelDataInstance.vertices.data(),
//		sizeof(VertexData) * modelDataInstance.vertices.size());
//	VertexResource->Unmap(0, nullptr);
//}
