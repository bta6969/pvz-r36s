"""Mas Cheat Codes (One-Hit Kills, Auto Collect, Free Shop) y botones Codes / Cheat Codes en el menu de pausa.
Ejecutar una vez desde la raiz del proyecto (despues de patch_codes_dialog.py y patch_help_buttons.py)."""
def edit(p, pairs):
    s = open(p, encoding='utf-8', errors='surrogateescape').read()
    for a, b in pairs:
        assert s.count(a) == 1, (p, a)
        s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

edit('Lawn/Board.h', [
 ("extern bool gCheatUnlimitedSun, gCheatInstantRecharge, gCheatInvinciblePlants; // R36S: Cheat Codes (Board.cpp)",
  "extern bool gCheatUnlimitedSun, gCheatInstantRecharge, gCheatInvinciblePlants; // R36S: Cheat Codes (Board.cpp)\n"
  "extern bool gCheatOneHitKills, gCheatAutoCollect, gCheatFreeShop;"),
])
edit('Lawn/Board.cpp', [
 ("bool gCheatUnlimitedSun = false, gCheatInstantRecharge = false, gCheatInvinciblePlants = false;",
  "bool gCheatUnlimitedSun = false, gCheatInstantRecharge = false, gCheatInvinciblePlants = false;\n"
  "bool gCheatOneHitKills = false, gCheatAutoCollect = false, gCheatFreeShop = false;"),
])
# One-Hit Kills: cualquier dano mata (no en I, Zombie; no a los zombies hipnotizados)
edit('Lawn/Zombie.cpp', [
 ("    int aDamageRemaining = theDamage;\n\n    if (IsFlying())",
  "    // R36S: Cheat Codes \"One-Hit Kills\"\n"
  "    if (gCheatOneHitKills && theDamage > 0 && !mMindControlled && !mApp->IsIZombieLevel())\n"
  "        theDamage = 1000000;\n"
  "    int aDamageRemaining = theDamage;\n\n    if (IsFlying())"),
])
# Auto Collect: sol y monedas se juntan solos
edit('Lawn/Coin.cpp', [
 ("    if (mFadeCount != 0)\n    {\n        UpdateFade();\n    }\n    else if (!mIsBeingCollected)\n    {\n        UpdateFall();\n    }",
  "    // R36S: Cheat Codes \"Auto Collect\" (sol y monedas, apenas aparecen)\n"
  "    if (gCheatAutoCollect && mBoard && !mBoard->mPaused && mApp->mGameScene == GameScenes::SCENE_PLAYING &&\n"
  "        mFadeCount == 0 && !mIsBeingCollected && !mDead && (IsSun() || IsMoney()) && mCoinAge > 20)\n"
  "    {\n        PlayCollectSound();\n        Collect();\n    }\n\n"
  "    if (mFadeCount != 0)\n    {\n        UpdateFade();\n    }\n    else if (!mIsBeingCollected)\n    {\n        UpdateFall();\n    }"),
])
# Free Shop: todo cuesta $0 en la tienda de Crazy Dave
edit('Lawn/Widget/StoreScreen.cpp', [
 ("int StoreScreen::GetItemCost(StoreItem theStoreItem)\n{\n",
  "int StoreScreen::GetItemCost(StoreItem theStoreItem)\n{\n    if (gCheatFreeShop) return 0; // R36S: Cheat Codes \"Free Shop\"\n"),
])

p = 'Lawn/Widget/NewOptionsDialog.cpp'
edit(p, [
 ("// - \"Cheat Codes\": trucos de partida (Unlimited Sun, Instant Recharge, Free Planting, Invincible Plants).",
  "// - \"Cheat Codes\": trucos de partida (Unlimited Sun, Instant Recharge, Free Planting, Invincible Plants,\n"
  "//   One-Hit Kills, Auto Collect, Free Shop).\n"
  "// Tambien se abren desde el menu de pausa (botones en las esquinas de arriba)."),
 ("CHEAT_FREE_PLANTING, CHEAT_INVINCIBLE_PLANTS,\n\t\tNUM_CHEATS };",
  "CHEAT_FREE_PLANTING, CHEAT_INVINCIBLE_PLANTS,\n\t\tCHEAT_ONE_HIT_KILLS, CHEAT_AUTO_COLLECT, CHEAT_FREE_SHOP,\n\t\tNUM_CHEATS };"),
 ("\t\tCalcSize(260, 170); // alto extra para 4 filas de casillas",
  "\t\tCalcSize(260, 170 + (NumRows() - 4) * 36); // alto extra para las filas de casillas"),
 ("__S(\"Free Planting\"), __S(\"Invincible Plants\") };",
  "__S(\"Free Planting\"), __S(\"Invincible Plants\"),\n\t\t\t__S(\"One-Hit Kills\"), __S(\"Auto Collect\"), __S(\"Free Shop\") };"),
 ("\t\tdefault:\t\t\t\t\t\treturn gCheatInvinciblePlants;",
  "\t\tcase CHEAT_INVINCIBLE_PLANTS:\treturn gCheatInvinciblePlants;\n"
  "\t\tcase CHEAT_ONE_HIT_KILLS:\t\treturn gCheatOneHitKills;\n"
  "\t\tcase CHEAT_AUTO_COLLECT:\t\treturn gCheatAutoCollect;\n"
  "\t\tdefault:\t\t\t\t\t\treturn gCheatFreeShop;"),
 ("\t// Codes: 2 columnas x 4 filas. Cheat Codes: 1 columna x 4 filas (nombres largos).",
  "\t// Codes: 2 columnas x 4 filas. Cheat Codes: 1 columna, una fila por truco (nombres largos).\n"
  "\tint NumRows() { return mGameCheats ? mLast - mFirst : 4; }"),
 ("\t\tint aCol = aIdx / 4, aRow = aIdx % 4;",
  "\t\tint aCol = aIdx / NumRows(), aRow = aIdx % NumRows();"),
 ("\t\ttheY = mHeight - 140 - (3 - aRow) * 36;",
  "\t\ttheY = mHeight - 140 - (NumRows() - 1 - aRow) * 36;"),
 ("\t\tcase CHEAT_INVINCIBLE_PLANTS:\tgCheatInvinciblePlants = checked;\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n",
  "\t\tcase CHEAT_INVINCIBLE_PLANTS:\tgCheatInvinciblePlants = checked;\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_ONE_HIT_KILLS:\t\tgCheatOneHitKills = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_AUTO_COLLECT:\t\tgCheatAutoCollect = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_FREE_SHOP:\t\t\tgCheatFreeShop = checked;\t\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"),
 # botones del menu de pausa
 ("    mMouseAccelCheckbox = MakeNewCheckbox(NewOptionsDialog::NewOptionsDialog_MouseAccel, this, Sexy::GetMouseAccel());\n",
  "    mMouseAccelCheckbox = MakeNewCheckbox(NewOptionsDialog::NewOptionsDialog_MouseAccel, this, Sexy::GetMouseAccel());\n"
  "    // R36S: \"Codes\" y \"Cheat Codes\" en las esquinas de arriba (solo en el menu de pausa)\n"
  "    mCodesButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Codes, this, __S(\"Codes\"));\n"
  "    mCheatsButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Cheats, this, __S(\"Cheat Codes\"));\n"
  "    mCodesButton->SetVisible(!theFromGameSelector);\n"
  "    mCheatsButton->SetVisible(!theFromGameSelector);\n"),
 ("    delete mGamepadButton;\n    delete mMouseAccelCheckbox;\n",
  "    delete mGamepadButton;\n    delete mMouseAccelCheckbox;\n    delete mCodesButton;\n    delete mCheatsButton;\n"),
 ("    AddWidget(mGamepadButton);\n    AddWidget(mMouseAccelCheckbox);\n",
  "    AddWidget(mGamepadButton);\n    AddWidget(mMouseAccelCheckbox);\n    AddWidget(mCodesButton);\n    AddWidget(mCheatsButton);\n"),
 ("    RemoveWidget(mGamepadButton);\n    RemoveWidget(mMouseAccelCheckbox);\n",
  "    RemoveWidget(mGamepadButton);\n    RemoveWidget(mMouseAccelCheckbox);\n    RemoveWidget(mCodesButton);\n    RemoveWidget(mCheatsButton);\n"),
 ("    mBackToGameButton->Resize(30, 381, mBackToGameButton->mWidth, mBackToGameButton->mHeight);\n",
  "    mBackToGameButton->Resize(30, 381, mBackToGameButton->mWidth, mBackToGameButton->mHeight);\n"
  "    // esquinas de arriba, a los lados de la calavera\n"
  "    mCodesButton->Resize(0, 30, 150, 46);\n"
  "    mCheatsButton->Resize(273, 30, 150, 46);\n"),
 ("    case NewOptionsDialog::NewOptionsDialog_Almanac:\n",
  "    case NewOptionsDialog::NewOptionsDialog_Codes:\n        ShowCheatCodesDialog(mApp, false);\n        break;\n"
  "    case NewOptionsDialog::NewOptionsDialog_Cheats:\n        ShowCheatCodesDialog(mApp, true);\n        break;\n"
  "    case NewOptionsDialog::NewOptionsDialog_Almanac:\n"),
])
edit('Lawn/Widget/NewOptionsDialog.h', [
 ("\t\tNewOptionsDialog_MouseAccel,\n",
  "\t\tNewOptionsDialog_MouseAccel,\n\t\tNewOptionsDialog_Codes,       // R36S: menu de pausa\n\t\tNewOptionsDialog_Cheats,\n"),
 ("\tSexy::Checkbox*\t\t\tmMouseAccelCheckbox;\t\t\t\t// R36S: aceleracion del cursor con el D-pad\n",
  "\tSexy::Checkbox*\t\t\tmMouseAccelCheckbox;\t\t\t\t// R36S: aceleracion del cursor con el D-pad\n"
  "\tLawnStoneButton*\t\tmCodesButton;\t\t\t\t\t\t// R36S: \"Codes\" (esquina superior izquierda, solo en pausa)\n"
  "\tLawnStoneButton*\t\tmCheatsButton;\t\t\t\t\t\t// R36S: \"Cheat Codes\" (esquina superior derecha, solo en pausa)\n"),
])
print('ok')
