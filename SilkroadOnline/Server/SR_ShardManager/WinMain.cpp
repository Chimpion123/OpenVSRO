#include "SR_ShardManager/ShardManager.h"

#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerConfig.h"

const BOOL g_bGameServer = FALSE;

// _WinMain@16 (0x40ba30)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_ServerModule.pszName = "SR_ShardManager";
    g_pServerApp = &g_ShardManager;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
