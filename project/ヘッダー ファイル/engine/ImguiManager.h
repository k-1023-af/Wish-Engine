#pragma once

class WinApp;
class DirectXCommon;
class SrvManager;

class ImguiManager
{
public:
	ImguiManager();
	void Initialize(WinApp* winApp, DirectXCommon* dxCommon, SrvManager* srvManager);
	void Finalize();

	void CreateContext();
	void StyleColorsDark();

private:
	WinApp* winApp;
	DirectXCommon* dxCommon;
	SrvManager* srvManager;
};

