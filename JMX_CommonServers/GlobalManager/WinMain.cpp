#include "GlobalManager.h"

#include "ServerFramework/ServerConfig.h"

// _WinMain@16 (0x40bf60)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_ServerModule.pszName = "GlobalManager";
    g_pServerApp = &g_GlobalManager;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
