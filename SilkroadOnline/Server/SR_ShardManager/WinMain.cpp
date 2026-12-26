#include "SR_ShardManager/ShardManager.h"

#include "ServerFramework/ServerConfig.h"

// _WinMain@16 (0x40ba30)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_ServerModule.pszName = "SR_ShardManager";
    g_pServerApp = &g_ShardManager;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
