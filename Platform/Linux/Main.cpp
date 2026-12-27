// The entry point of the servers, which are WinMain programs.

#include <windows.h>

#include <string>

int main(int argc, char** argv)
{
    std::string strLine;
    for (int i = 1; i < argc; ++i)
        strLine.append(i > 1 ? " " : "").append(argv[i]);
    int n = WinMain(NULL, NULL, &strLine[0], 1);
    fflush(NULL);
    return n == 0 ? 0 : 1;
}
