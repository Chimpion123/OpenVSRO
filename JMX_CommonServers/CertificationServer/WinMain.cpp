#include "CertificationServer.h"

#include <process.h>

#include "ServerFramework/ServerApp.h"
#include "ServerFramework/ServerConfig.h"

// _WinMain@16
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_ServerModule.pszName = "Certification";
    g_pServerApp = &g_CertificationServer;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
