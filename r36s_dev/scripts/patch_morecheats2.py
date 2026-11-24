"""Plant Anywhere + Freeze Zombies, y botones del menu de pausa con el estilo de Help (SeedChooser_Button2).
Ejecutar una vez desde la raiz del proyecto (despues de patch_morecheats.py).
Los globals nuevos se declaran extern en cada .cpp (no en Board.h) para no recompilar todo."""
def edit(p, pairs):
    s = open(p, encoding='utf-8', errors='surrogateescape').read()
    for a, b in pairs:
        assert s.count(a) == 1, (p, a)
        s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

edit('Lawn/Board.cpp', [
 ("bool gCheatOneHitKills = false, gCheatAutoCollect = false, gCheatFreeShop = false;",
  "bool gCheatOneHitKills = false, gCheatAutoCollect = false, gCheatFreeShop = false;\n"
  "bool gCheatPlantAnywhere = false, gCheatFreezeZombies = false;"),
 # Plant Anywhere: ignora las reglas de terreno (agua, techo sin maceta, tumbas, crateres, solo-agua, solo-tierra)
 # pero no deja apilar dos plantas en la misma capa de la celda.
 ("	// 从关卡玩法上，判断能否种植\n	PlantingReason aReason = mChallenge->CanPlantAt(theGridX, theGridY, theSeedType);",
  "	// R36S: Cheat Codes \"Plant Anywhere\" (envuelve la regla normal; guarda contra recursion)\n"
  "	static bool aInAnywhere = false;\n"
  "	if (gCheatPlantAnywhere && !aInAnywhere && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && !Challenge::IsZombieSeedType(theSeedType))\n"
  "	{\n"
  "		aInAnywhere = true;\n"
  "		PlantingReason aNormal = CanPlantAt(theGridX, theGridY, theSeedType);\n"
  "		aInAnywhere = false;\n"
  "		if (aNormal == PlantingReason::PLANTING_NOT_ON_WATER || aNormal == PlantingReason::PLANTING_ONLY_IN_POOL ||\n"
  "			aNormal == PlantingReason::PLANTING_NEEDS_POT || aNormal == PlantingReason::PLANTING_NOT_ON_GRAVE ||\n"
  "			aNormal == PlantingReason::PLANTING_NOT_ON_CRATER || aNormal == PlantingReason::PLANTING_NEEDS_GROUND ||\n"
  "			aNormal == PlantingReason::PLANTING_ONLY_ON_GROUND)\n"
  "		{\n"
  "			PlantsOnLawn aOn;\n"
  "			GetPlantsOnLawn(theGridX, theGridY, &aOn);\n"
  "			bool aFree;\n"
  "			if (theSeedType == SeedType::SEED_PUMPKINSHELL)		aFree = !aOn.mPumpkinPlant;\n"
  "			else if (Plant::IsFlying(theSeedType))				aFree = !aOn.mFlyingPlant;\n"
  "			else if (theSeedType == SeedType::SEED_LILYPAD || theSeedType == SeedType::SEED_FLOWERPOT)\n"
  "															aFree = !aOn.mUnderPlant && !aOn.mNormalPlant;\n"
  "			else												aFree = !aOn.mNormalPlant;\n"
  "			return aFree ? PlantingReason::PLANTING_OK : PlantingReason::PLANTING_NOT_HERE;\n"
  "		}\n"
  "		return aNormal;\n"
  "	}\n\n"
  "	// 从关卡玩法上，判断能否种植\n	PlantingReason aReason = mChallenge->CanPlantAt(theGridX, theGridY, theSeedType);"),
])

# Freeze Zombies: congela (trampa de hielo) a los zombies que ya estan en el pasto
edit('Lawn/Zombie.cpp', [
 ("    if (doUpdate)\n    {\n        if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)",
  "    // R36S: Cheat Codes \"Freeze Zombies\" (solo en el pasto, para que el nivel pueda terminar)\n"
  "    if (doUpdate && gCheatFreezeZombies && IsOnBoard() && mApp->mGameScene == GameScenes::SCENE_PLAYING && !mApp->IsIZombieLevel() &&\n"
  "        !mMindControlled && !IsDeadOrDying() && mPosX < 720.0f && CanBeFrozen())\n"
  "    {\n"
  "        if (mIceTrapCounter == 0) HitIceTrap();\n"
  "        else if (mIceTrapCounter < 60) mIceTrapCounter = 300;\n"
  "    }\n\n"
  "    if (doUpdate)\n    {\n        if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)"),
])
s = open('Lawn/Zombie.cpp', encoding='utf-8', errors='surrogateescape').read()
a = s.index('void Zombie::Update()')
s = s[:a] + 'extern bool gCheatFreezeZombies; // R36S: Board.cpp\n' + s[a:]
open('Lawn/Zombie.cpp', 'w', encoding='utf-8', errors='surrogateescape').write(s)

p = 'Lawn/Widget/NewOptionsDialog.cpp'
edit(p, [
 ("//   One-Hit Kills, Auto Collect, Free Shop).",
  "//   One-Hit Kills, Auto Collect, Free Shop, Plant Anywhere, Freeze Zombies)."),
 ("class CheatCodesDialog : public LawnDialog",
  "extern bool gCheatPlantAnywhere, gCheatFreezeZombies; // Board.cpp\n\nclass CheatCodesDialog : public LawnDialog"),
 ("CHEAT_ONE_HIT_KILLS, CHEAT_AUTO_COLLECT, CHEAT_FREE_SHOP,\n",
  "CHEAT_ONE_HIT_KILLS, CHEAT_AUTO_COLLECT, CHEAT_FREE_SHOP, CHEAT_PLANT_ANYWHERE, CHEAT_FREEZE_ZOMBIES,\n"),
 ("__S(\"One-Hit Kills\"), __S(\"Auto Collect\"), __S(\"Free Shop\") };",
  "__S(\"One-Hit Kills\"), __S(\"Auto Collect\"), __S(\"Free Shop\"), __S(\"Plant Anywhere\"), __S(\"Freeze Zombies\") };"),
 ("\t\tdefault:\t\t\t\t\t\treturn gCheatFreeShop;",
  "\t\tcase CHEAT_FREE_SHOP:\t\t\treturn gCheatFreeShop;\n"
  "\t\tcase CHEAT_PLANT_ANYWHERE:\t\treturn gCheatPlantAnywhere;\n"
  "\t\tdefault:\t\t\t\t\t\treturn gCheatFreezeZombies;"),
 ("\t\tCalcSize(260, 170 + (NumRows() - 4) * 36); // alto extra para las filas de casillas",
  "\t\tCalcSize(260, 170 + (NumRows() - 4) * RowStep()); // alto extra para las filas de casillas"),
 ("\tint NumRows() { return mGameCheats ? mLast - mFirst : 4; }",
  "\tint NumRows() { return mGameCheats ? mLast - mFirst : 4; }\n"
  "\tint RowStep() { return mGameCheats ? 30 : 36; } // Cheat Codes: filas mas juntas para que entren todas"),
 ("\t\ttheY = mHeight - 140 - (NumRows() - 1 - aRow) * 36;",
  "\t\ttheY = mHeight - 140 - (NumRows() - 1 - aRow) * RowStep();"),
 ("\t\tcase CHEAT_FREE_SHOP:\t\t\tgCheatFreeShop = checked;\t\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n",
  "\t\tcase CHEAT_FREE_SHOP:\t\t\tgCheatFreeShop = checked;\t\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_PLANT_ANYWHERE:\t\tgCheatPlantAnywhere = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_FREEZE_ZOMBIES:\t\tgCheatFreezeZombies = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"),
 # botones de pausa: mismo estilo que los de Help (AwardScreen)
 ("    mCodesButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Codes, this, __S(\"Codes\"));\n"
  "    mCheatsButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Cheats, this, __S(\"Cheat Codes\"));\n",
  "    //    mismo estilo que los botones de la pantalla Help\n"
  "    mCodesButton = MakeNewButton(NewOptionsDialog::NewOptionsDialog_Codes, this, __S(\"Codes\"), FONT_BRIANNETOD12,\n"
  "        IMAGE_SEEDCHOOSER_BUTTON2, IMAGE_SEEDCHOOSER_BUTTON2_GLOW, IMAGE_SEEDCHOOSER_BUTTON2_GLOW);\n"
  "    mCheatsButton = MakeNewButton(NewOptionsDialog::NewOptionsDialog_Cheats, this, __S(\"Cheat Codes\"), FONT_BRIANNETOD12,\n"
  "        IMAGE_SEEDCHOOSER_BUTTON2, IMAGE_SEEDCHOOSER_BUTTON2_GLOW, IMAGE_SEEDCHOOSER_BUTTON2_GLOW);\n"
  "    for (NewLawnButton* aButton : { mCodesButton, mCheatsButton })\n"
  "    {\n"
  "        aButton->SetColor(ButtonWidget::COLOR_LABEL, Color(42, 42, 90));\n"
  "        aButton->SetColor(ButtonWidget::COLOR_LABEL_HILITE, Color(42, 42, 90));\n"
  "        aButton->mTextOffsetY = 1;\n"
  "    }\n"),
 ("    mCodesButton->Resize(0, 30, 150, 46);\n    mCheatsButton->Resize(273, 30, 150, 46);\n",
  "    mCodesButton->Resize(20, 45, mCodesButton->mWidth, mCodesButton->mHeight);\n"
  "    mCheatsButton->Resize(423 - 20 - mCheatsButton->mWidth, 45, mCheatsButton->mWidth, mCheatsButton->mHeight);\n"),
])
edit('Lawn/Widget/NewOptionsDialog.h', [
 ("\tLawnStoneButton*\t\tmCodesButton;", "\tNewLawnButton*\t\t\tmCodesButton;"),
 ("\tLawnStoneButton*\t\tmCheatsButton;", "\tNewLawnButton*\t\t\tmCheatsButton;"),
])
print('ok')
