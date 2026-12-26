#include "MachineManager.h"

#include "ServerFramework/ServerConfig.h"

// _WinMain@16 (0x4013e0)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_ServerModule.pszName = "MachineManager";
    g_ServerModule.bCertificationKeepAlive = 1;
    g_pServerApp = &g_MachineManager;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
