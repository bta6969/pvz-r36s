#include <SDL.h>
#include <unordered_map>
#include <algorithm>

#include "SexyAppBase.h"
#include "graphics/GLInterface.h"
#include "graphics/GLImage.h"
#include "widget/WidgetManager.h"
#include "../../../LawnApp.h"
#include "../../../Resources.h"
#include "../../../Lawn/Widget/TitleScreen.h"

// Forward declaration - gLawnApp is defined in LawnApp.cpp in global namespace
extern ::LawnApp* gLawnApp;

static SDL_GameController* gController = nullptr;
namespace Sexy
{
	float gPadScrollY = 0.0f;

	// Ajustes del control (menu de opciones), guardados en el registro emulado:
	//   CursorSpeed (x100): velocidad del cursor (D-pad y stick) en modo cursor
	//   GridSpeed   (x100): velocidad del cuadro amarillo en modo joystick
	//   MouseAccel  (0/1) : el D-pad acelera si se mantiene apretado (por defecto 1)
	//   GamepadMode (0/1) : modo joystick estilo consola en el tablero (por defecto 0)
	static const float CURSOR_SPEED_MIN = 0.25f, CURSOR_SPEED_MAX = 2.5f;
	static float gCursorSpeed = 1.0f, gGridSpeed = 1.0f;
	static bool gMouseAccel = true, gGamepadMode = false;
	static bool gSettingsLoaded = false;
	bool gHideSoftCursor = false; // lo lee el backend GL al dibujar el cursor

	static float ClampSpeed(float theSpeed) { return std::max(CURSOR_SPEED_MIN, std::min(CURSOR_SPEED_MAX, theSpeed)); }

	static void LoadControlSettings()
	{
		if (gSettingsLoaded || !gSexyAppBase) return;
		gSettingsLoaded = true;
		int aValue;
		if (gSexyAppBase->RegistryReadInteger("CursorSpeed", &aValue)) gCursorSpeed = ClampSpeed(aValue / 100.0f);
		if (gSexyAppBase->RegistryReadInteger("GridSpeed", &aValue)) gGridSpeed = ClampSpeed(aValue / 100.0f);
		if (gSexyAppBase->RegistryReadInteger("MouseAccel", &aValue)) gMouseAccel = aValue != 0;
		if (gSexyAppBase->RegistryReadInteger("GamepadMode", &aValue)) gGamepadMode = aValue != 0;
		if (getenv("PVZ_GAMEPAD_MODE")) gGamepadMode = atoi(getenv("PVZ_GAMEPAD_MODE")) != 0; // pruebas
	}

	float GetCursorSpeed() { LoadControlSettings(); return gCursorSpeed; }
	void SetCursorSpeed(float theSpeed)
	{
		LoadControlSettings();
		gCursorSpeed = ClampSpeed(theSpeed);
		gSexyAppBase->RegistryWriteInteger("CursorSpeed", (int)(gCursorSpeed * 100 + 0.5f));
	}
	float GetGridSpeed() { LoadControlSettings(); return gGridSpeed; }
	void SetGridSpeed(float theSpeed)
	{
		LoadControlSettings();
		gGridSpeed = ClampSpeed(theSpeed);
		gSexyAppBase->RegistryWriteInteger("GridSpeed", (int)(gGridSpeed * 100 + 0.5f));
	}
	bool GetMouseAccel() { LoadControlSettings(); return gMouseAccel; }
	void SetMouseAccel(bool theOn) { LoadControlSettings(); gMouseAccel = theOn; gSexyAppBase->RegistryWriteInteger("MouseAccel", theOn ? 1 : 0); }
	bool GetGamepadMode() { LoadControlSettings(); return gGamepadMode; }
	void SetGamepadMode(bool theOn) { LoadControlSettings(); gGamepadMode = theOn; gSexyAppBase->RegistryWriteInteger("GamepadMode", theOn ? 1 : 0); }
	float CursorSpeedToSlider(float theSpeed) { return (theSpeed - CURSOR_SPEED_MIN) / (CURSOR_SPEED_MAX - CURSOR_SPEED_MIN); }
	float SliderToCursorSpeed(double theValue) { return CURSOR_SPEED_MIN + (float)theValue * (CURSOR_SPEED_MAX - CURSOR_SPEED_MIN); }
}
// Modo pasivo (PVZ_NO_GAMEPAD): gptokeyb traduce botones/sticks a teclado+mouse; el juego solo
// lee el D-pad para mover el cursor (esta version de gptokeyb no mueve el mouse con el D-pad).
static bool gPadPassive = false;

// Cursor virtual (PVZ_SOFT_CURSOR): el juego mantiene la posicion en coordenadas logicas.
// KMSDRM no tiene cursor de hardware y SDL_WarpMouse falla, asi que se usa el movimiento
// relativo (xrel/yrel) del mouse de gptokeyb + el D-pad, y los clics usan esta posicion.
static bool gVirtualCursor = false;
static float gCurX = 0.0f, gCurY = 0.0f;
static bool gCurInit = false;

// Limites del cursor segun la resolucion real: mMouseSourceRect = area de juego en pantalla
// (viewport, p.ej. 640x480 en la R36S), mMouseDestRect = coordenadas logicas (800x600).
// La flecha se dibuja hacia abajo/derecha de la punta: a la derecha y abajo se deja un margen
// (en pixeles de pantalla) para que no se salga de la pantalla y se pierda.
static const int CURSOR_MARGIN_RIGHT = 16;
static const int CURSOR_MARGIN_BOTTOM = 24;

static void VirtualCursorClamp(Sexy::WidgetManager* theWM)
{
	const Sexy::Rect& aDst = theWM->mMouseDestRect;
	const Sexy::Rect& aSrc = theWM->mMouseSourceRect;
	if (!gCurInit) { gCurInit = true; gCurX = aDst.mWidth / 2.0f; gCurY = aDst.mHeight / 2.0f; }
	float aScaleX = aSrc.mWidth > 0 ? (float)aDst.mWidth / aSrc.mWidth : 1.0f;   // logico por pixel de pantalla
	float aScaleY = aSrc.mHeight > 0 ? (float)aDst.mHeight / aSrc.mHeight : 1.0f;
	float aMaxX = std::max(0.0f, aDst.mWidth - 1 - CURSOR_MARGIN_RIGHT * aScaleX);
	float aMaxY = std::max(0.0f, aDst.mHeight - 1 - CURSOR_MARGIN_BOTTOM * aScaleY);
	static int aLogW = -1, aLogH = -1;
	if (aSrc.mWidth != aLogW || aSrc.mHeight != aLogH)
	{
		aLogW = aSrc.mWidth; aLogH = aSrc.mHeight;
		SDL_Log("MY_CODE_CURSOR: pantalla %dx%d (area de juego en %d,%d), logico %dx%d, cursor 0..%d x 0..%d",
			aSrc.mWidth, aSrc.mHeight, aSrc.mX, aSrc.mY, aDst.mWidth, aDst.mHeight, (int)aMaxX, (int)aMaxY);
	}
	gCurX = std::max(0.0f, std::min(aMaxX, gCurX));
	gCurY = std::max(0.0f, std::min(aMaxY, gCurY));
}

// Modo joystick del tablero (Lawn/Board.cpp)
bool GamepadBoard_Active();
void GamepadBoard_Move(int theDX, int theDY);
void GamepadBoard_Button(int theButton);
void GamepadBoard_Sync();
void GamepadBoard_ToggleMode();
bool GamepadBoard_CursorShovel();
void GamepadBoard_SeedStep(int theDir);
void GamepadBoard_Debug();
bool GamepadBoard_ToggleFree();
// Navegacion por menus (Lawn/System/GamepadNav.cpp)
bool GamepadNav_Move(int theDX, int theDY);
void GamepadNav_Update(bool theActive);
namespace Sexy { extern bool gNavHighlight; }

namespace Sexy
{
	// Mueve el cursor virtual a una posicion logica (lo usa el modo joystick)
	void SetVirtualCursor(int x, int y)
	{
		if (!gSexyAppBase || !gSexyAppBase->mWidgetManager) return;
		gCurInit = true;
		gCurX = (float)x;
		gCurY = (float)y;
		VirtualCursorClamp(gSexyAppBase->mWidgetManager);
		gSexyAppBase->mMouseIn = true;
		gSexyAppBase->mWidgetManager->MouseMove((int)gCurX, (int)gCurY);
	}
}

// D-pad / stick izquierdo -> casillas, con repeticion al mantener (velocidad = GridSpeed)
static int gGridHeldDX = 0, gGridHeldDY = 0;
static Uint32 gGridNextRepeat = 0;
static bool gNavMode = false; // true: el D-pad navega menus (GamepadNav); false: casillas del tablero

static void GamepadStep(int theDX, int theDY)
{
	if (gNavMode) GamepadNav_Move(theDX, theDY);
	else GamepadBoard_Move(theDX, theDY);
}

// Primer paso por evento (un toque corto no se pierde aunque el cuadro sea lento); la repeticion es por sondeo
static void GamepadGridPress(int theButton)
{
	int dx = 0, dy = 0;
	switch (theButton)
	{
	case SDL_CONTROLLER_BUTTON_DPAD_LEFT: dx = -1; break;
	case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: dx = 1; break;
	case SDL_CONTROLLER_BUTTON_DPAD_UP: dy = -1; break;
	case SDL_CONTROLLER_BUTTON_DPAD_DOWN: dy = 1; break;
	default: return;
	}
	// el sondeo de este mismo cuadro ya pudo haber dado el paso (SDL actualiza el estado al bombear eventos)
	if (gGridHeldDX == dx && gGridHeldDY == dy) return;
	GamepadStep(dx, dy);
	gGridHeldDX = dx; gGridHeldDY = dy;
	gGridNextRepeat = SDL_GetTicks() + (Uint32)(320.0f / Sexy::GetGridSpeed());
}

static void UpdateGamepadGrid()
{
	int& aHeldDX = gGridHeldDX;
	int& aHeldDY = gGridHeldDY;
	Uint32& aNextRepeat = gGridNextRepeat;
	if (!gController) return;
	int dx = SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) - SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
	int dy = SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_DPAD_DOWN) - SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_DPAD_UP);
	const int aStickDead = 16000;
	if (dx == 0 && dy == 0 && !gNavMode)
	{
		int ax = SDL_GameControllerGetAxis(gController, SDL_CONTROLLER_AXIS_LEFTX);
		int ay = SDL_GameControllerGetAxis(gController, SDL_CONTROLLER_AXIS_LEFTY);
		if (abs(ax) > aStickDead || abs(ay) > aStickDead)
		{
			if (abs(ax) >= abs(ay)) dx = ax > 0 ? 1 : -1;
			else dy = ay > 0 ? 1 : -1;
		}
	}
	Uint32 aNow = SDL_GetTicks();
	if (dx == 0 && dy == 0)
	{
		aHeldDX = aHeldDY = 0;
		return;
	}
	float aSpeed = Sexy::GetGridSpeed();
	if (dx != aHeldDX || dy != aHeldDY)
	{
		aHeldDX = dx; aHeldDY = dy;
		GamepadStep(dx, dy);
		aNextRepeat = aNow + (Uint32)(320.0f / aSpeed);
	}
	else if (aNow >= aNextRepeat)
	{
		GamepadStep(dx, dy);
		aNextRepeat = aNow + (Uint32)(130.0f / aSpeed);
	}
}

static void VirtualCursorMoveRel(Sexy::WidgetManager* theWM, int theXRel, int theYRel)
{
	const Sexy::Rect& aSrc = theWM->mMouseSourceRect;
	const Sexy::Rect& aDst = theWM->mMouseDestRect;
	VirtualCursorClamp(theWM);
	if (aSrc.mWidth > 0 && aSrc.mHeight > 0)
	{
		float aSpeed = Sexy::GetCursorSpeed();
		gCurX += theXRel * aSpeed * (float)aDst.mWidth / aSrc.mWidth;
		gCurY += theYRel * aSpeed * (float)aDst.mHeight / aSrc.mHeight;
	}
	VirtualCursorClamp(theWM);
}

static void UpdateDpadCursor(Sexy::SexyAppBase* theApp)
{
	static Uint32 aLastTick = 0, aHoldStart = 0;
	Uint32 aNow = SDL_GetTicks();
	float aDt = aLastTick ? (aNow - aLastTick) / 1000.0f : 0.0f;
	aLastTick = aNow;
	if (!gController || !theApp->mWidgetManager || aDt <= 0 || aDt > 0.25f)
		return;

	int dx = SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) - SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
	int dy = SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_DPAD_DOWN) - SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_DPAD_UP);
	if (dx == 0 && dy == 0)
	{
		aHoldStart = 0;
		return;
	}
	if (aHoldStart == 0)
		aHoldStart = aNow;

	// Velocidad en coordenadas logicas (800x600): arranque fino, acelera si se mantiene
	float aHeld = (aNow - aHoldStart) / 1000.0f;
	float aSpeed = Sexy::GetMouseAccel() ? (aHeld < 0.35f ? 160.0f : (aHeld < 1.0f ? 360.0f : 600.0f)) : 300.0f;
	aSpeed *= Sexy::GetCursorSpeed();
	Sexy::WidgetManager* aWM = theApp->mWidgetManager;
	VirtualCursorClamp(aWM);
	gCurX += dx * aSpeed * aDt;
	gCurY += dy * aSpeed * aDt;
	VirtualCursorClamp(aWM);
	theApp->mMouseIn = true;
	theApp->mLastUserInputTick = theApp->mLastTimerTime;
	aWM->MouseMove((int)gCurX, (int)gCurY);
}
// Modo nativo (PVZ_NATIVE_PAD=1): el juego hace lo que hacia gptokeyb (sin PortMaster).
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

static std::unordered_map<int, KeyCode> gControllerButtonMap = {
	{SDL_CONTROLLER_BUTTON_B,  KEYCODE_ESCAPE},
	{SDL_CONTROLLER_BUTTON_A,  KEYCODE_RETURN},
	{SDL_CONTROLLER_BUTTON_X,  KEYCODE_SPACE},
	{SDL_CONTROLLER_BUTTON_Y,  KEYCODE_SHIFT},
	{SDL_CONTROLLER_BUTTON_START, KEYCODE_ESCAPE},
	{SDL_CONTROLLER_BUTTON_BACK,  KEYCODE_SPACE},
	{SDL_CONTROLLER_BUTTON_DPAD_UP,    KEYCODE_UP},
	{SDL_CONTROLLER_BUTTON_DPAD_DOWN,  KEYCODE_DOWN},
	{SDL_CONTROLLER_BUTTON_DPAD_LEFT,  KEYCODE_LEFT},
	{SDL_CONTROLLER_BUTTON_DPAD_RIGHT, KEYCODE_RIGHT},
	{SDL_CONTROLLER_BUTTON_LEFTSHOULDER, KEYCODE_LBUTTON},
	{SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, KEYCODE_RBUTTON},
};

void SexyAppBase::InitInput()
{
	SDL_Init(SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER);

	// Mapeo de controles (sin PortMaster):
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
	}
	else
	{
		SDL_Log("Using controller mapping from SDL_GAMECONTROLLERCONFIG");
	}

	// Con gptokeyb (launcher de Ports) el control llega como teclado+mouse virtual:
	// no abrir el gamepad para no duplicar eventos.
	gVirtualCursor = SDL_getenv("PVZ_SOFT_CURSOR") != NULL;
	if (SDL_getenv("PVZ_NATIVE_PAD"))
	{
		gPadPassive = gNativePad = gVirtualCursor = true;
		SDL_Log("PVZ_NATIVE_PAD set: the game handles the whole gamepad (no gptokeyb)");
	}
	else if (SDL_getenv("PVZ_NO_GAMEPAD"))
	{
		gPadPassive = true;
		SDL_Log("PVZ_NO_GAMEPAD set: buttons/sticks handled by gptokeyb, D-pad moves cursor");
	}

	// Open the first available game controller
	for (int i = 0; i < SDL_NumJoysticks(); i++) {
		if (SDL_IsGameController(i)) {
			gController = SDL_GameControllerOpen(i);
			if (gController) {
				SDL_Log("Opened game controller: %s", SDL_GameControllerName(gController));
				char* mapping = SDL_GameControllerMapping(gController);
				SDL_Log("Controller mapping: %s", mapping);
				SDL_free(mapping);
				break;
			}
		}
	}

	if (!mMouseIn)
		mMouseIn = true;
}

bool SexyAppBase::StartTextInput(std::string& theInput)
{
	SDL_StartTextInput();
	return false;
}

void SexyAppBase::StopTextInput()
{
	SDL_StopTextInput();
}

bool SexyAppBase::ProcessDeferredMessages(bool singleMessage)
{
	SDL_Event event;
	if (gVirtualCursor && !gCurInit && mWidgetManager && mWidgetManager->mMouseDestRect.mWidth > 0)
	{
		VirtualCursorClamp(mWidgetManager); // arrancar centrado
		mWidgetManager->MouseMove((int)gCurX, (int)gCurY);
	}
	static bool aWasGrid = false;
	bool aGrid = gPadPassive && GamepadBoard_Active();
	// Modo Pad solo en partida (tablero): en menus el D-pad mueve el cursor como en modo Cursor.
	// La navegacion de menus (GamepadNav) queda disponible con PVZ_MENU_NAV=1.
	static const bool aMenuNavOn = getenv("PVZ_MENU_NAV") != nullptr;
	bool aNav = aMenuNavOn && gPadPassive && !aGrid && Sexy::GetGamepadMode();
	gNavMode = aNav;
	GamepadNav_Update(aNav);
	Sexy::gHideSoftCursor = aGrid || (aNav && Sexy::gNavHighlight);
	if (aGrid)
	{
		if (!aWasGrid) GamepadBoard_Sync();
		UpdateGamepadGrid();
	}
	else if (aNav)
		UpdateGamepadGrid(); // D-pad = saltar entre botones
	else if (gPadPassive)
	{
		UpdateDpadCursor(this);
		if (gNativePad) UpdateStickCursor(this);
	}
	if (aGrid != aWasGrid && getenv("PVZ_PROFILE"))
		SDL_Log("MY_CODE_PAD: modo joystick %s", aGrid ? "ACTIVO" : "inactivo");
	aWasGrid = aGrid;
	if (gController)
	{
		// Stick derecho: valor continuo para scroll (lo usa la pantalla de logros)
		int aAxis = SDL_GameControllerGetAxis(gController, SDL_CONTROLLER_AXIS_RIGHTY);
		const int aDead = 6000;
		gPadScrollY = abs(aAxis) < aDead ? 0.0f : (aAxis - (aAxis > 0 ? aDead : -aDead)) / (float)(32767 - aDead);
	}
	else
		gPadScrollY = 0.0f;
	while (SDL_PollEvent(&event))
	{
		switch(event.type)
		{
			case SDL_QUIT:
				mShutdown = true;
				break;

			case SDL_WINDOWEVENT:
				switch(event.window.event)
				{
					case SDL_WINDOWEVENT_RESIZED:
						mGLInterface->UpdateViewport();
						mWidgetManager->Resize(mScreenBounds, mGLInterface->mPresentationRect);
						break;

					case SDL_WINDOWEVENT_FOCUS_GAINED:
					case SDL_WINDOWEVENT_FOCUS_LOST:
						mActive = event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED;
						RehupFocus();
						break;
				}
				break;

			case SDL_MOUSEMOTION:
			{
				if (aGrid) break; // modo joystick: el cursor lo maneja el tablero
				if (!mMouseIn)
					mMouseIn = true;

				int x = event.motion.x;
				int y = event.motion.y;
				mWidgetManager->RemapMouse(x, y);
				if (gVirtualCursor)
				{
					VirtualCursorMoveRel(mWidgetManager, event.motion.xrel, event.motion.yrel);
					x = (int)gCurX;
					y = (int)gCurY;
				}

				mLastUserInputTick = mLastTimerTime;

				mWidgetManager->MouseMove(x, y);
				break;
			}

			case SDL_MOUSEBUTTONDOWN:
			{
				if (aGrid) break; // modo joystick: A/X los maneja el tablero (gptokeyb tambien manda clics)
				if (!mMouseIn)
					mMouseIn = true;

				int x = event.button.x;
				int y = event.button.y;
				mWidgetManager->RemapMouse(x, y);
				if (gVirtualCursor)
				{
					VirtualCursorClamp(mWidgetManager);
					x = (int)gCurX;
					y = (int)gCurY;
				}

				mLastUserInputTick = mLastTimerTime;

				mWidgetManager->MouseMove(x, y);
				int btn =
					(event.button.button == SDL_BUTTON_LEFT) ? 1 :
					(event.button.button == SDL_BUTTON_RIGHT) ? -1 :
					3;
				if (event.button.clicks == 2)
					btn = (event.button.button == SDL_BUTTON_LEFT) ? 2 : -2;

				mWidgetManager->MouseDown(x, y, btn);
				break;
			}

			case SDL_MOUSEBUTTONUP:
			{
				if (aGrid) break; // modo joystick: A/X los maneja el tablero (gptokeyb tambien manda clics)
				if (!mMouseIn)
					mMouseIn = true;

				int x = event.button.x;
				int y = event.button.y;
				mWidgetManager->RemapMouse(x, y);
				if (gVirtualCursor)
				{
					VirtualCursorClamp(mWidgetManager);
					x = (int)gCurX;
					y = (int)gCurY;
				}

				mLastUserInputTick = mLastTimerTime;

				mWidgetManager->MouseMove(x, y);
				int btn =
					(event.button.button == SDL_BUTTON_LEFT) ? 1 :
					(event.button.button == SDL_BUTTON_RIGHT) ? -1 :
					3;

				mWidgetManager->MouseUp(x, y, btn);
				break;
			}

			case SDL_KEYDOWN:
				mLastUserInputTick = mLastTimerTime;

				// Global ESCAPE handling - exit from title screen
				if (event.key.keysym.sym == SDLK_ESCAPE)
				{
					// Check if we're on title screen and loading is complete
					if (gLawnApp && gLawnApp->mTitleScreen &&
						gLawnApp->mTitleScreen->mTitleState == TitleState::TITLESTATE_SCREEN &&
						gLawnApp->mTitleScreen->mLoadingThreadComplete)
					{
						gLawnApp->CloseRequestAsync();
						break;
					}
				}

				/*
				if (wParam==VK_RETURN && uMsg==WM_SYSKEYDOWN && !mForceFullscreen && !mForceWindowed && mAllowAltEnter)
				{
					SwitchScreenMode(!mIsWindowed);
					ClearKeysDown();
					break;
				}
				else if ((wParam == 'D') && (mWidgetManager != NULL) && (mWidgetManager->mKeyDown[KEYCODE_CONTROL]) && (mWidgetManager->mKeyDown[KEYCODE_MENU]))
				{
					PlaySoundA("c:\\windows\\media\\Windows XP Menu Command.wav", NULL, SND_ASYNC);
					mDebugKeysEnabled = !mDebugKeysEnabled;
				}

				if (mDebugKeysEnabled)
				{
					if (DebugKeyDown(wParam))
						break;
				}
				*/

				mWidgetManager->KeyDown((KeyCode)event.key.keysym.sym);
				break;

			case SDL_KEYUP:
				mLastUserInputTick = mLastTimerTime;
				mWidgetManager->KeyUp((KeyCode)event.key.keysym.sym);
				break;

			case SDL_TEXTINPUT:
				mLastUserInputTick = mLastTimerTime;
				mWidgetManager->KeyChar((SexyChar)event.text.text[0]);
				break;

			case SDL_CONTROLLERBUTTONDOWN:
				if (gPadPassive)
				{
					if (getenv("PVZ_PROFILE"))
						SDL_Log("MY_CODE_PAD: boton %d grid=%d scene=%d dialogs=%d chooser=%p", event.cbutton.button, (int)GamepadBoard_Active(),
							gLawnApp ? (int)gLawnApp->mGameScene : -1, GetDialogCount(), gLawnApp ? (void*)gLawnApp->mSeedChooserScreen : nullptr);
					if (getenv("PVZ_PROFILE")) GamepadBoard_Debug();
					if (gNativePad && gController && (event.cbutton.button == SDL_CONTROLLER_BUTTON_START || event.cbutton.button == SDL_CONTROLLER_BUTTON_BACK) &&
						SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_START) && SDL_GameControllerGetButton(gController, SDL_CONTROLLER_BUTTON_BACK))
					{
						SDL_Log("MY_CODE_PAD: Select+Start -> salir");
						mShutdown = true; // como SDL_QUIT
						break;
					}
					if (gNativePad) NativeButton(this, event.cbutton.button, true, aGrid);
					if (event.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK)
					{
						GamepadBoard_ToggleMode(); // R3: Cursor <-> Pad (solo R3, a pedido del usuario)
						break;
					}
					if (event.cbutton.button == SDL_CONTROLLER_BUTTON_X && GamepadBoard_CursorShovel())
						break; // X en modo Cursor, en partida: pala
					if (GamepadBoard_Active())
					{
						gNavMode = false;
						GamepadGridPress(event.cbutton.button);
						GamepadBoard_Button(event.cbutton.button);
					}
					else if (gNavMode)
					{
						GamepadGridPress(event.cbutton.button);
					}
					break;
				}
				if (gController && event.cbutton.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gController)))
				{
					mLastUserInputTick = mLastTimerTime;
					auto it = gControllerButtonMap.find(event.cbutton.button);
					if (it != gControllerButtonMap.end())
					{
						SDL_Log("MY_CODE_CONTROLLER: button DOWN: %d -> KeyCode %d", event.cbutton.button, it->second);
						mWidgetManager->KeyDown(it->second);
					}
					else
					{
						SDL_Log("MY_CODE_CONTROLLER: button DOWN (unmapped): %d", event.cbutton.button);
					}
				}
				else
				{
					SDL_Log("MY_CODE_CONTROLLER: IGNORED DOWN - gController=%p which=%d expected=%d", gController, event.cbutton.which, gController ? SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gController)) : -1);
				}
				break;

			case SDL_CONTROLLERBUTTONUP:
				if (gPadPassive)
				{
					if (gNativePad) NativeButton(this, event.cbutton.button, false, aGrid);
					break;
				}
				if (gController && event.cbutton.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gController)))
				{
					mLastUserInputTick = mLastTimerTime;
					auto it = gControllerButtonMap.find(event.cbutton.button);
					if (it != gControllerButtonMap.end())
					{
						SDL_Log("MY_CODE_CONTROLLER: button UP: %d -> KeyCode %d", event.cbutton.button, it->second);
						mWidgetManager->KeyUp(it->second);
					}
					else
					{
						SDL_Log("MY_CODE_CONTROLLER: button UP (unmapped): %d", event.cbutton.button);
					}
				}
				else
				{
					SDL_Log("MY_CODE_CONTROLLER: IGNORED UP - gController=%p which=%d expected=%d", gController, event.cbutton.which, gController ? SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gController)) : -1);
				}
				break;

			case SDL_CONTROLLERAXISMOTION:
				if (gPadPassive)
				{
					// L2 / R2 (gatillos) en modo Pad: semilla anterior / siguiente
					static bool aL2Down = false, aR2Down = false;
					if (event.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT || event.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT)
					{
						bool aRight = event.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
						bool& aWas = aRight ? aR2Down : aL2Down;
						bool aDown = event.caxis.value > 16000;
						if (aDown && !aWas && GamepadBoard_Active())
							GamepadBoard_SeedStep(aRight ? 1 : -1);
						aWas = aDown;
					}
					break;
				}
				if (gController && event.caxis.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gController)))
				{
					// Handle analog stick as directional input with deadzone
					const int DEADZONE = 8000;
					int value = event.caxis.value;

					if (event.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX)
					{
						if (value < -DEADZONE)
							mWidgetManager->KeyDown(KEYCODE_LEFT);
						else
							mWidgetManager->KeyUp(KEYCODE_LEFT);
						if (value > DEADZONE)
							mWidgetManager->KeyDown(KEYCODE_RIGHT);
						else
							mWidgetManager->KeyUp(KEYCODE_RIGHT);
					}
					else if (event.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY)
					{
						if (value < -DEADZONE)
							mWidgetManager->KeyDown(KEYCODE_UP);
						else
							mWidgetManager->KeyUp(KEYCODE_UP);
						if (value > DEADZONE)
							mWidgetManager->KeyDown(KEYCODE_DOWN);
						else
							mWidgetManager->KeyUp(KEYCODE_DOWN);
					}
				}
				break;

			case SDL_CONTROLLERDEVICEADDED:
				if (!gController)
				{
					gController = SDL_GameControllerOpen(event.cdevice.which);
					if (gController)
					{
						SDL_Log("Opened game controller: %s", SDL_GameControllerName(gController));
					}
				}
				break;

			case SDL_CONTROLLERDEVICEREMOVED:
				if (gController && event.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gController)))
				{
					SDL_GameControllerClose(gController);
					gController = nullptr;
				}
				break;

			case SDL_MOUSEWHEEL:
				if (mWidgetManager && event.wheel.y != 0)
					mWidgetManager->MouseWheel(event.wheel.y > 0 ? 1 : -1);
				break;

			/*
			case WM_MOUSEWHEEL:
			{
				char aZDelta = ((short)HIWORD(wParam)) / 120;
				mWidgetManager->MouseWheel(aZDelta);
			}
			break;
			*/
		}
	}

	return SDL_HasEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
}