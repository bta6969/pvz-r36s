"""Agrega el dialogo Cheat Codes (Options del menu). Ejecutar una vez desde la raiz del proyecto."""
p = 'ConstEnums.h'; s = open(p, encoding='utf-8', errors='surrogateescape').read()
a = "    DIALOG_PURCHASE_PACKET_SLOT,                // 50：升级卡槽的格子数量\n    NUM_DIALOGS"
assert a in s
s = s.replace(a, "    DIALOG_PURCHASE_PACKET_SLOT,                // 50：升级卡槽的格子数量\n    DIALOG_CHEAT_CODES,                         // R36S: codigos (mustache, sukhbir...) desde Options del menu\n    NUM_DIALOGS", 1)
open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

p = 'Lawn/Widget/NewOptionsDialog.h'; s = open(p, encoding='utf-8').read()
s = s.replace("\t\tNewOptionsDialog_MouseAccel,\n", "\t\tNewOptionsDialog_MouseAccel,\n\t\tNewOptionsDialog_Cheats,      // R36S: codigos de truco (solo desde el menu)\n")
s = s.replace("\tLawnStoneButton*\t\tmAlmanacButton;", "\tLawnStoneButton*\t\tmCheatsButton;\t\t\t\t\t\t// R36S: abre CheatCodesDialog (solo desde el menu)\n\tLawnStoneButton*\t\tmAlmanacButton;")
assert 'mCheatsButton' in s and 'NewOptionsDialog_Cheats' in s
open(p, 'w', encoding='utf-8').write(s)

p = 'Lawn/Widget/NewOptionsDialog.cpp'; s = open(p, encoding='utf-8', errors='surrogateescape').read()
def rep(a, b):
    global s
    assert a in s, a
    s = s.replace(a, b, 1)

DIALOG = r'''#include "../../Sexy.TodLib/TodStringFile.h"
#include "LawnDialog.h"
#include "AchievementsScreen.h"
#include "../System/PlayerInfo.h"

// R36S: los codigos de truco del PC se tipean con teclado en el menu principal
// (GameSelector::KeyDown). La consola no tiene teclado: este dialogo los activa con casillas.
// Mismo efecto y mismas condiciones (pinata/dance/daisies requieren progreso).
class CheatCodesDialog : public LawnDialog, public Sexy::CheckboxListener
{
public:
	enum { CHEAT_MUSTACHE, CHEAT_TRICKEDOUT, CHEAT_FUTURE, CHEAT_PINATA, CHEAT_DANCE, CHEAT_DAISIES, CHEAT_SUKHBIR, NUM_CHEATS };
	Sexy::Checkbox*			mCheckboxes[NUM_CHEATS];

	CheatCodesDialog(LawnApp* theApp) : LawnDialog(theApp, Dialogs::DIALOG_CHEAT_CODES, true, __S("Cheat Codes"), __S(""), __S("[DIALOG_BUTTON_OK]"), Dialog::BUTTONS_FOOTER)
	{
		mVerticalCenterText = false;
		for (int i = 0; i < NUM_CHEATS; i++)
			mCheckboxes[i] = MakeNewCheckbox(i, this, IsOn(i));
		CalcSize(260, 0);
	}
	~CheatCodesDialog()
	{
		for (int i = 0; i < NUM_CHEATS; i++)
			delete mCheckboxes[i];
	}
	static const SexyChar* Name(int i)
	{
		static const SexyChar* aNames[NUM_CHEATS] = { __S("Mustache"), __S("Trickedout"), __S("Future"), __S("Pinata"), __S("Dance"), __S("Daisies"), __S("Sukhbir") };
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
		default:				return mApp->mSukhbirMode;
		}
	}
	virtual int GetPreferredHeight(int theWidth) { return LawnDialog::GetPreferredHeight(theWidth) + 150; }
	virtual void AddedToManager(WidgetManager* theWidgetManager)
	{
		LawnDialog::AddedToManager(theWidgetManager);
		for (int i = 0; i < NUM_CHEATS; i++)
			AddWidget(mCheckboxes[i]);
	}
	virtual void RemovedFromManager(WidgetManager* theWidgetManager)
	{
		LawnDialog::RemovedFromManager(theWidgetManager);
		for (int i = 0; i < NUM_CHEATS; i++)
			RemoveWidget(mCheckboxes[i]);
	}
	// 2 columnas x 4 filas: etiqueta a la izquierda, casilla a la derecha
	void CellPos(int i, int& theLabelRight, int& theY)
	{
		int aCol = i / 4, aRow = i % 4;
		int aHalf = GetWidth() / 2;
		theLabelRight = GetLeft() + aCol * aHalf + aHalf - 50;
		theY = GetTop() - 30 + aRow * 38;
	}
	virtual void Resize(int theX, int theY, int theWidth, int theHeight)
	{
		LawnDialog::Resize(theX, theY, theWidth, theHeight);
		for (int i = 0; i < NUM_CHEATS; i++)
		{
			int aX, aY;
			CellPos(i, aX, aY);
			mCheckboxes[i]->Resize(aX + 4, aY - 6, IMAGE_OPTIONS_CHECKBOX0->mWidth, IMAGE_OPTIONS_CHECKBOX0->mHeight);
		}
	}
	virtual void Draw(Graphics* g)
	{
		LawnDialog::Draw(g);
		for (int i = 0; i < NUM_CHEATS; i++)
		{
			int aX, aY;
			CellPos(i, aX, aY);
			Color aColor = CanUse(i) ? Color(107, 109, 145) : Color(70, 70, 80);
			TodDrawString(g, Name(i), aX, aY + 24, FONT_DWARVENTODCRAFT18, aColor, DrawStringJustification::DS_ALIGN_RIGHT);
		}
	}
	virtual void CheckboxChecked(int theId, bool checked)
	{
		if (!CanUse(theId))
		{
			mCheckboxes[theId]->mChecked = false;
			mApp->PlaySample(Sexy::SOUND_BUZZER);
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
		}
	}
};
'''
rep('#include "../../Sexy.TodLib/TodStringFile.h"\n', DIALOG)
rep('''    mBackToMainButton = MakeButton(NewOptionsDialog::NewOptionsDialog_MainMenu, this, __S("[MAIN_MENU_BUTTON]"));
''', '''    mBackToMainButton = MakeButton(NewOptionsDialog::NewOptionsDialog_MainMenu, this, __S("[MAIN_MENU_BUTTON]"));
    mCheatsButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Cheats, this, __S("Cheat Codes"));
    mCheatsButton->SetVisible(theFromGameSelector);
''')
rep('    delete mAlmanacButton;\n', '    delete mAlmanacButton;\n    delete mCheatsButton;\n')
rep('    AddWidget(mAlmanacButton);\n', '    AddWidget(mAlmanacButton);\n    AddWidget(mCheatsButton);\n')
rep('    RemoveWidget(mAlmanacButton);\n', '    RemoveWidget(mAlmanacButton);\n    RemoveWidget(mCheatsButton);\n')
rep('    mBackToMainButton->Resize(aFullX, 327, aFullW, 46);\n',
    '    mBackToMainButton->Resize(aFullX, 327, aFullW, 46);\n    mCheatsButton->Resize(aFullX, 284, aFullW, 46); // solo en el menu, donde Restart/Almanac no estan\n')
rep('{ mGamepadButton, mAlmanacButton, mRestartButton, mBackToMainButton };',
    '{ mGamepadButton, mAlmanacButton, mRestartButton, mBackToMainButton, mCheatsButton };')
rep('''    case NewOptionsDialog::NewOptionsDialog_Almanac:
    {''', '''    case NewOptionsDialog::NewOptionsDialog_Cheats:
    {
        CheatCodesDialog* aDialog = new CheatCodesDialog(mApp);
        mApp->CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
        mApp->AddDialog(Dialogs::DIALOG_CHEAT_CODES, aDialog);
        aDialog->WaitForResult(true);
        break;
    }

    case NewOptionsDialog::NewOptionsDialog_Almanac:
    {''')
open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)
print('ok')
