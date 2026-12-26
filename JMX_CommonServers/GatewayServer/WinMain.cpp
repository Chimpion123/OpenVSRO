#include "GatewayServer.h"

#include "ServerFramework/ServerConfig.h"

// _WinMain@16 (0x403b60)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_ServerModule.pszName = "GatewayServer";
    g_pServerApp = &g_GatewayServer;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
