#include <Windows.h>
#include <cstdint>
#include <string>
#include <format>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <chrono>
#include <vector>
#include <xaudio2.h>
#include <random>
#include <numbers>
//#include <d3d12.h>
//#include <dxgi1_6.h>
//#include <cassert>
//#include <strsafe.h>
//#include <dbghelp.h>
//#include <dxgidebug.h>
//#include <dxcapi.h>
//#include <cmath>

//#define DIRECTINPUT_VERSION	0x800
//#include <dinput.h>
#include "ヘッダー ファイル/engine/DebugCamera.h"
#include <wrl.h>
#include "ヘッダー ファイル/engine/ImguiManager.h"
#include "ヘッダー ファイル/engine/base/Input.h"
#include "ヘッダー ファイル/engine/base/WinApp.h"
#include "ヘッダー ファイル/engine/base/DirectXCommon.h"
#include "ヘッダー ファイル/engine/base/Logger.h"
#include "ヘッダー ファイル/engine/base/StringUtility.h"
#include <ヘッダー ファイル/engine/base/TextureManager.h>
#include "ヘッダー ファイル/engine/math/Function.h"
#include "ヘッダー ファイル/engine/2d/SpriteCommon.h"
#include "ヘッダー ファイル/engine/2d/Sprite.h"
#include "ヘッダー ファイル/engine/3d/Object3dCommon.h"
#include "ヘッダー ファイル/engine/3d/Object3d.h"
#include <ヘッダー ファイル/engine/3d/ModelCommon.h>
#include <ヘッダー ファイル/engine/3d/Model.h>
#include "ヘッダー ファイル/engine/3d/ModelManager.h"
#include "ヘッダー ファイル/engine/ImguiManager.h"
#include "externals/DirectXTex/DirectXTex.h"
#include "externals/DirectXTex/d3dx12.h"

#ifdef USE_IMGUI

#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_dx12.h"
#include "externals/imgui/imgui_impl_win32.h"
//extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
#endif
#include <ヘッダー ファイル/engine/base/SrvManager.h>
#include <ヘッダー ファイル/engine/2d/ParticleManager.h>
#include <ヘッダー ファイル/engine/2d/ParticleEmitter.h>


#pragma comment(lib, "xaudio2.lib")
#pragma comment(lib, "dxcompiler.lib")
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "DirectXTex.lib")
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
//#pragma comment(lib, "Dbghelp.lib")

//float pi = 3.14f;
float particleLifeTime = 2.0f;

bool useDebugCamera = false;
bool useBillboard = true;
bool useInstancing = true;
bool useEmitter = false;
bool randomColor = false;
bool fadeOut = false;

bool isLight = false;

bool showSprite = false;

bool showModel1 = false;
bool showModel2 = true;
bool showModel2Object = true;
bool showModel2Particles = true;


SoundData SoundLoadWave(const char* filename) {
	
	//1. File open
	std::ifstream file;

	file.open(filename, std::ios_base::binary);

	assert(file.is_open());

	//2. Read .wav data (convert audio files to .wav format beforehand)
	RiffHeader riff;
	file.read((char*)&riff, sizeof(riff));

	if (strncmp(riff.chunk.id, "RIFF", 4) != 0) {
		assert(0 && "Not a valid Wave file");
	}
	if (strncmp(riff.type, "WAVE", 4) != 0) {
		assert(0 && "Not a valid Wave file");
	}

	FormatChunk format = {};
	ChunkHeader data = {};
	while (file.read((char*)&data, sizeof(ChunkHeader))) {
		if (strncmp(data.id, "fmt", 3) == 0) {  // "fmt "
			format.chunk = data;
			assert(format.chunk.size <= sizeof(format.fmt));
			file.read((char*)&format.fmt, format.chunk.size);
		}
		else if (strncmp(data.id, "data", 4) == 0) {
			break;  // Found data chunk
		}
		else {
			// Skip unknown chunk
			file.seekg(data.size, std::ios_base::cur);
		}
	}
	if (strncmp(data.id, "data", 4) != 0) {
		assert(0 && "data chunk not found");
	}

	char* pBuffer = new char[data.size];
	file.read(pBuffer, data.size);

	file.close();

	//3. File close

	//4. return read sound data
	

	SoundData soundData = {};

	soundData.wfex = format.fmt;
	soundData.pBuffer = reinterpret_cast<BYTE*>(pBuffer);
	soundData.bufferSize = data.size;

	return soundData;
}

void SoundUnload(SoundData* soundData) {
	delete[] soundData->pBuffer;

	soundData->pBuffer = 0;
	soundData->bufferSize = 0;
	soundData->wfex = {};
}

IXAudio2SourceVoice* pSourceVoice = nullptr;
bool isSoundPlaying = false;

void SoundPlayWave(IXAudio2* xAudio2, const SoundData& soundData, bool play) {
	HRESULT hr;

	//1. Create source voice
	if (!pSourceVoice) {
		//IXAudio2SourceVoice* pSourceVoice = nullptr;
		hr = xAudio2->CreateSourceVoice(&pSourceVoice, &soundData.wfex);
		assert(SUCCEEDED(hr));
	}

	//2. Reproduced wave data settings
	if (play) {
		pSourceVoice->Stop(0);
		pSourceVoice->FlushSourceBuffers();

		XAUDIO2_BUFFER buf{};
		buf.pAudioData = soundData.pBuffer;
		buf.AudioBytes = soundData.bufferSize;
		buf.Flags = XAUDIO2_END_OF_STREAM;

		//3. Start produced data
		hr = pSourceVoice->SubmitSourceBuffer(&buf);
		hr = pSourceVoice->Start();
	}
	else {
		pSourceVoice->Stop(0);
		pSourceVoice->FlushSourceBuffers();
	}
}

Particle MakeNewParticle(std::mt19937& randomEngine, const Vector3& translate, const Vector4& baseColor) {
	std::uniform_real_distribution<float> distribution(-1.0f, 1.0f);
	Vector3 randomTranslate{ distribution(randomEngine), distribution(randomEngine), distribution(randomEngine) };

	Particle particle;
	particle.transform.scale = { 1.0f, 1.0f, 1.0f };
	particle.transform.rotate = { 0.0f, 0.0f, 0.0f };
	particle.transform.translate = { 
		randomTranslate.x + distribution(randomEngine), 
		randomTranslate.y + distribution(randomEngine), 
		randomTranslate.z + distribution(randomEngine) 
	};
	
	particle.velocity = { distribution(randomEngine), distribution(randomEngine), distribution(randomEngine) };
	
	if (randomColor){
		std::uniform_real_distribution<float> colorDist(0.0f, 1.0f);
		particle.color = { distribution(randomEngine), distribution(randomEngine), distribution(randomEngine), 1.0f };
	}
	else {
		particle.color = baseColor;
	}

	particle.lifeTime = particleLifeTime;
	particle.currentTime = 0.0f;

	return particle;
}

std::list<Particle> Emit(const Emitter& emitter, std::mt19937& randomEngine, const Vector4& baseColor) {
	std::list<Particle> particles;
	for (uint32_t i = 0; i < emitter.count; ++i) {
		particles.push_back(MakeNewParticle(randomEngine, emitter.transform.translate, baseColor));
	}
	return particles;
}

WorldTransform transform = {
	{ 1.0f, 1.0f, 1.0f }, // scale
	{ 0.0f, 0.0f, 0.0f }, // rotate
	{ 0.0f, 0.0f, 0.0f }  // translate
};

WorldTransform cameraTransform = {
	{ 1.0f, 1.0f, 1.0f }, // scale
	{ std::numbers::pi_v<float> / 3.0f, std::numbers::pi_v<float>, 0.0f }, // rotate
	{ 0.0f, 10.0f, 10.0f } // translate (move camera back along z-axis)
};

WorldTransform uvTransformSprite = { 
	{ 1.0f, 1.0f, 1.0f }, // scale
	{ 0.0f, 0.0f, 0.0f }, // rotate
	{ 0.0f, 0.0f, 0.0f },  // translate
};

D3D12_GPU_DESCRIPTOR_HANDLE g_fallbackTexture = {};

const float kDeltaTime = 1.0f / 60.0f;
std::random_device seedGenerator;
std::mt19937 randomEngine(seedGenerator());

BYTE gKeys[256] = {};
DIMOUSESTATE gMouseState = {};
//LPDIRECTINPUT8 gDirectInput = nullptr;
//LPDIRECTINPUTDEVICE8 gKeyboard = nullptr;
//LPDIRECTINPUTDEVICE8 gMouse = nullptr;


/// /chrono system clock

std::chrono::system_clock::time_point now = std::chrono::system_clock::now();

std::chrono::time_point<std::chrono::system_clock, std::chrono::seconds>
nowSeconds = std::chrono::time_point_cast<std::chrono::seconds>(now);

std::chrono::zoned_time localTime{ std::chrono::current_zone(), nowSeconds };

std::string dateString = std::format("{:%Y%m%d %H%M%S}", localTime);

std::string logFilePath = std::string("logs/") + dateString + ".log";

std::ofstream logStream(logFilePath);

///// <chrono> end	/////

///// <ConvertString.cpp> start	/////


LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
#ifdef USE_IMGUI
	if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
		return true;
	}
#endif
	switch (msg) {
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProc(hwnd, msg, wparam, lparam);
}

Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(const Microsoft::WRL::ComPtr<ID3D12Device>& device, UINT width, UINT height) {
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	resourceDesc.Width = width;
	resourceDesc.Height = height;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;
	heapProperties.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;      
	heapProperties.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;       

	D3D12_CLEAR_VALUE depthClearValue{};
	depthClearValue.DepthStencil.Depth = 1.0f;
	depthClearValue.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;

	Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
	HRESULT hr = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE,
		&depthClearValue,
		IID_PPV_ARGS(&resource)
	);
	assert(SUCCEEDED(hr));

	return resource;
}

//Healper function to create Descriptor Heap
Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(
	const Microsoft::WRL::ComPtr<ID3D12Device>& device, D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible)
{
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap = nullptr;
	D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc{};
	descriptorHeapDesc.Type = heapType;
	descriptorHeapDesc.NumDescriptors = numDescriptors;
	descriptorHeapDesc.Flags = shaderVisible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	HRESULT hr = device->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(&descriptorHeap));
	assert(SUCCEEDED(hr));
	return descriptorHeap;
}


DirectX::ScratchImage LoadTexture(const std::string& filePath) {
	DirectX::ScratchImage image{};
	std::wstring filePathW = ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);
	assert(SUCCEEDED(hr));

	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_SRGB, 0, mipImages);
	assert(SUCCEEDED(hr));

	return mipImages;
}

//===========================================================================================================================================================
// WinMain Start
//==========================================================================================================================================================

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	//assert(false && "assertのテストだよ");

	//SetUnhandledExceptionFilter(ExportDump);

	CoInitializeEx(0, COINIT_MULTITHREADED);



	//////////----------select model and texture data -------------------
	int selectModel[2] = { 0, 0 };
	int modelTexture[2][8] = {
		{ 0, 0, 0, 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0, 0, 0, 0 },
	};
	Vector4 modelColor[2] = {
	{ 1.0f, 1.0f, 1.0f, 1.0f }, // Model 1 color
	{ 1.0f, 1.0f, 1.0f, 1.0f }  // Model 2 color
	};

#pragma region
	WinApp* winApp = nullptr;
	winApp = new WinApp();
	winApp->Initialize();

	Input* input = nullptr;
	input = new Input();
	input->Initialize(winApp);

	DebugCamera debugCamera;
	debugCamera.Initialize();

	DirectXCommon* dxCommon = new DirectXCommon();
	dxCommon->Initialize(winApp);

	SrvManager* srvManager = new SrvManager();
	srvManager->Initialize(dxCommon);

	TextureManager::GetInstance()->Initialize(dxCommon, srvManager);

	const char* textureFiles[] = {
	"Resources/uvChecker.png",
	"Resources/monsterBall.png",
	"Resources/sample.png",
	"Resources/checkerboard.png",
	"Resources/grid.png",
	"Resources/fence.png",
	"Resources/particle.png"
	};
	const char* textureNames[] = {
		"uvChecker", "monsterball", "sample", "checkerboard", "grid", "fence", "particle"
	};

	TextureManager* textureManager = TextureManager::GetInstance();
	for (const char* path : textureFiles) {
		textureManager->LoadTexture(path);
	}

	Object3dCommon* object3dCommon = new Object3dCommon();
	object3dCommon->Initialize(dxCommon);

	Camera* camera = new Camera();
	camera->SetRotate({ 0.0f, 0.0f, 0.0f });
	camera->SetTranslate({ 0.0f, 0.0f, -10.0f });
	object3dCommon->SetDefaultCamera(camera);

	ParticleManager* particleManager = new ParticleManager();
	particleManager->Initialize(dxCommon, srvManager);
	particleManager->CreateParticleGroup("default", "Resources/particle.png");
	particleManager->SetCamera(camera);

	WorldTransform emitterTransform{};
	emitterTransform.scale = { 1.0f, 1.0f, 1.0f };
	emitterTransform.rotate = { 0.0f, 0.0f, 0.0f };
	emitterTransform.translate = { 0.0f, 0.0f, 0.0f };
	ParticleEmitter defaultEmitter(
		particleManager,
		"default",
		emitterTransform,
		3,
		0.5f
	);

	particleManager->Emit("default", { 0.0f, 0.0f, 5.0f }, 10, {});

	ModelCommon* modelCommon = new ModelCommon();
	modelCommon->Initialize(dxCommon);

	SpriteCommon* spriteCommon = new SpriteCommon();
	spriteCommon->Initialize(dxCommon);

	Sprite* sprite = new Sprite();
	sprite->Initialize(spriteCommon, "Resources/uvChecker.png");

	ModelManager::GetInstance()->Initialize(dxCommon);

	const char* modelFiles[] = {
		"plane.obj",
		"multiMesh.obj",
		"axis.obj",
		"multiMaterial.obj",
		"sphere.obj",
		"utah_teapot.obj",
		"bunny.obj",
		"suzanne.obj",
		"fence.obj"
	};

	const char* modelNames[] = {
		"plane.obj",
		"multiMesh.obj",
		"axis.obj",
		"multiMaterial.obj",
		"sphere.obj",
		"utah_teapot.obj",
		"bunny.obj",
		"suzanne.obj",
		"fence.obj"
	};

	const int numModels = IM_ARRAYSIZE(modelFiles);
	selectModel[0] = std::clamp(selectModel[0], 0, numModels - 1);
	selectModel[1] = std::clamp(selectModel[1], 0, numModels - 1);


	for (const char* name : modelFiles) {
		ModelManager::GetInstance()->LoadModel(name);
	}

	Object3d* objects[2] = { nullptr, nullptr };
	for (int i = 0; i < 2; ++i) {
		objects[i] = new Object3d();
		objects[i]->Initialize(object3dCommon, "Resources", "plane.obj");
		objects[i]->SetModel(modelFiles[selectModel[i]]);
	}
#ifdef USE_IMGUI
	ImguiManager* imguiManager = new ImguiManager();
	imguiManager->Initialize(winApp, dxCommon, srvManager);
#endif


	// Emitter 1: Rising orange sparks
	ParticleEmitter sparkEmitter(particleManager, "default", emitterTransform, 5, 0.1f);
	auto& sparkSettings = sparkEmitter.GetSettings();
	sparkSettings.spawnRangeMin = { -0.2f, 0.0f, -0.2f };
	sparkSettings.spawnRangeMax = { 0.2f, 0.0f,  0.2f };
	sparkSettings.velocityMin = { -1.0f, 2.0f, -1.0f };
	sparkSettings.velocityMax = { 1.0f, 5.0f,  1.0f };
	sparkSettings.scale = { 0.3f, 0.3f,  0.3f };
	sparkSettings.randomColor = false;
	sparkSettings.color = { 1.0f, 0.5f,  0.1f, 1.0f };
	sparkSettings.lifeTimeMin = 0.3f;
	sparkSettings.lifeTimeMax = 0.8f;

	// Emitter 2: Slow wide random confetti
	ParticleEmitter confettiEmitter(particleManager, "default", emitterTransform, 3, 0.5f);
	confettiEmitter.GetSettings().randomColor = true;


#pragma endregion

	///-----SOUND DATA---------
	ComPtr<IXAudio2> xAudio2;
	IXAudio2MasteringVoice* masterVoice = nullptr;
	HRESULT hr = XAudio2Create(&xAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR);
	assert(SUCCEEDED(hr));
	hr = xAudio2->CreateMasteringVoice(&masterVoice);
	assert(SUCCEEDED(hr));

	SoundData soundData1 = SoundLoadWave("Resources/Alarm01.wav");


	///------SOUND DATA END----------



	//---------------------------------------------------------


	//WVP Resource (For use for one size)
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource = dxCommon->CreateBufferResource(sizeof(TransformationMatrix));
	wvpResource->SetName(L"wvpResource");
	Matrix4x4* wvpData = nullptr;
	wvpResource->Map(0, nullptr, reinterpret_cast<void**>(&wvpData));
	MakeIdentity4x4(*wvpData);	//Identity matrix for WVP (World-View-Projection)

	//Material Resource (For simplicity, using a single color as material data. In a real application, this would likely be more complex and involve textures, multiple parameters, etc.)
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource = dxCommon->CreateBufferResource(sizeof(Material));
	materialResource->SetName(L"materialResource");
	Material* materialData = nullptr;
	materialResource->Map(0, nullptr, reinterpret_cast<void**>(&materialData));
	materialData->color = { 1.0f, 1.0f, 1.0f, 1.0f }; //-----Color of the Triangle--------//
	materialData->uvTransform = { //---UV Transform of the Triangle----//
			1.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f,
			0.0f, 0.0f, 1.0f
	};

	//Material Resource for Lighting 
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResourceSprite = dxCommon->CreateBufferResource(sizeof(Material));
	materialResourceSprite->SetName(L"materialResourceSprite");
	Material* materialSpriteData = nullptr;
	materialResourceSprite->Map(0, nullptr, reinterpret_cast<void**>(&materialSpriteData));
	materialSpriteData->color = { 1.0f, 1.0f, 1.0f, 1.0f }; //Lighting color
	materialSpriteData->enableLighting = 0;
	//materialSpriteData->lightingMode = 1;
	//materialSpriteData->halfLambertPower = 2.0f;
	//materialSpriteData->uvTransform = {
	//	 1.0f, 1.0f, 1.0f,
	//	 0.0f, 0.0f, 0.0f,
	//	 0.0f, 0.0f, 0.0f 
	//};

	//Directional light values
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResourceLight = dxCommon->CreateBufferResource(sizeof(DirectionalLight));
	materialResourceLight->SetName(L"materialResourceLight");
	DirectionalLight* directionalLightData = nullptr;
	materialResourceLight->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData));
	directionalLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData->direction = { 0.0f, -1.0f, 2.0f };
	directionalLightData->intensity = 1.0f;
	float halfLambertPower = 2.0f;


	//const uint32_t kNumInstanceMax = 100;
	//uint32_t numInstance = 10;

	bool isUpdate = false;
	float spacing = 0.1f;
	Vector3 offset = { 0.2f, 0.3f, 0.0f };

	static int spriteTextureIndex = 0;
	///for (uint32_t index = 0; index < kNumInstanceMax; ++index) {
	///	//particles[index].transform.scale = { 1.0f, 1.0f, 1.0f };
	///	//particles[index].transform.rotate = { 0.0f, 0.0f, 0.0f };
	///	//particles[index].transform.translate = { index * spacing, index * spacing, index * spacing };
	///	
	///	particles.push_back(MakeNewParticle(randomEngine, emitter.transform.translate));
	///
	///	std::uniform_real_distribution<float> distTime(1.0f, 3.0f);
	///	particles[index].lifeTime = distTime(randomEngine);
	///	particles[index].currentTime = 0;
	///}
	///
	///std::uniform_real_distribution<float> distribution(-1.0f, 1.0f);
	///for (uint32_t index = 0; index < kNumInstanceMax; ++index) {
	///	particles[index].transform.translate = { distribution(randomEngine), distribution(randomEngine), distribution(randomEngine) };
	///	particles[index].velocity = { distribution(randomEngine), distribution(randomEngine), distribution(randomEngine) };
	///}
	//AccelerationField accelerationField;
	//accelerationField.acceleration = { 15.0f, 0.0f, 0.0f };
	//accelerationField.area.min = { -1.0f, -1.0f, -1.0f };
	//accelerationField.area.max = { 1.0f, 1.0f, 1.0f };
	//

	std::vector<Sprite*> sprites;
	for (uint32_t i = 0; i < 5; ++i) {
		Sprite* sprite = new Sprite();
		sprite->Initialize(spriteCommon, "Resources/uvChecker.png");
		sprites.push_back(sprite);
	}

	//-------------------Make model data *start*


	// Create dedicated WVP constant buffer for sphere
	Microsoft::WRL::ComPtr<ID3D12Resource> modelWVPResource[2];
	TransformationMatrix* modelTransformData[2] = {};

	for (int i = 0; i < 2; ++i) {
		modelWVPResource[i] = dxCommon->CreateBufferResource(sizeof(TransformationMatrix));
		modelWVPResource[i]->Map(0, nullptr, reinterpret_cast<void**>(&modelTransformData[i]));
	}


	WorldTransform transformModel[2] = {
		{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 5.0f } },
		{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ -2.0f, 0.0f, 5.0f } },
	};


	const int kModelCount = 9;


	dxCommon->ExecuteAndWait();
	TextureManager::GetInstance()->ReleaseIntermediateResources();

	//Log("Complete create D3D12Device!!!\n");


	//=========================================================================================================================================================
	// Update Loop Start
	//=========================================================================================================================================================

	MSG msg{};
	while (msg.message != WM_QUIT) {
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		else {

			//while (true){
			//	if (winApp->ProcessMessage()) { break; }
			//
			input->Update();
			if (input->TriggerKey(DIK_0)) {
				OutputDebugStringA("Hit 0\n");
			}

			//============================================================

			camera->SetRotate(cameraTransform.rotate);
			camera->SetTranslate(cameraTransform.translate);
			camera->Update();


			if (showModel2 && showModel2Particles) {
				defaultEmitter.SetTransform(transformModel[1]);
				sparkEmitter.SetTransform(transformModel[1]);
				confettiEmitter.SetTransform(transformModel[1]);

				// Optional: also apply ImGui scale to emitted particles
				sparkEmitter.GetSettings().scale = transformModel[1].scale;
				confettiEmitter.GetSettings().scale = transformModel[1].scale;
				defaultEmitter.GetSettings().scale = transformModel[1].scale;

				defaultEmitter.Update(kDeltaTime);
				sparkEmitter.Update(kDeltaTime);
				confettiEmitter.Update(kDeltaTime);
			}
			particleManager->Update();

			////camera
			//Matrix4x4 viewMatrix;
			//Matrix4x4 cameraMatrix;
			//
			//if (useDebugCamera) {
			//	DebugCamera::Matrix4x4 debugView = debugCamera.GetViewMatrix();
			//	for (int i = 0; i < 4; ++i)
			//		for (int j = 0; j < 4; ++j)
			//			viewMatrix.m[i][j] = debugView.m[i][j];
			//}
			//else {
			//	cameraMatrix = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
			//	viewMatrix = Inverse(cameraMatrix);
			//}
			//
			//Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f,
			//	float(kClientWidth) / float(kClientHeight), 0.1f, 100.0f);
			//
			//
			//Matrix4x4 backToFrontMatrix = MakeIdentity4x4(backToFrontMatrix);
			//
			//backToFrontMatrix.m[0][0] = viewMatrix.m[0][0];
			//backToFrontMatrix.m[0][1] = viewMatrix.m[1][0];
			//backToFrontMatrix.m[0][2] = viewMatrix.m[2][0];
			//
			//backToFrontMatrix.m[1][0] = viewMatrix.m[0][1];
			//backToFrontMatrix.m[1][1] = viewMatrix.m[1][1];
			//backToFrontMatrix.m[1][2] = viewMatrix.m[2][1];
			//
			//backToFrontMatrix.m[2][0] = viewMatrix.m[0][2];
			//backToFrontMatrix.m[2][1] = viewMatrix.m[1][2];
			//backToFrontMatrix.m[2][2] = viewMatrix.m[2][2];

			// === Update ===
			//transform.rotate.y += 0.03f;  

			//Matrix4x4 viewMatrixSprite;
			//MakeIdentity4x4(viewMatrixSprite);

			//////WVP Matrix を作って書き込む
			//Matrix4x4 worldMatrixSprite = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
			//Matrix4x4 projectionMatrixSprite = MakeOrthographicMatrix(0.0f, 0.0f, float(kClientWidth), float(kClientHeight), 0.0f, 100.0f);
			//Matrix4x4 worldViewProjectionMatrixSprite = Multiply(worldMatrixSprite, Multiply(viewMatrixSprite, projectionMatrixSprite));
			//*transformationMatrixDataSprite = worldViewProjectionMatrixSprite;



			//// ========== NEW: update both models ==========
			//for (int i = 0; i < 2; ++i) {
			//	Matrix4x4 world = MakeAffineMatrix(
			//		transformModel[i].scale,
			//		transformModel[i].rotate,
			//		transformModel[i].translate);
			//
			//	modelTransformData[i]->WVP = Multiply(world, Multiply(viewMatrix, projectionMatrix));
			//	modelTransformData[i]->World = world;
			//}
			//
			////UV Transform
			//materialSpriteData->uvTransform = MakeUVTransformMatrix(uvTransformSprite);



			////////////////////////////////////////////////////////////////////////////////
			////  Safety Clamp (to avoid crash)
			////////////////////////////////////////////////////////////////////////////////
			//emitter.count = (std::max)(0u, (std::min)(emitter.count, kNumInstanceMax));
			//numInstance = (std::max)(0u, (std::min)(numInstance, kNumInstanceMax));
			//
			//if (isUpdate && useEmitter) {
			//	//////////////////////////////////////////////////////////////////
			//	// 1. Update Particles
			//	/////////////////////////////////////////////////////////////////
			//
			//	for (auto it = particles.begin(); it != particles.end();){
			//		Particle& p = *it;
			//
			//		p.transform.translate.x += p.velocity.x * kDeltaTime;
			//		p.transform.translate.y += p.velocity.y * kDeltaTime;
			//		p.transform.translate.z += p.velocity.z * kDeltaTime;
			//		p.currentTime += kDeltaTime;
			//
			//		if (p.currentTime >= p.lifeTime) {
			//			it = particles.erase(it);
			//		}
			//		else {
			//			++it;
			//		}
			//	}
			//
			//	/////////////////////////////////////////////////////////////////
			//	//  2. Emit new particles
			//	////////////////////////////////////////////////////////////////
			//
			//	emitter.frequencyTime += kDeltaTime;
			//	if (emitter.frequency <= emitter.frequencyTime) {
			//		particles.splice(particles.end(), Emit(emitter, randomEngine, materialSpriteData->color));
			//		//emitter.frequencyTime -= emitter.frequency; /// either (interchangeable)
			//		emitter.frequencyTime = 0.0f;				  /// or (interchangeable)
			//	}
			//	
			//}
			/////////////////////////////////////////////////////////////////
			//  3. Existing particles into instance buffer
			/////////////////////////////////////////////////////////////////

			//uint32_t drawCount = 0;
			//if (useEmitter){
			//	for (const Particle& p : particles){
			//
			//		if (drawCount >= kNumInstanceMax) break;
			//		//if (numInstance < kNumInstanceMax) {
			//
			//		float alpha = 1.0f;
			//		if (fadeOut) {
			//			alpha = 1.0f - p.currentTime / p.lifeTime;
			//			if (alpha < 0.0f) alpha = 0.0f;
			//		}
			//		
			//
			//		Matrix4x4 local = MakeBillboardWorld(p.transform.scale, p.transform.rotate, p.transform.translate, backToFrontMatrix, useBillboard);
			//
			//		Matrix4x4 parent = MakeAffineMatrix(
			//			transformModel[1].scale,
			//			transformModel[1].rotate,
			//			transformModel[1].translate);
			//
			//		Matrix4x4 world = Multiply(local, parent);
			//
			//		instancingData[drawCount].World = world;
			//		instancingData[drawCount].WVP = Multiply(world, Multiply(viewMatrix, projectionMatrix));
			//		if (randomColor) {
			//			instancingData[drawCount].color = {
			//				p.color.x,
			//				p.color.y,
			//				p.color.z,
			//				alpha
			//			};
			//		}
			//		else {
			//			instancingData[drawCount].color = {
			//				materialSpriteData->color.x,
			//				materialSpriteData->color.y,
			//				materialSpriteData->color.z,
			//				alpha
			//			};
			//		}
			//		
			//		++drawCount;
			//	}
			//		
			//}
			//else if (useInstancing){
			//	for (uint32_t i = 0; i < numInstance && i < kNumInstanceMax; ++i) {
			//		WorldTransform wt = transformModel[1];
			//		wt.translate.x += i * offset.x;
			//		wt.translate.y += i * offset.y;
			//		wt.translate.z += i * offset.z;
			//
			//		Matrix4x4 world = MakeBillboardWorld(wt.scale, wt.rotate, wt.translate, backToFrontMatrix, useBillboard);
			//		
			//		instancingData[i].World = world;
			//		instancingData[i].WVP = Multiply(world, Multiply(viewMatrix, projectionMatrix));
			//		
			//		if (randomColor) {
			//			//std::uniform_real_distribution<float> colorDist(0.0f, 1.0f);
			//			instancingData[i].color = {
			//				instancingData[i].color.x,
			//				instancingData[i].color.y,
			//				instancingData[i].color.z,
			//				1.0f
			//			};
			//		}
			//		else {
			//			instancingData[i].color = materialSpriteData->color;
			//		}
			//		++drawCount;
			//	}
			//}

			////////  

			//if (IsCollision(accelerationField.area, (*particleIterator).transform.translate)) {
			//	(*particleIterator).velocity += accelerationField.acceleration * kDeltaTime;
			//}

#ifdef USE_IMGUI
//
			imguiManager->Begin();

			ImGui::ShowDemoWindow();

			//
			ImGui::Begin("UV Editor (SHARED to Model and Sprite)");
			// UV Transform
			ImGui::DragFloat2("UVScale", &uvTransformSprite.scale.x, 0.01f, -10.0f, 10.0f);
			ImGui::SliderAngle("UVRotate", &uvTransformSprite.rotate.z);
			ImGui::DragFloat2("UVTranslate", &uvTransformSprite.translate.x, 0.01f, -10.0f, 10.0f);
			if (ImGui::Button("Reset UV Transform")) {
				uvTransformSprite.scale = { 1.0f, 1.0f, 1.0f };
				uvTransformSprite.rotate = { 0.0f, 0.0f, 0.0f };
				uvTransformSprite.translate = { 0.0f, 0.0f, 0.0f };
			}
			ImGui::End();

			ImGui::Begin("Sprite and Model Editor");
			ImGui::Checkbox("Enable Sprite", &showSprite);
			// --------- Sprite (visible when enabled) -------
			if (showSprite /*&& !sprites.empty()*/) {

				ImGui::Text("2D Sprite (applies to all)");
				Vector4 color = sprites[0]->GetColor();
				Vector2 size = sprites[0]->GetSize();
				float rotation = sprites[0]->GetRotation();
				Vector2 position = sprites[0]->GetPosition();
				Vector2 anchor = sprites[0]->GetAnchorPoint();
				Vector2 textureLeftTop = sprites[0]->GetTextureLeftTop();
				Vector2 textureSize = sprites[0]->GetTextureSize();
				bool isFlipX = sprites[0]->GetFlipX();
				bool isFlipY = sprites[0]->GetFlipY();


				ImGui::Combo("Sprite Texture", &spriteTextureIndex, textureNames, IM_ARRAYSIZE(textureNames));
				ImGui::ColorEdit4("Color", &color.x);
				ImGui::DragFloat2("Size", &size.x, 1.0f, 1.0f, 1280.0f);
				ImGui::SliderAngle("Rotation (Z)", &rotation);
				ImGui::DragFloat2("Position", &position.x, 1.0f, -1000.0f, 2000.0f);
				ImGui::DragFloat2("AnchorPoint", &anchor.x, 0.1f, -2.0f, 2.0f);
				ImGui::DragFloat2("Texture Left Top", &textureLeftTop.x, 1.0f, -1000.0f, 1000.0f);
				ImGui::DragFloat2("Texture Size", &textureSize.x, 1.0f, 0.0f, 1000.0f);
				ImGui::Checkbox("Flip X", &isFlipX);
				ImGui::Checkbox("Flip Y", &isFlipY);

				if (ImGui::Button("Reset Transform")) {
					size = { 640.0f, 360.0f };
					rotation = 0.0f;
					position = { 0.0f, 0.0f };
					color = { 1.0f, 1.0f, 1.0f, 1.0f };
					anchor = { 0.0f, 0.0f };
					textureLeftTop = { 0.0f, 0.0f };
					textureSize = { 512.0f, 512.0f };
					isFlipX = false;
					isFlipY = false;
				}

				for (uint32_t i = 0; i < sprites.size(); ++i) {
					sprites[i]->SetSize(size);
					sprites[i]->SetRotation(rotation);
					sprites[i]->SetPosition(position);
					sprites[i]->SetColor(color);
					sprites[i]->SetAnchorPoint(anchor);
					sprites[i]->SetTextureLeftTop(textureLeftTop);
					sprites[i]->SetTextureSize(textureSize);
					sprites[i]->SetFlipX(isFlipX);
					sprites[i]->SetFlipY(isFlipY);
				}
			}
			ImGui::Separator();
			// ----- Model 1 (always visible) -----
			ImGui::Checkbox("Enable Model 1 (Lighting)", &showModel1);

			//Vector4 color = objects[0]->GetColor();

			if (showModel1) {
				ImGui::PushID(0);
				ImGui::Text("Model 1");
				ImGui::Combo("Select Model", &selectModel[0], modelNames, IM_ARRAYSIZE(modelNames));
				ImGui::Combo("Texture", &modelTexture[0][selectModel[0]], textureNames, IM_ARRAYSIZE(textureNames));
				ImGui::ColorEdit4("Material Color", &modelColor[0].x);
				ImGui::DragFloat3("Scale", &transformModel[0].scale.x, 0.01f, 0.1f, 10.0f);
				ImGui::DragFloat3("Rotation", &transformModel[0].rotate.x, 0.03f, -10.0f, 10.0f);
				ImGui::DragFloat3("Position", &transformModel[0].translate.x, 0.01f, -10.0f, 10.0f);
				if (ImGui::Button("Reset Transform")) {
					transformModel[0] = { { 1,1,1 },{ 0,0,0 },{ 2,0,5 } };
				}
				ImGui::Checkbox("enableLighting", &isLight);
				if (isLight) {
					materialSpriteData->enableLighting = 1;

					const char* lightingModes[] = { "Lambert", "Half-Lambert" };
					ImGui::Combo("Lighting Mode", &materialSpriteData->lightingMode, lightingModes, IM_ARRAYSIZE(lightingModes));

					//if (materialSpriteData->lightingMode == 1) {
					//	ImGui::DragFloat("HalfLambert Power", &materialSpriteData->halfLambertPower, 0.05f, 0.5f, 8.0f);
					//}
					ImGui::ColorEdit4("Material Color", &materialSpriteData->color.x);

					ImGui::ColorEdit4("LightColor", &directionalLightData->color.x);
					ImGui::DragFloat3("LightDirection", &directionalLightData->direction.x, 0.01f, -10.0f, 10.0f);
					ImGui::DragFloat("Intensity", &directionalLightData->intensity, 0.01f, 0.0f, 3.0f);
					if (ImGui::Button("Reset Lighting")) {
						materialSpriteData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
						directionalLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
						directionalLightData->direction = { 0.0f, -1.0f, 2.0f };
						directionalLightData->intensity = 1.0f;
						materialSpriteData->lightingMode = 1;
						materialSpriteData->halfLambertPower = 2.0f;
					}
				}
				else {
					materialSpriteData->enableLighting = 0;
				}
				ImGui::PopID();
			}
			ImGui::Separator();
			/////// ----- Model 2 (only when active) -----
			ImGui::Checkbox("Enable Model 2 (Particle/Instancing)", &showModel2);

			if (showModel2) {
				ImGui::PushID(1);
				ImGui::Text("Model 2");
				ImGui::Checkbox("Show Model 2 Object", &showModel2Object);
				ImGui::Checkbox("Show Particles", &showModel2Particles);
				ImGui::Combo("Select Model", &selectModel[1], modelNames, IM_ARRAYSIZE(modelNames));
				ImGui::Combo("Texture", &modelTexture[1][selectModel[1]], textureNames, IM_ARRAYSIZE(textureNames));
				ImGui::ColorEdit4("Material Color", &modelColor[1].x);

				ImGui::Text("Model 2 Transform");
				ImGui::DragFloat3("Scale", &transformModel[1].scale.x, 0.01f, 0.1f, 10.0f);
				ImGui::DragFloat3("Rotation", &transformModel[1].rotate.x, 0.03f, -10.0f, 10.0f);
				ImGui::DragFloat3("Position", &transformModel[1].translate.x, 0.01f, -10.0f, 10.0f);
				if (ImGui::Button("Reset Transform and Color")) {
					//for (uint32_t index = 0; index < kNumInstanceMax; ++index) {
					transformModel[1] = {
						{ 1.0f, 1.0f, 1.0f },
						{ 0.0f, 0.0f, 0.0f },
						{ -2.0f, 0.0f, 5.0f }
					};

					//emitter.frequencyTime = 0.0f;
					//particles.splice(particles.end(), Emit(emitter, randomEngine, materialSpriteData->color));
					//materialSpriteData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
					//
					//numInstance = 1;
				//}
				}

				if (useEmitter) {
					ImGui::Text("Particle Creation Mode : Emitter");
					if (ImGui::Checkbox("Use Instancing", &useInstancing)) {
						useEmitter = false;
					}
					ImGui::Checkbox("Update", &isUpdate);
					ImGui::Checkbox("Fade Out", &fadeOut);
				}
				if (useInstancing) {
					ImGui::Text("Particle Creation Mode : Instancing");
					if (ImGui::Checkbox("Use Emitter", &useEmitter)) {
						useInstancing = false;
					}
				}
				ImGui::Checkbox("Use Billboard", &useBillboard);
				ImGui::Checkbox("Random Color", &randomColor);
				ImGui::Text("Active Particles: %u / %u",
					particleManager->GetParticleCount("default"),
					ParticleManager::kNumMaxInstance);
				if (useInstancing && !useEmitter)
				{
					//ImGui::InputInt("Instance Count", (int*)&numInstance, 1, 10);
					//if (numInstance < 0) numInstance = 0;
					//if (numInstance > (int)kNumInstanceMax) numInstance = kNumInstanceMax;
					//if (ImGui::Button("Reset Instancing")) {
					//	numInstance = 10;
					//	offset = { 0.2f, 0.3f, 0.0f };
					//	
					//	if (randomColor) {
					//		std::uniform_real_distribution<float> colorDist(0.0f, 1.0f);
					//		materialSpriteData->color = {
					//			colorDist(randomEngine),
					//			colorDist(randomEngine),
					//			colorDist(randomEngine),
					//			1.0f
					//		};
					//	}
					//	else {
					//		instancingData[numInstance].color = materialSpriteData->color;
					//	}
					//}
					ImGui::DragFloat3("Instance offset", &offset.x, 0.01f, -5.0f, 5.0f);
				}

				if (useEmitter)
				{


					//static int desiredCount = 10;
					//ImGui::InputInt("Particle Count", &desiredCount, 1, 10);
					//if (desiredCount < 0) desiredCount = 0;
					//if (desiredCount > (int)kNumInstanceMax) desiredCount = (int)kNumInstanceMax;

					//int current = (int)particles.size();

					//if (current < desiredCount) {
					//	Emitter temp = emitter;
					//	temp.count = desiredCount - current;
					//	particles.splice(particles.end(), Emit(temp, randomEngine, materialSpriteData->color));
					//}
					//else if (current > desiredCount) {
					//	int toRemove = current - desiredCount;
					//	for (int i = 0; i < toRemove; ++i) {
					//		if (!particles.empty()) {
					//			particles.pop_front(); // or pop_back
					//		}
					//	}
					//}
					ImGui::DragFloat("Particle LifeTIme", &particleLifeTime, 0.01f, 0.05f, 20.0f);

					//if (ImGui::Button("Reset Particles")) {	///add particles and erase particles that have exceeded their lifespan
					//	desiredCount = 10;
					//	//drawCount = 0;
					//	particles.clear();
					//	particleLifeTime = 2.0f;
					//	particles.splice(particles.end(), Emit(emitter, randomEngine, materialSpriteData->color));
					//}
					//if (ImGui::Button("Clear Particles")) {
					//	particles.clear();
					//	desiredCount = 0;
					//}

					//ImGui::InputInt("Emit Count", (int*)&emitter.count);
					//if (emitter.count < 0) emitter.count = 0;
					//if (emitter.count > (int)kNumInstanceMax) emitter.count = kNumInstanceMax;
					//if (ImGui::Button("Emit Once (Current Emit Count)")) {
					//	defaultEmitter.Emit();
					//}
					//if (ImGui::Button("Reset Emit Count")) {
					//	emitter.count = 3;
					//}
					//if (ImGui::Button("Clear Emit")) {
					//	emitter.count = 0;
					//}
					//ImGui::DragFloat("Frequency", &emitter.frequency, 0.01f, 0.05f, 5.0f);
					//ImGui::DragFloat3("Emitter Position", &emitter.transform.translate.x, 0.01f);

				}

				ImGui::PopID();
			}

			ImGui::Separator();


			//ImGui::Separator();
			//ImGui::Text("Debug Camera");
			//ImGui::Checkbox("useDebugCamera", &useDebugCamera);
			//ImGui::Separator();
			//ImGui::Text("Camera Mode: %s", useDebugCamera ? "DEBUG CAMERA" : "Regular Camera");
			//if (ImGui::Button("Reset Debug Camera")) {
			//	debugCamera.Initialize();
			//}
			//ImGui::Separator();
			//ImGui::Text("DEBUG CAMERA CONTROLS (MOUSE/KEYBOARD)");
			//ImGui::Text("SPACE = Toggle Sound\nW = forward\nS = backward\nA = left\nD = right\nQ = down\nE = up\nMouse Scroll = forward/backward\nLeft Click = drag camera\nRight Click = rotate (Z-axis)");

			ImGui::End();

			ImGui::Begin("Camera Settings");
			ImGui::DragFloat3("Camera Rotate", &cameraTransform.rotate.x, 0.03f, -10.0f, 10.0f);
			ImGui::DragFloat3("Camera Position", &cameraTransform.translate.x, 0.01f, -20.0f, 20.0f);
			if (ImGui::Button("Reset Camera")) {
				cameraTransform.rotate = { 1.047f, 3.142f, 0.0f };
				cameraTransform.translate = { 0.0f, 10.0f, 10.0f };
			}


			ImGui::End();


			ImGui::Begin("Blend Settings");
			ImGui::ColorEdit4("Background Color", dxCommon->clearColor);
			const char* blendModeNames[] = { "None", "Normal", "Add", "Subtract", "Multiply", "Screen" };
			ImGui::Combo("Blend Mode", &dxCommon->currentBlendMode, blendModeNames, IM_ARRAYSIZE(blendModeNames));
			if (ImGui::Button("Reset Blend Mode")) {
				dxCommon->currentBlendMode = kBlendModeNormal;
				dxCommon->clearColor[0] = 0.1f;
				dxCommon->clearColor[1] = 0.25f;
				dxCommon->clearColor[2] = 0.5f;
				dxCommon->clearColor[3] = 1.0f;
			}

			//satety clamp
			if (dxCommon->currentBlendMode < 0) dxCommon->currentBlendMode = 0;
			if (dxCommon->currentBlendMode >= kCountOfBlendMode) dxCommon->currentBlendMode = kCountOfBlendMode - 1;

			ImGui::End();

			imguiManager->End();

#endif
			//================================================================================================================================================
			// Draw Start
			//================================================================================================================================================

			dxCommon->PreDraw();
			srvManager->PreDraw();

			ID3D12GraphicsCommandList* cmd = dxCommon->GetCommandList();

			assert(dxCommon->rootSignature);
			assert(dxCommon->particleRootSignature);
			//assert(dxCommon->graphicsPipelineStates[currentBlendMode]);
			//assert(dxCommon->particlePipelineStates[currentBlendMode]);


			// ---- safety clamps (put this once, before the if(showModel1) / if(showModel2) )
			const int numModels = IM_ARRAYSIZE(modelNames);  /* size of modelData / modelNames */
			const int numTextures = IM_ARRAYSIZE(textureNames); /* size of textureHandles / textureNames */

			auto Clamp = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };

			selectModel[0] = Clamp(selectModel[0], 0, numModels - 1);
			selectModel[1] = Clamp(selectModel[1], 0, numModels - 1);

			modelTexture[0][selectModel[0]] = Clamp(modelTexture[0][selectModel[0]], 0, numTextures - 1);
			modelTexture[1][selectModel[1]] = Clamp(modelTexture[1][selectModel[1]], 0, numTextures - 1);



			if (showModel1) {
				objects[0]->SetModel(modelFiles[selectModel[0]]);
				objects[0]->SetTexture(textureFiles[modelTexture[0][selectModel[0]]]);
				objects[0]->SetColor(modelColor[0]);
				objects[0]->SetScale(transformModel[0].scale);
				objects[0]->SetRotate(transformModel[0].rotate);
				objects[0]->SetTranslate(transformModel[0].translate);

				objects[0]->SetCameraTransform(cameraTransform);

				objects[0]->Update();
				object3dCommon->CommonDrawSettings();
				objects[0]->Draw();
			}

			if (showModel2 /*&& drawCount > 0*/) {

				if (showModel2Object) {
					objects[1]->SetModel(modelFiles[selectModel[1]]);
					objects[1]->SetTexture(textureFiles[modelTexture[1][selectModel[1]]]);
					objects[1]->SetColor(modelColor[1]);
					objects[1]->SetScale(transformModel[1].scale);
					objects[1]->SetRotate(transformModel[1].rotate);
					objects[1]->SetTranslate(transformModel[1].translate);
					objects[1]->SetCameraTransform(cameraTransform);

					objects[1]->Update();
					object3dCommon->CommonDrawSettings();
					objects[1]->Draw();
				}

				defaultEmitter.Update(kDeltaTime);
				sparkEmitter.Update(kDeltaTime);
				confettiEmitter.Update(kDeltaTime);

				if (showModel2Particles) {
					particleManager->SetTexture("default", textureFiles[modelTexture[1][selectModel[1]]]);
					defaultEmitter.GetSettings().color = modelColor[1];
					sparkEmitter.GetSettings().color = modelColor[1];
					confettiEmitter.GetSettings().color = modelColor[1];
					particleManager->Draw();
				}

				//// 3. Draw Sprite - Orthographic (2D overlay)
				if (showSprite) {


					for (uint32_t i = 0; i < 5; ++i) {
						sprites[i]->SetTexture(textureFiles[spriteTextureIndex]);
						sprites[i]->Update();
						spriteCommon->CommonDrawSettings();
						sprites[i]->Draw();
					}
				}
			}

				//#ifdef USE_IMGUI
				//	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), dxCommon->GetCommandList());
				//#endif

#ifdef USE_IMGUI
				imguiManager->Draw();
#endif

				dxCommon->PostDraw();
			}
		}


		ModelManager::GetInstance()->Finalize();

		//=========================================================================================================================================================
		// Unload Resources / Objects
		//=========================================================================================================================================================

#ifdef USE_IMGUI
		imguiManager->Finalize();
#endif

		////Close Handle / Close Window
		//CloseHandle(fenceEvent);

		SoundUnload(&soundData1);
		if (pSourceVoice) {
			pSourceVoice->Stop(0);
			pSourceVoice->DestroyVoice();
			pSourceVoice = nullptr;
		}

		xAudio2.Reset();

		for (int i = 0; i < 2; ++i)
			modelWVPResource[i].Reset();

		wvpResource.Reset();
		materialResource.Reset();
		materialResourceSprite.Reset();
		materialResourceLight.Reset();

		dxCommon->rootSignature.Reset();
		dxCommon->particleRootSignature.Reset();


		//#ifdef _DEBUG
		//	Microsoft::WRL::ComPtr<IDXGIDebug1> debug;
		//	if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&debug)))) {
		//		debug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_ALL);
		//		debug->ReportLiveObjects(DXGI_DEBUG_APP, DXGI_DEBUG_RLO_ALL);
		//		debug->ReportLiveObjects(DXGI_DEBUG_D3D12, DXGI_DEBUG_RLO_ALL);
		//		debug->Release();
		//	}
		//#endif
		//
		//#ifdef _DEBUG
		//	debugController->Release();
		//#endif
		//#ifdef _DEBUG
		//	Microsoft::WRL::ComPtr<IDXGIDebug1> dxgiDebug;
		//	if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&dxgiDebug)))) {
		//		dxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_DETAIL);
		//	}
		//#endif

		CoUninitialize();
		CloseWindow(winApp->GetHwnd());

		TextureManager::GetInstance()->Finalize();
		for (uint32_t i = 0; i < 5; ++i) {
			delete sprites[i];
		}
		delete input;
		for (int i = 0; i < 2; ++i) {
			delete objects[i];
		}
#ifdef USE_IMGUI
		delete imguiManager;
#endif
		delete srvManager;
		delete camera;
		delete particleManager;
		delete object3dCommon;
		delete sprite;
		delete spriteCommon;
		dxCommon->Finalize();
		delete dxCommon;
		delete winApp;

		return 0;
	}

