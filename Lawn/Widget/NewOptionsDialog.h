#ifndef __NEWOPTIONSDIALOG_H__
#define __NEWOPTIONSDIALOG_H__

#include "widget/Dialog.h"
#include "widget/SliderListener.h"
#include "widget/CheckboxListener.h"

class LawnApp;
class LawnStoneButton;
class NewLawnButton;
namespace Sexy
{
	class Slider;
	class Checkbox;
};

class NewOptionsDialog : public Sexy::Dialog, public Sexy::SliderListener, public Sexy::CheckboxListener
{
protected:
	enum
	{
		NewOptionsDialog_Almanac,
		NewOptionsDialog_MainMenu,
		NewOptionsDialog_Restart,
		NewOptionsDialog_Update,
		NewOptionsDialog_MusicVolume,
		NewOptionsDialog_SoundVolume,
		NewOptionsDialog_Fullscreen,
		NewOptionsDialog_HardwareAcceleration,
		NewOptionsDialog_CursorSpeed, // R36S: reemplaza a Full Screen
		NewOptionsDialog_Gamepad,     // R36S: reemplaza a 3D Acceleration
		NewOptionsDialog_MouseAccel,
		NewOptionsDialog_Codes,       // R36S: menu de pausa
		NewOptionsDialog_Cheats,
	};

public:
	LawnApp*				mApp;								//+0x158
	Sexy::Slider*			mMusicVolumeSlider;					//+0x15C
	Sexy::Slider*			mSfxVolumeSlider;					//+0x160
	Sexy::Slider*			mCursorSpeedSlider;					// R36S: velocidad del cursor (antes mFullscreenCheckbox)
	LawnStoneButton*		mGamepadButton;						// R36S: alterna modo cursor / gamepad (antes 3D Acceleration)
	Sexy::Checkbox*			mMouseAccelCheckbox;				// R36S: aceleracion del cursor con el D-pad
	NewLawnButton*			mCodesButton;						// R36S: "Codes" (esquina superior izquierda, solo en pausa)
	NewLawnButton*			mCheatsButton;						// R36S: "Cheat Codes" (esquina superior derecha, solo en pausa)
	LawnStoneButton*		mAlmanacButton;						//+0x16C
	LawnStoneButton*		mBackToMainButton;					//+0x170
	LawnStoneButton*		mRestartButton;						//+0x174
	NewLawnButton*			mBackToGameButton;					//+0x178
	bool					mFromGameSelector;					//+0x17C
	bool					mShownGamepadMode;					// R36S: modo que muestran el boton y la barra

public:
	NewOptionsDialog(LawnApp* theApp, bool theFromGameSelector);
	~NewOptionsDialog();

	int						GetPreferredHeight(int theWidth);
	void					AddedToManager(Sexy::WidgetManager* theWidgetManager);
	void					RemovedFromManager(Sexy::WidgetManager* theWidgetManager);
	void					Resize(int theX, int theY, int theWidth, int theHeight);
	void					Draw(Sexy::Graphics* g);
	void					SliderVal(int theId, double theVal);
	void					CheckboxChecked(int theId, bool checked);
	void					UpdateSpeedSlider();
	void					UpdateModeButton();
	virtual void			Update();						// R36S: refleja el cambio de modo en caliente
	void					ButtonPress(int theId);
	void					ButtonDepress(int theId);
	void					KeyDown(Sexy::KeyCode theKey);
};

// R36S: dialogo de codigos de truco (Mustache, Sukhbir...); se abre desde Help del menu
// theInGame: desde el menu de pausa (Cheat Codes sin Free Shop)
void ShowCheatCodesDialog(LawnApp* theApp, bool theGameCheats, bool theInGame = false); // false = Codes, true = Cheat Codes

#endif
