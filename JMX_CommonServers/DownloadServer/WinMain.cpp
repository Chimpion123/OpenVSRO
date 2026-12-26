#include "DownloadServer.h"

#include "ServerFramework/ServerConfig.h"

// _WinMain@16 (0x401330)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_ServerModule.pszName = "DownloadServer";
    g_pServerApp = &g_DownloadServer;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
