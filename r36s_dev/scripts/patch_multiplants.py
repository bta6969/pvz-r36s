"""Multi Plants (planta en todas las filas), Plant Anywhere tambien encima de otras plantas,
casillas en 2 columnas ordenadas (casilla + nombre), y "Credits for @bta6969 ;)" en Help.
Ejecutar una vez desde la raiz (despues de patch_premul_menu.py)."""
def edit(p, pairs):
    s = open(p, encoding='utf-8', errors='surrogateescape').read()
    for a, b in pairs:
        assert s.count(a) == 1, (p, a)
        s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

B = 'Lawn/Board.cpp'
s = open(B, encoding='utf-8', errors='surrogateescape').read()
# Plant Anywhere: reemplazar el bloque viejo (solo terreno) por "donde quieras"
a0 = s.index('	// R36S: Cheat Codes "Plant Anywhere" (envuelve la regla normal; guarda contra recursion)')
a1 = s.index('	// 从关卡玩法上，判断能否种植\n	PlantingReason aReason = mChallenge->CanPlantAt')
s = s[:a0] + '''	// R36S: Cheat Codes "Plant Anywhere": cualquier celda, tambien encima de otra planta.
	// Se respetan las reglas propias de cada minijuego (Challenge::CanPlantAt) y las plantas que no
	// tienen sentido sin su objetivo (Grave Buster sin tumba, Coffee Bean sin hongo dormido, mejoras sin base).
	static bool aInAnywhere = false;
	if (gCheatPlantAnywhere && !aInAnywhere && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && !Challenge::IsZombieSeedType(theSeedType))
	{
		aInAnywhere = true;
		PlantingReason aNormal = CanPlantAt(theGridX, theGridY, theSeedType);
		aInAnywhere = false;
		if (aNormal == PlantingReason::PLANTING_OK) return aNormal;
		if (mChallenge->CanPlantAt(theGridX, theGridY, theSeedType) != PlantingReason::PLANTING_OK) return aNormal;
		if (mGridSquareType[theGridX][theGridY] == GridSquareType::GRIDSQUARE_NONE || theGridY >= (StageHas6Rows() ? 6 : 5)) return aNormal; // fila que no existe en este escenario
		if (aNormal == PlantingReason::PLANTING_ONLY_ON_GRAVES || aNormal == PlantingReason::PLANTING_NEEDS_SLEEPING ||
			aNormal == PlantingReason::PLANTING_NEEDS_UPGRADE)
			return aNormal;
		return PlantingReason::PLANTING_OK;
	}

''' + s[a1:]
open(B, 'w', encoding='utf-8', errors='surrogateescape').write(s)

edit(B, [
 ("bool gCheatPlantAnywhere = false, gCheatFreezeZombies = false;",
  "bool gCheatPlantAnywhere = false, gCheatFreezeZombies = false, gCheatMultiPlants = false;"),
 # Multi Plants: igual que el minijuego Column (planta en toda la columna)
 ("	// 柱子关卡中，一列种植\n	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)\n	{\n"
  "		for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)\n		{\n"
  "			if (aRow == aGridY || CanPlantAt(aGridX, aRow, aPlantingSeedType) != PlantingReason::PLANTING_OK)\n				continue;\n",
  "	// 柱子关卡中，一列种植\n"
  "	// R36S: Cheat Codes \"Multi Plants\": lo mismo en cualquier nivel (semillas de la barra o de monedas)\n"
  "	bool aMultiPlants = gCheatMultiPlants && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN &&\n"
  "		(mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK || mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN);\n"
  "	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN || aMultiPlants)\n	{\n"
  "		for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)\n		{\n"
  "			if (aRow == aGridY || CanPlantAt(aGridX, aRow, aPlantingSeedType) != PlantingReason::PLANTING_OK)\n				continue;\n"
  "			if (aMultiPlants)\n"
  "			{\n"
  "				// mejoras (Gatling Pea, Twin Sunflower...) y Cattail reemplazan a la planta de abajo, como en la fila clicada\n"
  "				PlantsOnLawn aRowPlants;\n"
  "				GetPlantsOnLawn(aGridX, aRow, &aRowPlants);\n"
  "				if (aRowPlants.mNormalPlant && aRowPlants.mNormalPlant->IsUpgradableTo(aPlantingSeedType))\n"
  "					aRowPlants.mNormalPlant->Die();\n"
  "				else if (aPlantingSeedType == SeedType::SEED_CATTAIL && aRowPlants.mUnderPlant && aRowPlants.mUnderPlant->mSeedType == SeedType::SEED_LILYPAD)\n"
  "					aRowPlants.mUnderPlant->Die();\n"
  "			}\n"),
])

N = 'Lawn/Widget/NewOptionsDialog.cpp'
edit(N, [
 ("extern bool gCheatPlantAnywhere, gCheatFreezeZombies; // Board.cpp",
  "extern bool gCheatPlantAnywhere, gCheatFreezeZombies, gCheatMultiPlants; // Board.cpp"),
 ("CHEAT_PLANT_ANYWHERE, CHEAT_FREEZE_ZOMBIES,\n",
  "CHEAT_PLANT_ANYWHERE, CHEAT_FREEZE_ZOMBIES, CHEAT_MULTI_PLANTS,\n"),
 ("__S(\"Plant Anywhere\"), __S(\"Freeze Zombies\"), __S(\"Free Shop\") };",
  "__S(\"Plant Anywhere\"), __S(\"Freeze Zombies\"), __S(\"Multi Plants\"), __S(\"Free Shop\") };"),
 ("\t\tcase CHEAT_FREEZE_ZOMBIES:\t\treturn gCheatFreezeZombies;\n",
  "\t\tcase CHEAT_FREEZE_ZOMBIES:\t\treturn gCheatFreezeZombies;\n\t\tcase CHEAT_MULTI_PLANTS:\t\t\treturn gCheatMultiPlants;\n"),
 ("\t\tcase CHEAT_FREEZE_ZOMBIES:\t\tgCheatFreezeZombies = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n",
  "\t\tcase CHEAT_FREEZE_ZOMBIES:\t\tgCheatFreezeZombies = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_MULTI_PLANTS:\t\t\tgCheatMultiPlants = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"),
 ("\t\tCalcSize(260, 170 + (NumRows() - 4) * RowStep()); // alto extra para las filas de casillas",
  "\t\tCalcSize(mGameCheats ? 330 : 260, 170 + (NumRows() - 4) * RowStep()); // ancho para 2 columnas, alto para las filas"),
 # layout: 2 columnas (primero baja la izquierda), casilla y nombre a su derecha, bloque centrado
 ("\t// Codes: 2 columnas x 4 filas. Cheat Codes: 1 columna, una fila por truco (nombres largos).\n"
  "\tint NumRows() { return mGameCheats ? mLast - mFirst : 4; }\n"
  "\tint RowStep() { return mGameCheats ? 30 : 36; } // Cheat Codes: filas mas juntas para que entren todas\n",
  "\t// 2 columnas (se llena primero la izquierda); cada celda = casilla + nombre a la derecha.\n"
  "\t// El bloque se centra con el ancho del nombre mas largo, asi las casillas quedan alineadas.\n"
  "\tint NumRows() { return (mLast - mFirst + 1) / 2; }\n"
  "\tint RowStep() { return 36; }\n"
  "\tint ColWidth()\n"
  "\t{\n"
  "\t\tint aMax = 0;\n"
  "\t\tfor (int i = mFirst; i < mLast; i++) aMax = std::max(aMax, FONT_DWARVENTODCRAFT18->StringWidth(Name(i)));\n"
  "\t\treturn IMAGE_OPTIONS_CHECKBOX0->mWidth + 8 + aMax;\n"
  "\t}\n"),
 ("\t// Etiqueta a la izquierda, casilla a la derecha; filas ancladas abajo, sobre el boton OK.\n"
  "\tvoid CellPos(int i, int& theLabelRight, int& theY)\n",
  "\t// theX = casilla (el nombre va a su derecha); filas ancladas abajo, sobre el boton OK.\n"
  "\tvoid CellPos(int i, int& theX, int& theY)\n"),
 ("\t\tint aHalf = GetWidth() / 2;\n"
  "\t\ttheLabelRight = mGameCheats ? GetLeft() + aHalf + 70 : GetLeft() + aCol * aHalf + aHalf - 50;\n",
  "\t\tint aGap = 40, aColW = ColWidth();\n"
  "\t\ttheX = GetLeft() + (GetWidth() - (2 * aColW + aGap)) / 2 + aCol * (aColW + aGap);\n"),
 ("\t\t\tmCheckboxes[i]->Resize(aX + 4, aY - 6, IMAGE_OPTIONS_CHECKBOX0->mWidth, IMAGE_OPTIONS_CHECKBOX0->mHeight);",
  "\t\t\tmCheckboxes[i]->Resize(aX, aY - 6, IMAGE_OPTIONS_CHECKBOX0->mWidth, IMAGE_OPTIONS_CHECKBOX0->mHeight);"),
 ("\t\t\tTodDrawString(g, Name(i), aX, aY + 24, FONT_DWARVENTODCRAFT18, aColor, DrawStringJustification::DS_ALIGN_RIGHT);",
  "\t\t\tTodDrawString(g, Name(i), aX + IMAGE_OPTIONS_CHECKBOX0->mWidth + 8, aY + 24, FONT_DWARVENTODCRAFT18, aColor, DrawStringJustification::DS_ALIGN_LEFT);"),
])

edit('Lawn/Widget/AwardScreen.cpp', [
 ("		g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE_HELP, 131, 132);\n",
  "		g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE_HELP, 131, 132);\n"
  "		// R36S: creditos del port\n"
  "		TodDrawString(g, __S(\"Credits for @bta6969 ;)\"), BOARD_WIDTH - 12 + 2, BOARD_HEIGHT - 14 + 2, Sexy::FONT_BRIANNETOD16, Color(0, 0, 0, 160), DrawStringJustification::DS_ALIGN_RIGHT);\n"
  "		TodDrawString(g, __S(\"Credits for @bta6969 ;)\"), BOARD_WIDTH - 12, BOARD_HEIGHT - 14, Sexy::FONT_BRIANNETOD16, Color(255, 255, 255), DrawStringJustification::DS_ALIGN_RIGHT);\n"),
])
print('ok')
