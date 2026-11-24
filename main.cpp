#include <cstdlib>
#include <ctime>
#include "LawnApp.h"
#include "Resources.h"
#include "Sexy.TodLib/TodStringFile.h"
using namespace Sexy;

#ifdef __3DS__
#include <3ds.h>
#include <malloc.h>
extern "C" {
	unsigned int __stacksize__ = 512 * 1024;
}
#endif

bool (*gAppCloseRequest)();				//[0x69E6A0]
bool (*gAppHasUsedCheatKeys)();			//[0x69E6A4]
SexyString (*gGetCurrentLevelName)();

//0x44E8F0
//int WINAPI WinMain(_In_ HINSTANCE /* hInstance */, _In_opt_ HINSTANCE /* hPrevInstance */, _In_ LPSTR /* lpCmdLine */, _In_ int /* nCmdShow */)
int main(int argc, char** argv)
{
#ifdef __3DS__
	osSetSpeedupEnable(true);
#endif

#ifndef _WIN32
	// R36S: sin TZ, glibc hace stat("/etc/localtime") y relee la zona horaria en cada localtime().
	// El jardin zen llama localtime() por planta en cada cuadro (44 macetas = ~90 stat por cuadro).
	// Con TZ fijo se lee una sola vez.
	if (getenv("TZ") == nullptr)
		setenv("TZ", ":/etc/localtime", 1);
	tzset();
#endif

	TodStringListSetColors(gLawnStringFormats, gLawnStringFormatCount);
	gGetCurrentLevelName = LawnGetCurrentLevelName;
	gAppCloseRequest = LawnGetCloseRequest;
	gAppHasUsedCheatKeys = LawnHasUsedCheatKeys;
	gExtractResourcesByName = Sexy::ExtractResourcesByName;
	gLawnApp = new LawnApp();
	SDL_Log("MY_CODE_MAIN: About to call Init");
	gLawnApp->Init();
	SDL_Log("MY_CODE_MAIN: About to call Start");
	gLawnApp->Start();
	SDL_Log("MY_CODE_MAIN: Start returned, about to call Shutdown");
	gLawnApp->Shutdown();
	if (gLawnApp)
		delete gLawnApp;

	return 0;
};
