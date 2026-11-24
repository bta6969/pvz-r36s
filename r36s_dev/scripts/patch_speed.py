"""Boton de velocidad (x1/x2/x3) al lado de Menu, como PvZ2. Ejecutar una vez desde la raiz."""
def edit(p, pairs):
    s = open(p, encoding='utf-8', errors='surrogateescape').read()
    for a, b in pairs:
        assert s.count(a) == 1, (p, a)
        s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

edit('Lawn/Board.h', [(
"\tGameButton*\t\t\t\t\t\tmStoreButton;",
"\tGameButton*\t\t\t\t\t\tmStoreButton;\n\tGameButton*\t\t\t\t\t\tmSpeedButton;\t\t\t\t\t\t\t\t\t\t\t// R36S: velocidad x1/x2/x3 (al lado de Menu, como PvZ2)")])

edit('Lawn/Board.cpp', [
("	mStoreButton = nullptr;\n	mIgnoreMouseUp = false;\n",
 "	mStoreButton = nullptr;\n	mSpeedButton = nullptr;\n	mIgnoreMouseUp = false;\n"),
("		mMenuButton->SetLabel(__S(\"[MENU_BUTTON]\"));\n		mMenuButton->Resize(681, -10, 117, 46);\n",
 "		mMenuButton->SetLabel(__S(\"[MENU_BUTTON]\"));\n		mMenuButton->Resize(681, -10, 117, 46);\n\n"
 "		// R36S: boton de velocidad a la izquierda de Menu; la velocidad se mantiene entre niveles\n"
 "		mSpeedButton = new GameButton(2);\n"
 "		mSpeedButton->mDrawStoneButton = true;\n"
 "		mSpeedButton->Resize(606, -10, 77, 46);\n"
 "		mSpeedButton->SetLabel(StrFormat(\"x%d\", gGameSpeed));\n"),
("	if (mStoreButton)\n	{\n		delete mStoreButton;\n	}\n	mZombies.DataArrayDispose();",
 "	if (mStoreButton)\n	{\n		delete mStoreButton;\n	}\n	delete mSpeedButton;\n	mZombies.DataArrayDispose();"),
("	if (mStoreButton)\n	{\n		mStoreButton->mDisabled = aDisabled;\n		mStoreButton->Update();\n	}\n",
 "	if (mStoreButton)\n	{\n		mStoreButton->mDisabled = aDisabled;\n		mStoreButton->Update();\n	}\n"
 "	if (mSpeedButton)\n	{\n		mSpeedButton->mDisabled = aDisabled || !SpeedButtonVisible();\n		mSpeedButton->Update();\n	}\n"),
("	else if (mStoreButton && mStoreButton->IsMouseOver() && CanInteractWithBoardButtons())\n	{\n		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_STORE_BUTTON;\n		return true;\n	}\n",
 "	else if (mStoreButton && mStoreButton->IsMouseOver() && CanInteractWithBoardButtons())\n	{\n		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_STORE_BUTTON;\n		return true;\n	}\n"
 "	else if (mSpeedButton && SpeedButtonVisible() && mSpeedButton->IsMouseOver() && CanInteractWithBoardButtons())\n	{\n		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_MENU_BUTTON;\n		return true;\n	}\n"),
("	if (mMenuButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0)\n	{\n		mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);\n	}\n",
 "	if (mMenuButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0)\n	{\n		mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);\n	}\n"
 "	else if (mSpeedButton && SpeedButtonVisible() && mSpeedButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0)\n	{\n		mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);\n	}\n"),
("		else if(mStoreButton && mStoreButton->IsMouseOver())\n",
 "		else if (mSpeedButton && SpeedButtonVisible() && mSpeedButton->IsMouseOver())\n		{\n"
 "			// x1 -> x2 -> x3 -> x1\n"
 "			gGameSpeed = gGameSpeed >= 3 ? 1 : gGameSpeed + 1;\n"
 "			mSpeedButton->SetLabel(StrFormat(\"x%d\", gGameSpeed));\n"
 "			mSpeedButton->mIsOver = false;\n			mSpeedButton->mIsDown = false;\n"
 "			mApp->PlaySample(Sexy::SOUND_TAP);\n		}\n"
 "		else if(mStoreButton && mStoreButton->IsMouseOver())\n"),
("	mMenuButton->Draw(g);\n	g->SetColorizeImages(false);\n",
 "	mMenuButton->Draw(g);\n	g->SetColorizeImages(false);\n	if (mSpeedButton && SpeedButtonVisible())\n		mSpeedButton->Draw(g);\n"),
("//0x408670", "// R36S: velocidad del juego (1-3). LawnApp::UpdateFrames hace gGameSpeed updates por cuadro\n"
 "// mientras se juega. Global para que se mantenga entre niveles.\nint gGameSpeed = 1;\n\n"
 "// R36S: el boton de velocidad se ve solo jugando y cuando el boton Menu tambien se ve\n"
 "bool Board::SpeedButtonVisible()\n{\n	return !mMenuButton->mBtnNoDraw && mApp->mGameScene == GameScenes::SCENE_PLAYING;\n}\n\n//0x408670"),
])

edit('Lawn/Board.h', [("\tvirtual void\t\t\t\t\tButtonDepress\t(int){}",
 "\tvirtual void\t\t\t\t\tButtonDepress\t(int){}\n\tbool\t\t\t\t\t\t\tSpeedButtonVisible();")])

s = open('Lawn/Board.h', encoding='utf-8', errors='surrogateescape').read()
s = s.replace("class Board : public Widget, public ButtonListener", "extern int gGameSpeed; // R36S: velocidad x1/x2/x3 (Board.cpp)\n\nclass Board : public Widget, public ButtonListener", 1)
open('Lawn/Board.h', 'w', encoding='utf-8', errors='surrogateescape').write(s)

edit('LawnApp.cpp', [("	else if (gFastMo)\n	{\n		aUpdateCount = 20;\n	}\n",
 "	else if (gFastMo)\n	{\n		aUpdateCount = 20;\n	}\n"
 "	// R36S: boton de velocidad del tablero (x2/x3): mas updates por cuadro solo mientras se juega\n"
 "	else if (gGameSpeed > 1 && mBoard && mGameScene == GameScenes::SCENE_PLAYING && !mBoard->mPaused && GetDialogCount() == 0)\n"
 "	{\n		aUpdateCount = gGameSpeed;\n	}\n")])
print('ok')
