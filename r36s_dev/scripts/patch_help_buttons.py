"""Help: boton "Codes" (arriba a la izquierda) y "Cheat Codes" debajo. Ejecutar una vez desde la raiz."""
def edit(p, pairs):
    s = open(p, encoding='utf-8', errors='surrogateescape').read()
    for a, b in pairs:
        assert s.count(a) == 1, (p, a)
        s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

edit('Lawn/Widget/AwardScreen.h', [
 ("\tGameButton*\t\t\t\t\t\t\tmContinueButton;",
  "\tGameButton*\t\t\t\t\t\t\tmContinueButton;\n\tGameButton*\t\t\t\t\t\t\tmCheatsButton;			// R36S: \"Cheat Codes\" en Help (debajo de \"Codes\")"),
])
edit('Lawn/Widget/AwardScreen.cpp', [
 ('''		// R36S: el boton chico de arriba abre los codigos de truco (arriba a la izquierda)
		mMenuButton->SetLabel(__S("Cheat Codes"));
		mMenuButton->Resize(12, 16, 111, 26);
''', '''		// R36S: el boton chico de arriba abre "Codes" (arriba a la izquierda) y otro igual debajo "Cheat Codes"
		mMenuButton->SetLabel(__S("Codes"));
		mMenuButton->Resize(12, 16, 111, 26);
		mCheatsButton = new GameButton(AwardScreen::AwardScreen_Menu);
		mCheatsButton->SetLabel(__S("Cheat Codes"));
		mCheatsButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2;
		mCheatsButton->mOverImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW;
		mCheatsButton->mDownImage = nullptr;
		mCheatsButton->SetFont(Sexy::FONT_BRIANNETOD12);
		mCheatsButton->mColors[ButtonWidget::COLOR_LABEL] = Color(42, 42, 90);
		mCheatsButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(42, 42, 90);
		mCheatsButton->mParentWidget = this;
		mCheatsButton->Resize(12, 46, 111, 26);
		mCheatsButton->mTextOffsetY = 1;
'''),
 ("	mMenuButton = new GameButton(AwardScreen::AwardScreen_Menu);\n",
  "	mCheatsButton = nullptr;\n	mMenuButton = new GameButton(AwardScreen::AwardScreen_Menu);\n"),
 ("	if (mMenuButton) delete mMenuButton;\n", "	if (mMenuButton) delete mMenuButton;\n	delete mCheatsButton;\n"),
 ("	mMenuButton->Draw(g);\n", "	mMenuButton->Draw(g);\n	if (mCheatsButton) mCheatsButton->Draw(g);\n"),
 ("	mMenuButton->Update();\n	mContinueButton->Update(); // @Patoke: add call\n	mApp->SetCursor(mStartButton->IsMouseOver() || mMenuButton->IsMouseOver() ? CURSOR_HAND : CURSOR_POINTER);",
  "	mMenuButton->Update();\n	if (mCheatsButton) mCheatsButton->Update();\n	mContinueButton->Update(); // @Patoke: add call\n	mApp->SetCursor(mStartButton->IsMouseOver() || mMenuButton->IsMouseOver() || (mCheatsButton && mCheatsButton->IsMouseOver()) ? CURSOR_HAND : CURSOR_POINTER);"),
 ("		mMenuButton->Update();\n		mContinueButton->Update();\n		if (mStartButton->IsMouseOver() || mMenuButton->IsMouseOver())",
  "		mMenuButton->Update();\n		mContinueButton->Update();\n		if (mCheatsButton) mCheatsButton->Update();\n		if (mStartButton->IsMouseOver() || mMenuButton->IsMouseOver() || (mCheatsButton && mCheatsButton->IsMouseOver()))"),
 ("		if (mMenuButton->IsMouseOver() && mAwardType == AWARD_HELP_ZOMBIENOTE)\n			ShowCheatCodesDialog(mApp);\n",
  "		if (mCheatsButton && mCheatsButton->IsMouseOver())\n			ShowCheatCodesDialog(mApp, true);\n		else if (mMenuButton->IsMouseOver() && mAwardType == AWARD_HELP_ZOMBIENOTE)\n			ShowCheatCodesDialog(mApp, false);\n"),
])
print('ok')
