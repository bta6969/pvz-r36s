// R36S: navegacion "estilo consola" fuera del tablero (menus, dialogos, selector de semillas, almanaque, tienda).
// Con el modo Gamepad activo, el D-pad salta al elemento clicable mas cercano en esa direccion (boton, casilla,
// barra, paquete de semilla...), se marca con un recuadro amarillo y A hace clic ahi (el clic lo manda gptokeyb
// en la posicion del cursor virtual, que queda en el centro del elemento). El stick sigue moviendo el cursor libre.
// En una barra (Slider) izquierda/derecha cambian el valor.
#include <set>
#include <vector>
#include <cmath>
#include <algorithm>
#include <SDL.h>

#include "../../LawnApp.h"
#include "../../Sexy.TodLib/TodCommon.h"
#include "../Board.h"
#include "../../GameConstants.h"
#include "../../ConstEnums.h"
#include "../Widget/GameButton.h"
#include "../Widget/SeedChooserScreen.h"
#include "../Widget/AlmanacDialog.h"
#include "../Widget/StoreScreen.h"
#include "../Widget/LawnDialog.h"
#include "../Widget/GameSelector.h"
#include "../Widget/AchievementsScreen.h"
#include "../Widget/ContinueDialog.h"
#include "../Board.h"
#include "widget/WidgetManager.h"
#include "widget/ButtonWidget.h"
#include "widget/Checkbox.h"
#include "widget/Slider.h"
#include "widget/SliderListener.h"
#include "widget/EditWidget.h"

using namespace Sexy;

extern Rect aBackButtonRect; // AchievementsScreen.cpp (se mueve con el scroll)

namespace Sexy
{
	void SetVirtualCursor(int x, int y);      // platform/pc/Input.cpp
	bool gNavHighlight = false;               // lo dibuja el backend GL (recuadro amarillo)
	Rect gNavHighlightRect;
}

struct NavSpot
{
	Rect		mRect;
	Slider*		mSlider;
};

// ---- registro de GameButton (no son Widgets: se dibujan dentro de otro widget) ----
static std::set<GameButton*>& NavButtons()
{
	static std::set<GameButton*> aSet;
	return aSet;
}
void GamepadNav_RegisterButton(GameButton* theButton) { NavButtons().insert(theButton); }
void GamepadNav_UnregisterButton(GameButton* theButton) { NavButtons().erase(theButton); }

// ---- que widgets de primer nivel se pueden usar (respeta los dialogos modales) ----
static void GetAllowedRoots(std::vector<Widget*>& theRoots)
{
	WidgetManager* aWM = gLawnApp->mWidgetManager;
	bool aAllowed = aWM->mBaseModalWidget == nullptr;
	for (Widget* aWidget : aWM->mWidgets)
	{
		if (aWidget == aWM->mBaseModalWidget)
			aAllowed = true;
		if (aAllowed)
			theRoots.push_back(aWidget);
	}
}

static bool IsShownInTree(Widget* theWidget, const std::vector<Widget*>& theRoots)
{
	Widget* aTop = theWidget;
	for (Widget* w = theWidget; w; w = (Widget*)w->mParent)
	{
		if (!w->mVisible) return false;
		aTop = w;
		if (w->mParent == (WidgetContainer*)gLawnApp->mWidgetManager) break;
	}
	if (aTop->mParent != (WidgetContainer*)gLawnApp->mWidgetManager) return false;
	return std::find(theRoots.begin(), theRoots.end(), aTop) != theRoots.end();
}

static void AddSpot(std::vector<NavSpot>& theSpots, const Rect& theRect, Slider* theSlider = nullptr)
{
	Rect aScreen(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
	Rect aRect = theRect.Intersection(aScreen);
	if (aRect.mWidth < 6 || aRect.mHeight < 6) return;
	if (aRect.mWidth > 700 && aRect.mHeight > 450) return; // fondos enteros, no son botones
	NavSpot aSpot = { aRect, theSlider };
	theSpots.push_back(aSpot);
}

static void CollectWidgets(Widget* theWidget, std::vector<NavSpot>& theSpots)
{
	if (!theWidget->mVisible) return;
	bool aClickable = !theWidget->mDisabled && theWidget->mMouseVisible &&
		(dynamic_cast<ButtonWidget*>(theWidget) || dynamic_cast<Checkbox*>(theWidget) || dynamic_cast<EditWidget*>(theWidget));
	Slider* aSlider = dynamic_cast<Slider*>(theWidget);
	if (aSlider && theWidget->mDisabled) aSlider = nullptr;
	// botones del selector que se deslizaron fuera de pantalla (se dibujan con desplazamiento, el widget no se mueve)
	if (NewLawnButton* aNewButton = dynamic_cast<NewLawnButton*>(theWidget))
		if (abs(aNewButton->mButtonOffsetX) >= 400 || abs(aNewButton->mButtonOffsetY) >= 300)
			aClickable = false;
	if (aClickable || aSlider)
	{
		Point aPos = theWidget->GetAbsPos();
		AddSpot(theSpots, Rect(aPos.mX, aPos.mY, theWidget->mWidth, theWidget->mHeight), aSlider);
	}
	for (Widget* aChild : theWidget->mWidgets)
		CollectWidgets(aChild, theSpots);
}

static bool RootAllowed(Widget* theWidget, const std::vector<Widget*>& theRoots)
{
	return theWidget && theWidget->mWidgetManager && IsShownInTree(theWidget, theRoots);
}

static void CollectSpots(std::vector<NavSpot>& theSpots)
{
	std::vector<Widget*> aRoots;
	GetAllowedRoots(aRoots);
	for (Widget* aRoot : aRoots)
		CollectWidgets(aRoot, theSpots);

	SeedChooserScreen* aChooserOwner = gLawnApp->mSeedChooserScreen;
	Board* aBoardOwner = gLawnApp->mBoard;
	for (GameButton* aButton : NavButtons())
	{
		if (aButton->mBtnNoDraw || aButton->mDisabled)
			continue;
		// Algunos GameButton no tienen padre (coordenadas del widget que los dibuja): se resuelven a mano
		Widget* aParent = aButton->mParentWidget;
		if (!aParent && aChooserOwner && (aButton == aChooserOwner->mStartButton || aButton == aChooserOwner->mRandomButton ||
			aButton == aChooserOwner->mMenuButton || aButton == aChooserOwner->mViewLawnButton || aButton == aChooserOwner->mStoreButton ||
			aButton == aChooserOwner->mAlmanacButton || aButton == aChooserOwner->mImitaterButton))
			aParent = aChooserOwner;
		if (!aParent && aBoardOwner && (aButton == aBoardOwner->mMenuButton || aButton == aBoardOwner->mStoreButton))
			aParent = aBoardOwner;
		if (!aParent || !RootAllowed(aParent, aRoots))
			continue;
		Point aPos = aParent->GetAbsPos();
		AddSpot(theSpots, Rect(aPos.mX + aButton->mX, aPos.mY + aButton->mY, aButton->mWidth, aButton->mHeight));
	}

	// Selector de semillas: paquetes en la grilla y en el banco
	SeedChooserScreen* aChooser = gLawnApp->mSeedChooserScreen;
	if (aChooser && RootAllowed(aChooser, aRoots) && aChooser->mMouseVisible)
	{
		Point aPos = aChooser->GetAbsPos();
		for (int i = 0; i < NUM_SEEDS_IN_CHOOSER; i++)
		{
			ChosenSeed& aSeed = aChooser->mChosenSeeds[i];
			if (aSeed.mSeedState != ChosenSeedState::SEED_IN_CHOOSER && aSeed.mSeedState != ChosenSeedState::SEED_IN_BANK)
				continue;
			if (!gLawnApp->SeedTypeAvailable(aSeed.mSeedType))
				continue;
			AddSpot(theSpots, Rect(aPos.mX + aSeed.mX, aPos.mY + aSeed.mY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT));
		}
	}

	// Almanaque: plantas y zombis de la pagina abierta
	AlmanacDialog* aAlmanac = (AlmanacDialog*)gLawnApp->GetDialog(Dialogs::DIALOG_ALMANAC);
	if (aAlmanac && RootAllowed(aAlmanac, aRoots))
	{
		Point aPos = aAlmanac->GetAbsPos();
		if (aAlmanac->mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS)
		{
			for (int t = SeedType::SEED_PEASHOOTER; t < NUM_ALMANAC_SEEDS; t++)
			{
				if (!gLawnApp->SeedTypeAvailable((SeedType)t)) continue;
				int x, y;
				aAlmanac->GetSeedPosition((SeedType)t, x, y);
				Rect aRect = t == SeedType::SEED_IMITATER ? Rect(x, y, 34, 46) : Rect(x, y, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT);
				aRect.mX += aPos.mX; aRect.mY += aPos.mY;
				AddSpot(theSpots, aRect);
			}
		}
		else if (aAlmanac->mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES)
		{
			for (int i = 0; i < NUM_ALMANAC_ZOMBIES; i++)
			{
				ZombieType aType = AlmanacDialog::GetZombieType(i);
				if (aType == ZombieType::ZOMBIE_INVALID || !aAlmanac->ZombieIsShown(aType)) continue;
				int x, y;
				aAlmanac->GetZombiePosition(aType, x, y);
				AddSpot(theSpots, Rect(aPos.mX + x, aPos.mY + y, 76, 76));
			}
		}
	}

	// Logros: piedra "Back" y roca "More" (los dibuja el propio widget)
	if (gLawnApp->mGameSelector && gLawnApp->mGameSelector->mAchievementsWidget)
	{
		AchievementsWidget* aAch = gLawnApp->mGameSelector->mAchievementsWidget;
		if (aAch->mWidgetManager && aAch->mVisible && aAch->mY < 50 && gLawnApp->mGameSelector->mSlideCounter == 0)
		{
			Point aPos = aAch->GetAbsPos();
			AddSpot(theSpots, Rect(aPos.mX + aBackButtonRect.mX, aPos.mY + aBackButtonRect.mY, aBackButtonRect.mWidth, aBackButtonRect.mHeight));
			AddSpot(theSpots, Rect(aPos.mX + aAch->mMoreRockRect.mX, aPos.mY + aAch->mMoreRockRect.mY, aAch->mMoreRockRect.mWidth, aAch->mMoreRockRect.mHeight));
		}
	}

	// Tienda de Dave: articulos de la pagina
	StoreScreen* aStore = (StoreScreen*)gLawnApp->GetDialog(Dialogs::DIALOG_STORE);
	if (aStore && RootAllowed(aStore, aRoots))
	{
		Point aPos = aStore->GetAbsPos();
		for (int i = 0; i < MAX_PAGE_SPOTS; i++)
		{
			if (aStore->GetStoreItemType(i) == StoreItem::STORE_ITEM_INVALID) continue;
			int x, y;
			StoreScreen::GetStorePosition(i, x, y);
			AddSpot(theSpots, Rect(aPos.mX + x, aPos.mY + y, 50, 87));
		}
	}
}

static int SpotUnder(const std::vector<NavSpot>& theSpots, int x, int y)
{
	// el mas chico que contenga el punto (por si hay botones dentro de otros)
	int aBest = -1;
	for (int i = 0; i < (int)theSpots.size(); i++)
		if (theSpots[i].mRect.Contains(x, y) &&
			(aBest < 0 || theSpots[i].mRect.mWidth * theSpots[i].mRect.mHeight < theSpots[aBest].mRect.mWidth * theSpots[aBest].mRect.mHeight))
			aBest = i;
	return aBest;
}

static int IntervalGap(int a0, int a1, int b0, int b1)
{
	if (a1 < b0) return b0 - a1;
	if (b1 < a0) return a0 - b1;
	return 0;
}

static void FocusSpot(const NavSpot& theSpot)
{
	Sexy::SetVirtualCursor(theSpot.mRect.mX + theSpot.mRect.mWidth / 2, theSpot.mRect.mY + theSpot.mRect.mHeight / 2);
}

// D-pad: salto direccional. Devuelve true si hizo algo.
bool GamepadNav_Move(int theDX, int theDY)
{
	if (!gLawnApp || !gLawnApp->mWidgetManager) return false;
	std::vector<NavSpot> aSpots;
	CollectSpots(aSpots);
	WidgetManager* aWM = gLawnApp->mWidgetManager;
	if (aSpots.empty() && !(gLawnApp->mGameSelector && aWM->mFocusWidget == gLawnApp->mGameSelector->mAchievementsWidget)) return false;

	int cx = aWM->mLastMouseX, cy = aWM->mLastMouseY;
	int aCur = SpotUnder(aSpots, cx, cy);
	if (getenv("PVZ_PROFILE"))
	{
		SDL_Log("MY_CODE_NAV move %d,%d cur=%d mouse=%d,%d n=%d", theDX, theDY, aCur, cx, cy, (int)aSpots.size());
		for (int i = 0; i < (int)aSpots.size(); i++)
			SDL_Log("MY_CODE_NAV  %d: %d,%d %dx%d", i, aSpots[i].mRect.mX, aSpots[i].mRect.mY, aSpots[i].mRect.mWidth, aSpots[i].mRect.mHeight);
	}

	// Barra: izquierda/derecha cambian el valor
	if (aCur >= 0 && aSpots[aCur].mSlider && theDX != 0)
	{
		Slider* aSlider = aSpots[aCur].mSlider;
		double aVal = std::max(0.0, std::min(1.0, aSlider->mVal + theDX * 0.05));
		aSlider->SetValue(aVal);
		if (aSlider->mListener) aSlider->mListener->SliderVal(aSlider->mId, aSlider->mVal);
		aSlider->MarkDirty();
		return true;
	}

	Rect aFrom = aCur >= 0 ? aSpots[aCur].mRect : Rect(cx, cy, 1, 1);
	int fx = aFrom.mX + aFrom.mWidth / 2, fy = aFrom.mY + aFrom.mHeight / 2;
	int aBest = -1;
	double aBestScore = 1e18;
	for (int i = 0; i < (int)aSpots.size(); i++)
	{
		if (i == aCur) continue;
		const Rect& r = aSpots[i].mRect;
		if (r.Contains(fx, fy)) continue;
		int hx = r.mX + r.mWidth / 2, hy = r.mY + r.mHeight / 2;
		double aAlong, aPerp, aGap, aOff;
		if (theDX != 0)
		{
			aAlong = (hx - fx) * theDX;
			aGap = IntervalGap(aFrom.mY, aFrom.mY + aFrom.mHeight, r.mY, r.mY + r.mHeight);
			aOff = abs(hy - fy);
		}
		else
		{
			aAlong = (hy - fy) * theDY;
			aGap = IntervalGap(aFrom.mX, aFrom.mX + aFrom.mWidth, r.mX, r.mX + r.mWidth);
			aOff = abs(hx - fx);
		}
		if (aAlong <= 4) continue;
		// si no se solapan en el eje perpendicular, tiene que estar dentro de un cono de 45 grados
		if (aGap > 0 && aOff > aAlong) continue;
		// el centro del destino tiene que quedar pasando el borde del actual en esa direccion
		if (theDX > 0 && hx <= aFrom.mX + aFrom.mWidth) continue;
		if (theDX < 0 && hx >= aFrom.mX) continue;
		if (theDY > 0 && hy <= aFrom.mY + aFrom.mHeight) continue;
		if (theDY < 0 && hy >= aFrom.mY) continue;
		aPerp = aGap + aOff * 0.25;
		double aScore = aAlong + aPerp * 2.0;
		if (aGap > 0) aScore += 2000; // primero lo que esta en la misma fila/columna
		if (aScore < aBestScore) { aBestScore = aScore; aBest = i; }
	}
	// Logros: si no hay nada mas arriba/abajo, el D-pad desplaza la lista
	if (aBest < 0 && theDY != 0 && gLawnApp->mGameSelector && gLawnApp->mGameSelector->mAchievementsWidget &&
		aWM->mFocusWidget == gLawnApp->mGameSelector->mAchievementsWidget)
	{
		gLawnApp->mGameSelector->mAchievementsWidget->KeyDown(theDY < 0 ? KeyCode::KEYCODE_UP : KeyCode::KEYCODE_DOWN);
		return true;
	}
	if (aBest < 0)
	{
		// sin nada en esa direccion: si el cursor no esta sobre nada, ir al mas cercano
		if (aCur >= 0) return false;
		for (int i = 0; i < (int)aSpots.size(); i++)
		{
			const Rect& r = aSpots[i].mRect;
			double d = hypot(r.mX + r.mWidth / 2.0 - cx, r.mY + r.mHeight / 2.0 - cy);
			if (d < aBestScore) { aBestScore = d; aBest = i; }
		}
	}
	if (aBest < 0) return false;
	FocusSpot(aSpots[aBest]);
	return true;
}

// Una vez por cuadro: recuadro amarillo sobre lo que esta debajo del cursor; si cambio la pantalla (dialogo nuevo)
// y el cursor no esta sobre nada, se pone solo en el elemento mas cercano.
void GamepadNav_Update(bool theActive)
{
	Sexy::gNavHighlight = false;
	if (!theActive || !gLawnApp || !gLawnApp->mWidgetManager) return;
	std::vector<NavSpot> aSpots;
	CollectSpots(aSpots);
	WidgetManager* aWM = gLawnApp->mWidgetManager;

	static Widget* aLastModal = nullptr;
	static int aLastDialogs = -1;
	static Widget* aLastFocus = nullptr;
	static bool aFocusPending = false;
	bool aScreenChanged = aWM->mBaseModalWidget != aLastModal || gLawnApp->GetDialogCount() != aLastDialogs;
	// cambio de pantalla sin dialogo (p. ej. logros <-> selector): esperar a que termine el deslizamiento
	if (aWM->mFocusWidget != aLastFocus) { aFocusPending = true; aLastFocus = aWM->mFocusWidget; }
	if (aFocusPending && !(gLawnApp->mGameSelector && gLawnApp->mGameSelector->mSlideCounter > 0))
	{
		aFocusPending = false;
		aScreenChanged = true;
	}
	aLastModal = aWM->mBaseModalWidget;
	aLastDialogs = gLawnApp->GetDialogCount();

	int aCur = SpotUnder(aSpots, aWM->mLastMouseX, aWM->mLastMouseY);
	if (aScreenChanged && !aSpots.empty())
	{
		// dialogo nuevo: foco en el boton "seguro" (Continuar / No / el unico boton); si no hay, el primero en orden de lectura
		Widget* aDialog = aWM->mBaseModalWidget;
		ButtonWidget* aDefault = nullptr;
		if (ContinueDialog* aContinue = dynamic_cast<ContinueDialog*>(aDialog))
			aDefault = aContinue->mContinueButton;
		else if (LawnDialog* aLawnDialog = dynamic_cast<LawnDialog*>(aDialog))
			aDefault = (aLawnDialog->mLawnNoButton && aLawnDialog->mLawnNoButton->mVisible) ? aLawnDialog->mLawnNoButton : aLawnDialog->mLawnYesButton;
		if (aDefault && aDefault->mVisible && aDefault->mWidgetManager)
		{
			Point aPos = aDefault->GetAbsPos();
			Sexy::SetVirtualCursor(aPos.mX + aDefault->mWidth / 2, aPos.mY + aDefault->mHeight / 2);
		}
		else if (aDialog)
		{
			Point aDlg = aDialog->GetAbsPos();
			Rect aDlgRect(aDlg.mX, aDlg.mY, aDialog->mWidth, aDialog->mHeight);
			int aFirst = -1;
			for (int i = 0; i < (int)aSpots.size(); i++)
			{
				const Rect& r = aSpots[i].mRect;
				if (!aDlgRect.Intersects(r)) continue;
				if (aFirst < 0 || r.mY + 8 < aSpots[aFirst].mRect.mY || (abs(r.mY - aSpots[aFirst].mRect.mY) <= 8 && r.mX < aSpots[aFirst].mRect.mX))
					aFirst = i;
			}
			if (aFirst >= 0) FocusSpot(aSpots[aFirst]);
			else if (aCur < 0) GamepadNav_Move(0, 0);
		}
		else if (aCur < 0)
			GamepadNav_Move(0, 0); // va al mas cercano
		aCur = SpotUnder(aSpots, aWM->mLastMouseX, aWM->mLastMouseY);
	}
	if (aCur >= 0)
	{
		Sexy::gNavHighlight = true;
		Sexy::gNavHighlightRect = aSpots[aCur].mRect;
	}
}
