#include "FarmManager.h"

#include "ServerFramework/ServerConfig.h"

// _WinMain@16 (0x401380)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_ServerModule.pszName = "FarmManager";
    g_pServerApp = &g_FarmManager;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
