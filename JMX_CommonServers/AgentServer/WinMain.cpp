#include "AgentServer.h"

#include "ServerFramework/ServerConfig.h"

// _WinMain@16 (0x401480)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_ServerModule.pszName = "AgentServer";
    g_pServerApp = &g_AgentServer;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
