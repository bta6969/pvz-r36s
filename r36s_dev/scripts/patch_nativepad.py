"""Control nativo sin PortMaster ni gptokeyb (PVZ_NATIVE_PAD=1).
El juego hace lo que hacia gptokeyb: stick izquierdo = cursor, A/R1 = clic, L1 = clic derecho,
B/Start/Select = ESC, Y = espacio, Select+Start = salir. Mapeo de la R36S incluido.
Uso: python patch_nativepad.py [raiz del proyecto]"""
import sys, os
ROOT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
p = os.path.join(ROOT, 'SexyAppFramework/platform/pc/Input.cpp')
s = open(p, encoding='utf-8').read()
if 'gNativePad' in s:
    print('ya aplicado'); sys.exit(0)

def sub(old, new):
    global s
    assert s.count(old) == 1, old[:70]
    s = s.replace(old, new)

# 1) estado + helpers del modo nativo
sub('''static std::unordered_map<int, KeyCode> gControllerButtonMap = {''',
'''// Modo nativo (PVZ_NATIVE_PAD=1): el juego hace lo que hacia gptokeyb (sin PortMaster).
// Igual que el modo pasivo, mas: stick izquierdo = cursor, A/R1 = clic, L1 = clic derecho,
// B/Start/Select = ESC, Y = espacio, Select+Start = salir.
static bool gNativePad = false;

static void NativeKey(Sexy::SexyAppBase* theApp, KeyCode theKey, bool theDown)
{
	theApp->mLastUserInputTick = theApp->mLastTimerTime;
	if (!theDown) { theApp->mWidgetManager->KeyUp(theKey); return; }
	// ESC en la pantalla de titulo (carga terminada) = salir, igual que con teclado
	if (theKey == KEYCODE_ESCAPE && gLawnApp && gLawnApp->mTitleScreen &&
		gLawnApp->mTitleScreen->mTitleState == TitleState::TITLESTATE_SCREEN && gLawnApp->mTitleScreen->mLoadingThreadComplete)
	{
		gLawnApp->CloseRequestAsync();
		return;
	}
	theApp->mWidgetManager->KeyDown(theKey);
}

static void NativeMouse(Sexy::SexyAppBase* theApp, bool theLeft, bool theDown)
{
	static Uint32 aLastLeftDown = 0;
	Sexy::WidgetManager* aWM = theApp->mWidgetManager;
	theApp->mMouseIn = true;
	theApp->mLastUserInputTick = theApp->mLastTimerTime;
	VirtualCursorClamp(aWM);
	int x = (int)gCurX, y = (int)gCurY;
	aWM->MouseMove(x, y);
	int aBtn = theLeft ? 1 : -1;
	if (theDown)
	{
		if (theLeft)
		{
			Uint32 aNow = SDL_GetTicks();
			if (aLastLeftDown && aNow - aLastLeftDown < 400) aBtn = 2; // doble clic (como SDL con un mouse)
			aLastLeftDown = aBtn == 2 ? 0 : aNow;
		}
		aWM->MouseDown(x, y, aBtn);
	}
	else
		aWM->MouseUp(x, y, aBtn);
}

// theGrid: modo Pad en el tablero -> los clics los maneja el tablero (como se ignoraban los de gptokeyb)
static void NativeButton(Sexy::SexyAppBase* theApp, int theButton, bool theDown, bool theGrid)
{
	switch (theButton)
	{
	case SDL_CONTROLLER_BUTTON_A:
	case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:	if (!theGrid) NativeMouse(theApp, true, theDown); break;
	case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:	if (!theGrid) NativeMouse(theApp, false, theDown); break;
	case SDL_CONTROLLER_BUTTON_B:
	case SDL_CONTROLLER_BUTTON_START:
	case SDL_CONTROLLER_BUTTON_BACK:			NativeKey(theApp, KEYCODE_ESCAPE, theDown); break;
	case SDL_CONTROLLER_BUTTON_Y:				NativeKey(theApp, KEYCODE_SPACE, theDown); break;
	default: break;
	}
}

// Stick izquierdo -> cursor (como gptokeyb: deadzone 2000, ~8 px de pantalla cada 16 ms a fondo)
static void UpdateStickCursor(Sexy::SexyAppBase* theApp)
{
	static Uint32 aLastTick = 0;
	Uint32 aNow = SDL_GetTicks();
	float aDt = aLastTick ? (aNow - aLastTick) / 1000.0f : 0.0f;
	aLastTick = aNow;
	if (!gController || !theApp->mWidgetManager || aDt <= 0 || aDt > 0.25f)
		return;
	const int aDead = 2000;
	int ax = SDL_GameControllerGetAxis(gController, SDL_CONTROLLER_AXIS_LEFTX);
	int ay = SDL_GameControllerGetAxis(gController, SDL_CONTROLLER_AXIS_LEFTY);
	if (abs(ax) <= aDead) ax = 0;
	if (abs(ay) <= aDead) ay = 0;
	if (ax == 0 && ay == 0)
		return;
	Sexy::WidgetManager* aWM = theApp->mWidgetManager;
	const Sexy::Rect& aSrc = aWM->mMouseSourceRect;
	const Sexy::Rect& aDst = aWM->mMouseDestRect;
	float aScaleX = aSrc.mWidth > 0 ? (float)aDst.mWidth / aSrc.mWidth : 1.0f;
	float aScaleY = aSrc.mHeight > 0 ? (float)aDst.mHeight / aSrc.mHeight : 1.0f;
	float aPxPerSec = 500.0f * Sexy::GetCursorSpeed(); // pixeles de pantalla por segundo a fondo
	VirtualCursorClamp(aWM);
	gCurX += ax / 32767.0f * aPxPerSec * aDt * aScaleX;
	gCurY += ay / 32767.0f * aPxPerSec * aDt * aScaleY;
	VirtualCursorClamp(aWM);
	theApp->mMouseIn = true;
	theApp->mLastUserInputTick = theApp->mLastTimerTime;
	aWM->MouseMove((int)gCurX, (int)gCurY);
}

static std::unordered_map<int, KeyCode> gControllerButtonMap = {''')

# 2) mapeo: sin PortMaster; archivo local / ArkOS + mapeo de la R36S incluido
sub('''	// Mapeo de controles: usar el de ArkOS/PortMaster (mismo que usan los demas ports).
	// 1) SDL_GAMECONTROLLERCONFIG (lo exporta el launcher via get_controls) -> SDL lo aplica solo.
	// 2) gamecontrollerdb.txt de PortMaster.
	// 3) gamecontrollerdb.txt junto al juego (respaldo).
	if (!SDL_getenv("SDL_GAMECONTROLLERCONFIG"))
	{
		static const char* aDbPaths[] = {
			"/opt/system/Tools/PortMaster/gamecontrollerdb.txt",
			"/opt/tools/PortMaster/gamecontrollerdb.txt",
			"/roms/ports/PortMaster/gamecontrollerdb.txt",
			"gamecontrollerdb.txt",
		};
		for (const char* aPath : aDbPaths)
		{
			int added = SDL_GameControllerAddMappingsFromFile(aPath);
			if (added > 0)
			{
				SDL_Log("Loaded %d controller mappings from %s", added, aPath);
				break;
			}
		}
	}''',
'''	// Mapeo de controles (sin PortMaster):
	// 1) SDL_GAMECONTROLLERCONFIG si alguien lo exporta -> SDL lo aplica solo.
	// 2) gamecontrollerdb.txt junto al juego o el de ArkOS (/opt/inttools).
	// 3) Mapeo de la R36S incluido en el juego (gana para ese control).
	if (!SDL_getenv("SDL_GAMECONTROLLERCONFIG"))
	{
		static const char* aDbPaths[] = { "gamecontrollerdb.txt", "/opt/inttools/gamecontrollerdb.txt" };
		for (const char* aPath : aDbPaths)
		{
			int added = SDL_GameControllerAddMappingsFromFile(aPath);
			if (added > 0)
			{
				SDL_Log("Loaded %d controller mappings from %s", added, aPath);
				break;
			}
		}
		SDL_GameControllerAddMapping("190000004b4800000011000000010000,GO-Super Gamepad,x:b2,a:b1,b:b0,y:b3,back:b12,guide:b16,start:b13,"
			"dpleft:b10,dpdown:b9,dpright:b11,dpup:b8,leftshoulder:b4,lefttrigger:b6,rightshoulder:b5,righttrigger:b7,"
			"leftstick:b14,rightstick:b15,leftx:a0,lefty:a1,rightx:a2,righty:a3,platform:Linux,");
		SDL_Log("Using built-in R36S controller mapping");
	}''')

sub('''	if (SDL_getenv("PVZ_NO_GAMEPAD"))
	{''', '''	if (SDL_getenv("PVZ_NATIVE_PAD"))
	{
		gPadPassive = gNativePad = gVirtualCursor = true;
		SDL_Log("PVZ_NATIVE_PAD set: the game handles the whole gamepad (no gptokeyb)");
	}
	else if (SDL_getenv("PVZ_NO_GAMEPAD"))
	{''')

# 3) stick -> cursor en menus / modo Cursor
sub('''	else if (gPadPassive)
		UpdateDpadCursor(this);''', '''	else if (gPadPassive)
	{
		UpdateDpadCursor(this);
		if (gNativePad) UpdateStickCursor(this);
	}''')

# 4) botones (Select+Start = salir; el resto como gptokeyb, sin tocar la logica del modo Pad)
sub('''					if (event.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK)
					{''', '''					if (gNativePad && gController && (event.cbutton.button == SDL_CONTROLLER_BUTTON_START || event.cbutton.button == SDL_CONTROLLER_BUTTON_BACK) &&
						SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_START) && SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_BACK))
					{
						SDL_Log("MY_CODE_PAD: Select+Start -> salir");
						mShutdown = true; // como SDL_QUIT
						break;
					}
					if (gNativePad) NativeButton(this, event.cbutton.button, true, aGrid);
					if (event.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK)
					{''')
sub('''			case SDL_CONTROLLERBUTTONUP:
				if (gPadPassive)
					break;''', '''			case SDL_CONTROLLERBUTTONUP:
				if (gPadPassive)
				{
					if (gNativePad) NativeButton(this, event.cbutton.button, false, aGrid);
					break;
				}''')
open(p, 'w', encoding='utf-8', newline='').write(s)
print('ok')
