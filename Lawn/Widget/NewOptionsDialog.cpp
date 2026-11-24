#include <vector>
#include "graphics/Font.h"
#include "../Board.h"
#include "GameButton.h"
#include "../Cutscene.h"
#include "AlmanacDialog.h"
#include "../LawnCommon.h"
#include "../../LawnApp.h"
#include "../System/Music.h"
#include "../../Resources.h"
#include "NewOptionsDialog.h"
#include "../../ConstEnums.h"
#include "../../Sexy.TodLib/TodFoley.h"
#include "widget/Slider.h"

namespace Sexy
{
	// R36S: velocidad del cursor, definida en platform/pc/Input.cpp
	float GetCursorSpeed();
	void SetCursorSpeed(float theSpeed);
	float GetGridSpeed();
	void SetGridSpeed(float theSpeed);
	bool GetMouseAccel();
	void SetMouseAccel(bool theOn);
	bool GetGamepadMode();
	void SetGamepadMode(bool theOn);
	float CursorSpeedToSlider(float theSpeed);
	float SliderToCursorSpeed(double theValue);
}
#include "widget/Checkbox.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "LawnDialog.h"
#include "AchievementsScreen.h"
#include "../System/PlayerInfo.h"

// R36S: dos dialogos con casillas, abiertos desde la pantalla Help del menu:
// - "Codes": los codigos del PC que se tipean en el menu principal (GameSelector::KeyDown); la consola
//   no tiene teclado. Mismo efecto y mismas condiciones (pinata/dance/daisies requieren progreso).
// - "Cheat Codes": trucos de partida (Unlimited Sun, Instant Recharge, Free Planting, Invincible Plants,
//   One-Hit Kills, Auto Collect, Free Shop, Plant Anywhere, Freeze Zombies).
// Tambien se abren desde el menu de pausa (botones en las esquinas de arriba).
// Todo dura la sesion (se apaga al cerrar el juego), igual que los codigos originales.
extern bool gCheatPlantAnywhere, gCheatFreezeZombies, gCheatMultiPlants; // Board.cpp
extern bool gCheatFastPlants, gCheatSunRain, gCheatMoneyRain, gCheatInfiniteMowers, gCheatNoZombieWaves, gCheatHitboxes; // Board.cpp
extern bool gSlowMo, gFastMo; // LawnApp.cpp
extern bool gCheatHiddenGames; // ChallengeScreen.cpp

class CheatCodesDialog : public LawnDialog, public Sexy::CheckboxListener
{
public:
	enum { CHEAT_MUSTACHE, CHEAT_TRICKEDOUT, CHEAT_FUTURE, CHEAT_PINATA, CHEAT_DANCE, CHEAT_DAISIES, CHEAT_SUKHBIR,
		NUM_CODES,
		CHEAT_UNLIMITED_SUN = NUM_CODES, CHEAT_INSTANT_RECHARGE, CHEAT_FREE_PLANTING, CHEAT_PLANT_ANYWHERE,
		CHEAT_MULTI_PLANTS, CHEAT_FAST_PLANTS, CHEAT_INVINCIBLE_PLANTS, CHEAT_SUN_RAIN, CHEAT_AUTO_COLLECT,
		CHEAT_ONE_HIT_KILLS, CHEAT_FREEZE_ZOMBIES, CHEAT_NO_ZOMBIE_WAVES, CHEAT_INFINITE_MOWERS,
		CHEAT_MONEY_RAIN, CHEAT_SLOW_MOTION, CHEAT_HITBOXES,
		CHEAT_FREE_SHOP,	// desde aca: no son de nivel, solo se muestran en Help
		CHEAT_HIDDEN_GAMES,
		NUM_CHEATS };
	Sexy::Checkbox*			mCheckboxes[NUM_CHEATS] = {};
	bool					mGameCheats;	// true = "Cheat Codes" (trucos de partida), false = "Codes"
	int						mFirst, mLast;	// rango de casillas que muestra este dialogo

	CheatCodesDialog(LawnApp* theApp, bool theGameCheats, bool theInGame) : LawnDialog(theApp, Dialogs::DIALOG_CHEAT_CODES, true,
		theGameCheats ? __S("Cheat Codes") : __S("Codes"), __S(""), __S("[DIALOG_BUTTON_OK]"), Dialog::BUTTONS_FOOTER)
	{
		mGameCheats = theGameCheats;
		mFirst = theGameCheats ? NUM_CODES : 0;
		mLast = theGameCheats ? NUM_CHEATS : NUM_CODES;
		if (theGameCheats && theInGame) mLast = CHEAT_FREE_SHOP; // en partida: solo trucos de nivel
		mVerticalCenterText = false;
		for (int i = mFirst; i < mLast; i++)
			mCheckboxes[i] = MakeNewCheckbox(i, this, IsOn(i));
		CalcSize(mGameCheats ? 350 : 260, 170 + (NumRows() - 4) * RowStep()); // ancho para 2 columnas, alto para las filas
	}
	~CheatCodesDialog()
	{
		for (int i = mFirst; i < mLast; i++)
			delete mCheckboxes[i];
	}
	static const SexyChar* Name(int i)
	{
		static const SexyChar* aNames[NUM_CHEATS] = { __S("Mustache"), __S("Trickedout"), __S("Future"), __S("Pinata"), __S("Dance"), __S("Daisies"), __S("Sukhbir"),
			__S("Unlimited Sun"), __S("Instant Recharge"), __S("Free Planting"), __S("Plant Anywhere"),
			__S("Multi Plants"), __S("Fast Plants"), __S("Invincible Plants"), __S("Sun Rain"), __S("Auto Collect"),
			__S("One-Hit Kills"), __S("Freeze Zombies"), __S("No Zombie Waves"), __S("Infinite Mowers"),
			__S("Money Rain"), __S("Slow Motion"), __S("Show Hitboxes"), __S("Free Shop"), __S("Hidden Mini-Games") };
		return aNames[i];
	}
	bool CanUse(int i)
	{
		if (i == CHEAT_PINATA) return mApp->CanDoPinataMode();
		if (i == CHEAT_DANCE) return mApp->CanDoDanceMode();
		if (i == CHEAT_DAISIES) return mApp->CanDoDaisyMode();
		return true;
	}
	bool IsOn(int i)
	{
		switch (i)
		{
		case CHEAT_MUSTACHE:	return mApp->mMustacheMode;
		case CHEAT_TRICKEDOUT:	return mApp->mSuperMowerMode;
		case CHEAT_FUTURE:		return mApp->mFutureMode;
		case CHEAT_PINATA:		return mApp->mPinataMode;
		case CHEAT_DANCE:		return mApp->mDanceMode;
		case CHEAT_DAISIES:		return mApp->mDaisyMode;
		case CHEAT_SUKHBIR:		return mApp->mSukhbirMode;
		case CHEAT_UNLIMITED_SUN:		return gCheatUnlimitedSun;
		case CHEAT_INSTANT_RECHARGE:	return gCheatInstantRecharge;
		case CHEAT_FREE_PLANTING:		return mApp->mEasyPlantingCheat;
		case CHEAT_INVINCIBLE_PLANTS:	return gCheatInvinciblePlants;
		case CHEAT_ONE_HIT_KILLS:		return gCheatOneHitKills;
		case CHEAT_AUTO_COLLECT:		return gCheatAutoCollect;
		case CHEAT_PLANT_ANYWHERE:		return gCheatPlantAnywhere;
		case CHEAT_FREEZE_ZOMBIES:		return gCheatFreezeZombies;
		case CHEAT_MULTI_PLANTS:			return gCheatMultiPlants;
		case CHEAT_FAST_PLANTS:			return gCheatFastPlants;
		case CHEAT_SUN_RAIN:				return gCheatSunRain;
		case CHEAT_MONEY_RAIN:			return gCheatMoneyRain;
		case CHEAT_INFINITE_MOWERS:		return gCheatInfiniteMowers;
		case CHEAT_NO_ZOMBIE_WAVES:		return gCheatNoZombieWaves;
		case CHEAT_SLOW_MOTION:			return gSlowMo;
		case CHEAT_HITBOXES:				return gCheatHitboxes;
		case CHEAT_HIDDEN_GAMES:			return gCheatHiddenGames;
		default:						return gCheatFreeShop;
		}
	}
	virtual void AddedToManager(WidgetManager* theWidgetManager)
	{
		LawnDialog::AddedToManager(theWidgetManager);
		for (int i = mFirst; i < mLast; i++)
			AddWidget(mCheckboxes[i]);
	}
	virtual void RemovedFromManager(WidgetManager* theWidgetManager)
	{
		LawnDialog::RemovedFromManager(theWidgetManager);
		for (int i = mFirst; i < mLast; i++)
			RemoveWidget(mCheckboxes[i]);
	}
	// 2 columnas (se llena primero la izquierda); cada celda = casilla + nombre a la derecha.
	// El bloque se centra con el ancho del nombre mas largo, asi las casillas quedan alineadas.
	int NumRows() { return (mLast - mFirst + 1) / 2; }
	int RowStep() { return NumRows() > 6 ? 32 : 36; }
	int ColWidth()
	{
		int aMax = 0;
		for (int i = mFirst; i < mLast; i++) aMax = std::max(aMax, FONT_DWARVENTODCRAFT18->StringWidth(Name(i)));
		return IMAGE_OPTIONS_CHECKBOX0->mWidth + 8 + aMax;
	}
	// theX = casilla (el nombre va a su derecha); filas ancladas abajo, sobre el boton OK.
	void CellPos(int i, int& theX, int& theY)
	{
		int aIdx = i - mFirst;
		int aCol = aIdx / NumRows(), aRow = aIdx % NumRows();
		int aGap = 40, aColW = ColWidth();
		theX = GetLeft() + (GetWidth() - (2 * aColW + aGap)) / 2 + aCol * (aColW + aGap);
		theY = mHeight - 140 - (NumRows() - 1 - aRow) * RowStep();
	}
	virtual void Resize(int theX, int theY, int theWidth, int theHeight)
	{
		LawnDialog::Resize(theX, theY, theWidth, theHeight);
		for (int i = mFirst; i < mLast; i++)
		{
			int aX, aY;
			CellPos(i, aX, aY);
			mCheckboxes[i]->Resize(aX, aY - 6, IMAGE_OPTIONS_CHECKBOX0->mWidth, IMAGE_OPTIONS_CHECKBOX0->mHeight);
		}
	}
	virtual void Draw(Graphics* g)
	{
		LawnDialog::Draw(g);
		for (int i = mFirst; i < mLast; i++)
		{
			int aX, aY;
			CellPos(i, aX, aY);
			Color aColor = CanUse(i) ? Color(107, 109, 145) : Color(70, 70, 80);
			TodDrawString(g, Name(i), aX + IMAGE_OPTIONS_CHECKBOX0->mWidth + 8, aY + 15, FONT_DWARVENTODCRAFT18, aColor, DrawStringJustification::DS_ALIGN_LEFT);
		}
	}
	virtual void CheckboxChecked(int theId, bool checked)
	{
		if (!CanUse(theId))
		{
			mCheckboxes[theId]->mChecked = false;
			mApp->PlaySample(Sexy::SOUND_BUZZER);
			// R36S: explicar como desbloquearlo (altura del Tree of Wisdom, igual que el original)
			int aNeed = theId == CHEAT_PINATA ? 1000 : theId == CHEAT_DANCE ? 500 : 100;
			int aHave = mApp->mPlayerInfo ? mApp->mPlayerInfo->mChallengeRecords[(int)GameMode::GAMEMODE_TREE_OF_WISDOM - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1] : 0;
			std::string aMsg = Sexy::StrFormat("Grow your Tree of Wisdom to %d feet to unlock it.\n\nNow: %d feet. Buy Tree Food at Crazy Dave's shop.", aNeed, aHave);
			std::string aTitle = std::string(Name(theId)) + " is locked";
			mApp->LawnMessageBox(Dialogs::DIALOG_MESSAGE, aTitle.c_str(), aMsg.c_str(), __S("[DIALOG_BUTTON_OK]"), __S(""), Dialog::BUTTONS_FOOTER);
			return;
		}
		// mismo sonido que al tipear el codigo en el menu
		switch (theId)
		{
		case CHEAT_MUSTACHE:
			mApp->mMustacheMode = checked;
			mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);
			if (checked) ReportAchievement::GiveAchievement(mApp, MustacheMode, false);
			break;
		case CHEAT_TRICKEDOUT:	mApp->mSuperMowerMode = checked;	mApp->PlayFoley(FoleyType::FOLEY_ZAMBONI);			break;
		case CHEAT_FUTURE:		mApp->mFutureMode = checked;		mApp->PlaySample(Sexy::SOUND_BOING);				break;
		case CHEAT_PINATA:		mApp->mPinataMode = checked;		mApp->PlayFoley(FoleyType::FOLEY_JUICY);			break;
		case CHEAT_DANCE:		mApp->mDanceMode = checked;			mApp->PlayFoley(FoleyType::FOLEY_DANCER);			break;
		case CHEAT_DAISIES:		mApp->mDaisyMode = checked;			mApp->PlaySample(Sexy::SOUND_LOADINGBAR_FLOWER);	break;
		case CHEAT_SUKHBIR:		mApp->mSukhbirMode = checked;		mApp->PlaySample(Sexy::SOUND_SUKHBIR);				break;
		case CHEAT_UNLIMITED_SUN:		gCheatUnlimitedSun = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_INSTANT_RECHARGE:	gCheatInstantRecharge = checked;	mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_FREE_PLANTING:		mApp->mEasyPlantingCheat = checked;	mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_INVINCIBLE_PLANTS:	gCheatInvinciblePlants = checked;	mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_ONE_HIT_KILLS:		gCheatOneHitKills = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_AUTO_COLLECT:		gCheatAutoCollect = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_FREE_SHOP:			gCheatFreeShop = checked;			mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_PLANT_ANYWHERE:		gCheatPlantAnywhere = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_FREEZE_ZOMBIES:		gCheatFreezeZombies = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_MULTI_PLANTS:			gCheatMultiPlants = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_FAST_PLANTS:			gCheatFastPlants = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_SUN_RAIN:				gCheatSunRain = checked;			mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_MONEY_RAIN:			gCheatMoneyRain = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_INFINITE_MOWERS:		gCheatInfiniteMowers = checked;	mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_NO_ZOMBIE_WAVES:		gCheatNoZombieWaves = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_SLOW_MOTION:			gSlowMo = checked; gFastMo = false;	mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_HITBOXES:				gCheatHitboxes = checked;			mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_HIDDEN_GAMES:			gCheatHiddenGames = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		}
	}
};

// R36S: abre "Codes" o "Cheat Codes" (botones de la pantalla Help del menu)
void ShowCheatCodesDialog(LawnApp* theApp, bool theGameCheats, bool theInGame)
{
	CheatCodesDialog* aDialog = new CheatCodesDialog(theApp, theGameCheats, theInGame);
	theApp->CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	theApp->AddDialog(Dialogs::DIALOG_CHEAT_CODES, aDialog);
	aDialog->WaitForResult(true);
}

using namespace Sexy;

//0x45C050
NewOptionsDialog::NewOptionsDialog(LawnApp* theApp, bool theFromGameSelector) : 
	Dialog(nullptr, nullptr, Dialogs::DIALOG_NEWOPTIONS, true, __S("Options"), __S(""), __S(""), Dialog::BUTTONS_NONE)
{
    mApp = theApp;
    mFromGameSelector = theFromGameSelector;
    SetColor(Dialog::COLOR_BUTTON_TEXT, Color(255, 255, 100));
    mAlmanacButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Almanac, this, __S("[VIEW_ALMANAC_BUTTON]"));
    mRestartButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Restart, this, __S("[RESTART_LEVEL_BUTTON]")); // @Patoke: wrong local name
    mBackToMainButton = MakeButton(NewOptionsDialog::NewOptionsDialog_MainMenu, this, __S("[MAIN_MENU_BUTTON]"));

    mBackToGameButton = MakeNewButton(
        Dialog::ID_OK, 
        this, 
        __S("[BACK_TO_GAME]"), 
        nullptr, 
        IMAGE_OPTIONS_BACKTOGAMEBUTTON0, 
        IMAGE_OPTIONS_BACKTOGAMEBUTTON0, 
        IMAGE_OPTIONS_BACKTOGAMEBUTTON2
    );
    mBackToGameButton->mTranslateX = 0;
    mBackToGameButton->mTranslateY = 0;
    mBackToGameButton->mTextOffsetX = -2;
    mBackToGameButton->mTextOffsetY = -5;
    mBackToGameButton->mTextDownOffsetX = 0;
    mBackToGameButton->mTextDownOffsetY = 1;
    mBackToGameButton->SetFont(FONT_DWARVENTODCRAFT36GREENINSET);
    mBackToGameButton->SetColor(ButtonWidget::COLOR_LABEL, Color::White);
    mBackToGameButton->SetColor(ButtonWidget::COLOR_LABEL_HILITE, Color::White);
    mBackToGameButton->mHiliteFont = FONT_DWARVENTODCRAFT36BRIGHTGREENINSET;
    
    mMusicVolumeSlider = new Slider(IMAGE_OPTIONS_SLIDERSLOT, IMAGE_OPTIONS_SLIDERKNOB2, NewOptionsDialog::NewOptionsDialog_MusicVolume, this);
    double aMusicVolume = theApp->GetMusicVolume();
    aMusicVolume = std::max(0.0, std::min(1.0, aMusicVolume));
    mMusicVolumeSlider->SetValue(aMusicVolume);

    mSfxVolumeSlider = new Slider(IMAGE_OPTIONS_SLIDERSLOT, IMAGE_OPTIONS_SLIDERKNOB2, NewOptionsDialog::NewOptionsDialog_SoundVolume, this);
    mSfxVolumeSlider->SetValue(theApp->GetSfxVolume() / 0.65);

    // R36S: "Full Screen" no tiene sentido en la consola; en su lugar, velocidad del cursor (D-pad y stick)
    mCursorSpeedSlider = new Slider(IMAGE_OPTIONS_SLIDERSLOT, IMAGE_OPTIONS_SLIDERKNOB2, NewOptionsDialog::NewOptionsDialog_CursorSpeed, this);
    // R36S: "3D Acceleration" no aplica en la consola; en su lugar modo joystick y aceleracion del cursor
    mGamepadButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Gamepad, this, __S(""));
    UpdateModeButton();
    mMouseAccelCheckbox = MakeNewCheckbox(NewOptionsDialog::NewOptionsDialog_MouseAccel, this, Sexy::GetMouseAccel());
    // R36S: "Codes" y "Cheat Codes" en las esquinas de arriba (solo en el menu de pausa)
    //    mismo estilo que los botones de la pantalla Help
    mCodesButton = MakeNewButton(NewOptionsDialog::NewOptionsDialog_Codes, this, __S("Codes"), FONT_BRIANNETOD12,
        IMAGE_SEEDCHOOSER_BUTTON2, IMAGE_SEEDCHOOSER_BUTTON2_GLOW, IMAGE_SEEDCHOOSER_BUTTON2_GLOW);
    mCheatsButton = MakeNewButton(NewOptionsDialog::NewOptionsDialog_Cheats, this, __S("Cheat Codes"), FONT_BRIANNETOD12,
        IMAGE_SEEDCHOOSER_BUTTON2, IMAGE_SEEDCHOOSER_BUTTON2_GLOW, IMAGE_SEEDCHOOSER_BUTTON2_GLOW);
    for (NewLawnButton* aButton : { mCodesButton, mCheatsButton })
    {
        aButton->SetColor(ButtonWidget::COLOR_LABEL, Color(42, 42, 90));
        aButton->SetColor(ButtonWidget::COLOR_LABEL_HILITE, Color(42, 42, 90));
        aButton->mTextOffsetY = 1;
    }
    mCodesButton->SetVisible(!theFromGameSelector);
    mClip = theFromGameSelector; // en pausa los botones Codes / Cheat Codes quedan fuera del rectangulo del dialogo
    mCheatsButton->SetVisible(!theFromGameSelector);
    UpdateSpeedSlider();

    if (mFromGameSelector)
    {
        mRestartButton->SetVisible(false);
        mBackToGameButton->SetLabel(__S("[DIALOG_BUTTON_OK]"));
        if (mApp->HasFinishedAdventure() && !mApp->IsTrialStageLocked())
        {
            mBackToMainButton->SetLabel(__S("[CREDITS]"));
        }
        else
        {
            mBackToMainButton->SetVisible(false);
        }
    }

    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE || 
        mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || 
        mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
    {
        mRestartButton->SetVisible(false);
    }
    if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && !mApp->mBoard->mCutScene->IsSurvivalRepick())
    {
        mRestartButton->SetVisible(false);
    }
    if (!mApp->CanShowAlmanac() || 
        mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO || 
        mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
        mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM || 
        mFromGameSelector)
    {
        mAlmanacButton->SetVisible(false);
    }
    // R36S: el boton Mode (Cursor/Pad, tambien con R3) ocupa el lugar de View Almanac
    // solo mientras el Almanac no esta disponible
    mGamepadButton->SetVisible(!mAlmanacButton->mVisible);
}

//0x45C760、0x45C780
NewOptionsDialog::~NewOptionsDialog()
{
    delete mMusicVolumeSlider;
    delete mSfxVolumeSlider;
    delete mCursorSpeedSlider;
    delete mGamepadButton;
    delete mMouseAccelCheckbox;
    delete mCodesButton;
    delete mCheatsButton;
    delete mAlmanacButton;
    delete mRestartButton;
    delete mBackToMainButton;
    delete mBackToGameButton;
}

//0x45C880
int NewOptionsDialog::GetPreferredHeight(int theWidth)
{
    (void)theWidth;
    return IMAGE_OPTIONS_MENUBACK->mWidth;
}

//0x45C890
void NewOptionsDialog::AddedToManager(Sexy::WidgetManager* theWidgetManager)
{
    Dialog::AddedToManager(theWidgetManager);
    AddWidget(mAlmanacButton);
    AddWidget(mRestartButton);
    AddWidget(mBackToMainButton);
    AddWidget(mMusicVolumeSlider);
    AddWidget(mSfxVolumeSlider);
    AddWidget(mGamepadButton);
    AddWidget(mMouseAccelCheckbox);
    AddWidget(mCodesButton);
    AddWidget(mCheatsButton);
    AddWidget(mCursorSpeedSlider);
    AddWidget(mBackToGameButton);
}

//0x45C930
void NewOptionsDialog::RemovedFromManager(Sexy::WidgetManager* theWidgetManager)
{
    Dialog::RemovedFromManager(theWidgetManager);
    RemoveWidget(mAlmanacButton);
    RemoveWidget(mMusicVolumeSlider);
    RemoveWidget(mSfxVolumeSlider);
    RemoveWidget(mCursorSpeedSlider);
    RemoveWidget(mGamepadButton);
    RemoveWidget(mMouseAccelCheckbox);
    RemoveWidget(mCodesButton);
    RemoveWidget(mCheatsButton);
    RemoveWidget(mBackToMainButton);
    RemoveWidget(mBackToGameButton);
    RemoveWidget(mRestartButton);
}

//0x45C9D0
void NewOptionsDialog::Resize(int theX, int theY, int theWidth, int theHeight)
{
    Dialog::Resize(theX, theY, theWidth, theHeight);
    // R36S: filas Music / Sound FX / Cursor(Grid) / Mouse Accel, y los botones de piedra en 2x2
    mMusicVolumeSlider->Resize(199, 116, 135, 40);
    mSfxVolumeSlider->Resize(199, 143, 135, 40);
    mCursorSpeedSlider->Resize(199, 170, 135, 40);
    mMouseAccelCheckbox->Resize(283, 194, 46, 45);
    // Botones de piedra en las posiciones del juego original: Almanac 241, Restart 284, Main Menu 327.
    // El boton Mode usa la fila de Almanac (241) cuando Almanac no se muestra.
    mAlmanacButton->Resize(107, 241, 209, 46);
    mRestartButton->Resize(107, 284, 209, 46);
    mBackToMainButton->Resize(107, 327, 209, 46);
    mGamepadButton->Resize(107, 241, 209, 46);
    mBackToGameButton->Resize(30, 381, mBackToGameButton->mWidth, mBackToGameButton->mHeight);
    // esquinas de arriba, a los lados de la calavera
    // abajo a la izquierda de la pantalla (fuera de la lapida: el dialogo no recorta, ver mClip)
    mCodesButton->Resize(10 - theX, BOARD_HEIGHT - 100 - theY, mCodesButton->mWidth, mCodesButton->mHeight);
    mCheatsButton->Resize(10 - theX, BOARD_HEIGHT - 70 - theY, mCheatsButton->mWidth, mCheatsButton->mHeight);

    if (mFromGameSelector)
    {
        mMusicVolumeSlider->mY += 5;
        mSfxVolumeSlider->mY += 10;
        mCursorSpeedSlider->mY += 15;
        mMouseAccelCheckbox->mY += 20;
        mGamepadButton->mY += 10; // no pisar el checkbox (bajado 20)
    }
    // jardin zen / arbol: sin Restart, Almanac baja una fila (como el original)
    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
        mAlmanacButton->mY += 43;
}

//0x45CB50
void NewOptionsDialog::Draw(Sexy::Graphics* g)
{
    g->DrawImage(IMAGE_OPTIONS_MENUBACK, 0, 0);

    int aMusicOffset = 0;
    int aSfxOffset = 0;
    int a3DAccelOffset = 0;
    int aFullScreenOffset = 0;
    if (mFromGameSelector)
    {
        aMusicOffset = 5;
        aSfxOffset = 10;
        a3DAccelOffset = 15;
        aFullScreenOffset = 20;
    }
    Sexy::Color aTextColor(107, 109, 145);

    TodDrawString(g, __S("Music"), 186, 140 + aMusicOffset, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
    TodDrawString(g, __S("Sound FX"), 186, 167 + aSfxOffset, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
    TodDrawString(g, Sexy::GetGamepadMode() ? __S("Grid") : __S("Cursor"), 186, 194 + a3DAccelOffset, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
    TodDrawString(g, __S("Mouse Accel"), 274, 216 + aFullScreenOffset, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
}

// R36S: etiqueta del boton de modo
void NewOptionsDialog::UpdateModeButton()
{
    mShownGamepadMode = Sexy::GetGamepadMode();
    mGamepadButton->SetLabel(Sexy::GetGamepadMode() ? __S("Mode: Pad") : __S("Mode: Cursor"));
    MarkDirty();
}

// R36S: si el modo cambio en caliente (cruceta / stick / R2) con el menu abierto, actualizar boton, barra y etiqueta
void NewOptionsDialog::Update()
{
    Dialog::Update();
    if (mShownGamepadMode != Sexy::GetGamepadMode())
    {
        UpdateModeButton();
        UpdateSpeedSlider();
    }
}

// R36S: la barra de sensibilidad muestra la del modo actual (cursor o joystick)
void NewOptionsDialog::UpdateSpeedSlider()
{
    mCursorSpeedSlider->SetValue(Sexy::CursorSpeedToSlider(Sexy::GetGamepadMode() ? Sexy::GetGridSpeed() : Sexy::GetCursorSpeed()));
    MarkDirty();
}

//0x45CF50
void NewOptionsDialog::SliderVal(int theId, double theVal)
{
    switch (theId)
    {
    case NewOptionsDialog::NewOptionsDialog_MusicVolume:
        mApp->SetMusicVolume(theVal);
        mApp->mSoundSystem->RehookupSoundWithMusicVolume();
        break;

    case NewOptionsDialog::NewOptionsDialog_SoundVolume:
        mApp->SetSfxVolume(theVal * 0.65);
        mApp->mSoundSystem->RehookupSoundWithMusicVolume();
        if (!mSfxVolumeSlider->mDragging)
        {
            mApp->PlaySample(SOUND_BUTTONCLICK);
        }
        break;

    case NewOptionsDialog::NewOptionsDialog_CursorSpeed:
        // misma barra, distinta sensibilidad segun el modo: cursor o cuadro del joystick
        if (Sexy::GetGamepadMode())
            Sexy::SetGridSpeed(Sexy::SliderToCursorSpeed(theVal));
        else
            Sexy::SetCursorSpeed(Sexy::SliderToCursorSpeed(theVal));
        break;
    }
}

//0x45CFF0
void NewOptionsDialog::CheckboxChecked(int theId, bool checked)
{
    switch (theId)
    {
    case NewOptionsDialog::NewOptionsDialog_Fullscreen:
        if (!checked && mApp->mForceFullscreen)
        {
            mApp->DoDialog(
                Dialogs::DIALOG_COLORDEPTH_EXP, 
                true, 
                __S("No Windowed Mode"), 
                __S( "Windowed mode is only available if your desktop was running in either\n"
                    "16 bit or 32 bit color mode when you started the game.\n\n"
                    "If you'd like to run in Windowed mode then you need to quit the game and switch your desktop to 16 or 32 bit color mode."), 
                __S("OK"), 
                Dialog::BUTTONS_FOOTER
            );

        }
        break;


    case NewOptionsDialog::NewOptionsDialog_MouseAccel:
        Sexy::SetMouseAccel(checked);
        break;
    }
}

//0x45D290
void NewOptionsDialog::KeyDown(Sexy::KeyCode theKey)
{
    if (mApp->mBoard)
    {
        mApp->mBoard->DoTypingCheck(theKey);
    }

    if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN)
    {
        Dialog::ButtonDepress(Dialog::ID_OK);
    }
    else if (theKey == KeyCode::KEYCODE_ESCAPE)
    {
        Dialog::ButtonDepress(Dialog::ID_CANCEL);
    }
}

//0x45D2F0
void NewOptionsDialog::ButtonPress(int theId)
{
    (void)theId;
    mApp->PlaySample(SOUND_GRAVEBUTTON);
}

//0x45D310
void NewOptionsDialog::ButtonDepress(int theId)
{
    Dialog::ButtonDepress(theId);

    switch (theId)
    {
    case NewOptionsDialog::NewOptionsDialog_Gamepad:
        // R36S: alternar cursor / gamepad; la barra de sensibilidad pasa a la del modo nuevo
        Sexy::SetGamepadMode(!Sexy::GetGamepadMode());
        UpdateModeButton();
        UpdateSpeedSlider();
        break;

    case NewOptionsDialog::NewOptionsDialog_Codes:
        ShowCheatCodesDialog(mApp, false);
        break;
    case NewOptionsDialog::NewOptionsDialog_Cheats:
        ShowCheatCodesDialog(mApp, true, true);
        break;
    case NewOptionsDialog::NewOptionsDialog_Almanac:
    {
        AlmanacDialog* aDialog = mApp->DoAlmanacDialog(SeedType::SEED_NONE, ZombieType::ZOMBIE_INVALID);
        aDialog->WaitForResult(true);
        break;
    }

    case NewOptionsDialog::NewOptionsDialog_MainMenu:
    {
        if (mFromGameSelector)
        {
            mApp->KillNewOptionsDialog();
            mApp->KillGameSelector();
            mApp->ShowAwardScreen(AwardType::AWARD_CREDITS_ZOMBIENOTE, false);
        }
        else if (mApp->mBoard && mApp->mBoard->NeedSaveGame())
        {
            mApp->DoConfirmBackToMain();
        }
        else if (mApp->mBoard && mApp->mBoard->mCutScene && mApp->mBoard->mCutScene->IsSurvivalRepick())
        {
            mApp->DoConfirmBackToMain();
        }
        else
        {
            mApp->mBoardResult = BoardResult::BOARDRESULT_QUIT;
            mApp->DoBackToMain();
        }
        break;
    }

    case NewOptionsDialog::NewOptionsDialog_Restart:
    {
        if (mApp->mBoard)
        {
            SexyString aDialogTitle;
            SexyString aDialogMessage;
            if (mApp->IsPuzzleMode())
            {
                aDialogTitle = __S("[RESTART_PUZZLE_HEADER]");
                aDialogMessage = __S("[RESTART_PUZZLE_BODY]");
            }
            else if (mApp->IsChallengeMode())
            {
                aDialogTitle = __S("[RESTART_CHALLENGE_HEADER]");
                aDialogMessage = __S("[RESTART_CHALLENGE_BODY]");
            }
            else if (mApp->IsSurvivalMode())
            {
                aDialogTitle = __S("[RESTART_SURVIVAL_HEADER]");
                aDialogMessage = __S("[RESTART_SURVIVAL_BODY]");
            }
            else
            {
                aDialogTitle = __S("[RESTART_LEVEL_HEADER]");
                aDialogMessage = __S("[RESTART_LEVEL_BODY]");
            }

            LawnDialog* aDialog = (LawnDialog*)mApp->DoDialog(Dialogs::DIALOG_CONFIRM_RESTART, true, aDialogTitle, aDialogMessage, __S(""), Dialog::BUTTONS_YES_NO);
            aDialog->mLawnYesButton->mLabel = TodStringTranslate(__S("[RESTART_LEVEL_BUTTON]"));
            aDialog->mLawnNoButton->mLabel = TodStringTranslate(__S("[DIALOG_BUTTON_CANCEL]"));
            
            if (aDialog->WaitForResult(true) == Dialog::ID_YES)
            {
                mApp->mMusic->StopAllMusic();
                mApp->mSoundSystem->CancelPausedFoley();
                mApp->KillNewOptionsDialog();
                mApp->mBoardResult = BoardResult::BOARDRESULT_RESTART;
                mApp->mSawYeti = mApp->mBoard->mKilledYeti;
                mApp->PreNewGame(mApp->mGameMode, false);
            }
        }
        break;
    }

    case NewOptionsDialog::NewOptionsDialog_Update:
        mApp->CheckForUpdates();
        break;
    }
}
