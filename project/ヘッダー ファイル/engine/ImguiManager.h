#pragma once
#ifdef USE_IMGUI
#include <externals/imgui/imgui.h>
#include <externals/imgui/imgui_impl_dx12.h>
#include <externals/imgui/imgui_impl_win32.h>
#endif

class WinApp;
class DirectXCommon;
class SrvManager;

class ImguiManager
{
public:
	ImguiManager();
	void Initialize(WinApp* winApp, DirectXCommon* dxCommon, SrvManager* srvManager);
	void Update();
	void Begin();
	void End();
	void Draw();
	void Finalize();

	void CreateContext();
	void StyleColorsDark();

private:
	WinApp* winApp;
	DirectXCommon* dxCommon;
	SrvManager* srvManager;
};

