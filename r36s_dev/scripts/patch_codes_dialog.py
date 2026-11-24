"""CheatCodesDialog -> dos dialogos: Codes (Mustache...) y Cheat Codes (Unlimited Sun...).
Ejecutar una vez desde la raiz del proyecto (despues de patch_gamecheats.py)."""
p = 'Lawn/Widget/NewOptionsDialog.cpp'
s = open(p, encoding='utf-8', errors='surrogateescape').read()


def rep(a, b):
    global s
    assert s.count(a) == 1, a
    s = s.replace(a, b)


# cabecera de la clase hasta el inicio del for de Resize
a0 = s.index('// R36S: los codigos de truco del PC se tipean')
a1 = s.index('\t\tfor (int i = 0; i < NUM_CHEATS; i++)\n\t\t{\n\t\t\tint aX, aY;\n\t\t\tCellPos(i, aX, aY);\n\t\t\tmCheckboxes[i]->Resize')
s = s[:a0] + r'''// R36S: dos dialogos con casillas, abiertos desde la pantalla Help del menu:
// - "Codes": los codigos del PC que se tipean en el menu principal (GameSelector::KeyDown); la consola
//   no tiene teclado. Mismo efecto y mismas condiciones (pinata/dance/daisies requieren progreso).
// - "Cheat Codes": trucos de partida (Unlimited Sun, Instant Recharge, Free Planting, Invincible Plants).
// Todo dura la sesion (se apaga al cerrar el juego), igual que los codigos originales.
class CheatCodesDialog : public LawnDialog, public Sexy::CheckboxListener
{
public:
	enum { CHEAT_MUSTACHE, CHEAT_TRICKEDOUT, CHEAT_FUTURE, CHEAT_PINATA, CHEAT_DANCE, CHEAT_DAISIES, CHEAT_SUKHBIR,
		NUM_CODES,
		CHEAT_UNLIMITED_SUN = NUM_CODES, CHEAT_INSTANT_RECHARGE, CHEAT_FREE_PLANTING, CHEAT_INVINCIBLE_PLANTS,
		NUM_CHEATS };
	Sexy::Checkbox*			mCheckboxes[NUM_CHEATS] = {};
	bool					mGameCheats;	// true = "Cheat Codes" (trucos de partida), false = "Codes"
	int						mFirst, mLast;	// rango de casillas que muestra este dialogo

	CheatCodesDialog(LawnApp* theApp, bool theGameCheats) : LawnDialog(theApp, Dialogs::DIALOG_CHEAT_CODES, true,
		theGameCheats ? __S("Cheat Codes") : __S("Codes"), __S(""), __S("[DIALOG_BUTTON_OK]"), Dialog::BUTTONS_FOOTER)
	{
		mGameCheats = theGameCheats;
		mFirst = theGameCheats ? NUM_CODES : 0;
		mLast = theGameCheats ? NUM_CHEATS : NUM_CODES;
		mVerticalCenterText = false;
		for (int i = mFirst; i < mLast; i++)
			mCheckboxes[i] = MakeNewCheckbox(i, this, IsOn(i));
		CalcSize(260, 170); // alto extra para 4 filas de casillas
	}
	~CheatCodesDialog()
	{
		for (int i = mFirst; i < mLast; i++)
			delete mCheckboxes[i];
	}
	static const SexyChar* Name(int i)
	{
		static const SexyChar* aNames[NUM_CHEATS] = { __S("Mustache"), __S("Trickedout"), __S("Future"), __S("Pinata"), __S("Dance"), __S("Daisies"), __S("Sukhbir"),
			__S("Unlimited Sun"), __S("Instant Recharge"), __S("Free Planting"), __S("Invincible Plants") };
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
		default:						return gCheatInvinciblePlants;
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
	// Codes: 2 columnas x 4 filas. Cheat Codes: 1 columna x 4 filas (nombres largos).
	// Etiqueta a la izquierda, casilla a la derecha; filas ancladas abajo, sobre el boton OK.
	void CellPos(int i, int& theLabelRight, int& theY)
	{
		int aIdx = i - mFirst;
		int aCol = aIdx / 4, aRow = aIdx % 4;
		int aHalf = GetWidth() / 2;
		theLabelRight = mGameCheats ? GetLeft() + aHalf + 70 : GetLeft() + aCol * aHalf + aHalf - 50;
		theY = mHeight - 140 - (3 - aRow) * 36;
	}
	virtual void Resize(int theX, int theY, int theWidth, int theHeight)
	{
		LawnDialog::Resize(theX, theY, theWidth, theHeight);
''' + s[a1:]
rep('\t\tfor (int i = 0; i < NUM_CHEATS; i++)\n\t\t{\n\t\t\tint aX, aY;\n\t\t\tCellPos(i, aX, aY);\n\t\t\tmCheckboxes[i]->Resize',
    '\t\tfor (int i = mFirst; i < mLast; i++)\n\t\t{\n\t\t\tint aX, aY;\n\t\t\tCellPos(i, aX, aY);\n\t\t\tmCheckboxes[i]->Resize')
rep('\t\tLawnDialog::Draw(g);\n\t\tfor (int i = 0; i < NUM_CHEATS; i++)', '\t\tLawnDialog::Draw(g);\n\t\tfor (int i = mFirst; i < mLast; i++)')
rep('''		case CHEAT_SUKHBIR:		mApp->mSukhbirMode = checked;		mApp->PlaySample(Sexy::SOUND_SUKHBIR);				break;
''', '''		case CHEAT_SUKHBIR:		mApp->mSukhbirMode = checked;		mApp->PlaySample(Sexy::SOUND_SUKHBIR);				break;
		case CHEAT_UNLIMITED_SUN:		gCheatUnlimitedSun = checked;		mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_INSTANT_RECHARGE:	gCheatInstantRecharge = checked;	mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_FREE_PLANTING:		mApp->mEasyPlantingCheat = checked;	mApp->PlaySample(Sexy::SOUND_TAP);	break;
		case CHEAT_INVINCIBLE_PLANTS:	gCheatInvinciblePlants = checked;	mApp->PlaySample(Sexy::SOUND_TAP);	break;
''')
rep('''// R36S: abre el dialogo de codigos (boton "Cheat Codes" de la pantalla Help del menu)
void ShowCheatCodesDialog(LawnApp* theApp)
{
	CheatCodesDialog* aDialog = new CheatCodesDialog(theApp);''', '''// R36S: abre "Codes" o "Cheat Codes" (botones de la pantalla Help del menu)
void ShowCheatCodesDialog(LawnApp* theApp, bool theGameCheats)
{
	CheatCodesDialog* aDialog = new CheatCodesDialog(theApp, theGameCheats);''')
open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

p = 'Lawn/Widget/NewOptionsDialog.h'
s = open(p, encoding='utf-8').read()
a = 'void ShowCheatCodesDialog(LawnApp* theApp);'
assert a in s
s = s.replace(a, 'void ShowCheatCodesDialog(LawnApp* theApp, bool theGameCheats); // false = Codes, true = Cheat Codes')
open(p, 'w', encoding='utf-8').write(s)
print('ok')
