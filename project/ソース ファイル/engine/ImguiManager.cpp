#include "ヘッダー ファイル/engine/ImguiManager.h"
#include <externals/imgui/imgui_impl_win32.h>
#include <externals/imgui/imgui_impl_dx12.h>
#include "ヘッダー ファイル/engine/base/WinApp.h"
#include "ヘッダー ファイル/engine/base/DirectXCommon.h"
#include "ヘッダー ファイル/engine/base/SrvManager.h"

ImguiManager::ImguiManager() {}

static SrvManager* g_imguiSrvManager = nullptr;

void ImguiManager::Initialize([[maybe_unused]]WinApp* winApp, [[maybe_unused]]DirectXCommon* dxCommon, [[maybe_unused]]SrvManager* srvManager)
{
#ifdef USE_IMGUI
	this->winApp = winApp;
	this->dxCommon = dxCommon;
	this->srvManager = srvManager;
	g_imguiSrvManager = srvManager;

	CreateContext();
	StyleColorsDark();

	ImGui_ImplDX12_InitInfo initInfo = {};
	initInfo.Device = dxCommon->GetDevice();
	initInfo.CommandQueue = dxCommon->GetCommandQueue();
	initInfo.NumFramesInFlight = static_cast<int>(dxCommon->GetSwapChainResourcesNum());
	initInfo.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	initInfo.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
	initInfo.SrvDescriptorHeap = srvManager->GetDescriptorHeap();

	// Setting function for securing SRV
	initInfo.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* out_cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE* out_gpu_handle) {
		uint32_t index = g_imguiSrvManager->Allocate();
		*out_cpu_handle = g_imguiSrvManager->GetCPUDescriptorHandle(index);
		*out_gpu_handle = g_imguiSrvManager->GetGPUDescriptorHandle(index);
		};

	//Setting function for SRV release
	initInfo.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE gpu_handle) {
	};

	ImGui_ImplWin32_Init(winApp->GetHwnd());
	ImGui_ImplDX12_Init(&initInfo);
#endif
}

void ImguiManager::Update()
{
#ifdef USE_IMGUI
	Begin();
	//Add display items


	End();
#endif
}

void ImguiManager::Begin()
{
#ifdef USE_IMGUI
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
#endif
}

void ImguiManager::End()
{
#ifdef USE_IMGUI
	ImGui::Render();
#endif
}

void ImguiManager::Draw()
{
#ifdef USE_IMGUI
	ID3D12GraphicsCommandList* commandList = dxCommon->GetCommandList();

	ID3D12DescriptorHeap* ppHeaps[] = { srvManager->GetDescriptorHeap() };
	commandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
#endif
}

void ImguiManager::Finalize()
{
#ifdef USE_IMGUI
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#endif
}

void ImguiManager::CreateContext()
{
#ifdef USE_IMGUI
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
#endif
}

void ImguiManager::StyleColorsDark()
{
#ifdef USE_IMGUI
	ImGui::StyleColorsDark();
#endif
}
