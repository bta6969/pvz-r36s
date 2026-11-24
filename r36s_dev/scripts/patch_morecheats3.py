"""7 Cheat Codes mas (estilo trainer): Fast Plants, Sun Rain, Money Rain, Infinite Mowers,
No Zombie Waves, Slow Motion, Show Hitboxes. Casillas reordenadas (Free Shop sigue ultimo, solo Help).
Ejecutar una vez desde la raiz (despues de patch_multiplants.py)."""
def edit(p, pairs):
    s = open(p, encoding='utf-8', errors='surrogateescape').read()
    for a, b in pairs:
        assert s.count(a) == 1, (p, a)
        s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

def prepend_before(p, anchor, text):
    s = open(p, encoding='utf-8', errors='surrogateescape').read()
    assert s.count(anchor) == 1, (p, anchor)
    a = s.index(anchor)
    open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s[:a] + text + s[a:])

B = 'Lawn/Board.cpp'
edit(B, [
 ("bool gCheatPlantAnywhere = false, gCheatFreezeZombies = false, gCheatMultiPlants = false;",
  "bool gCheatPlantAnywhere = false, gCheatFreezeZombies = false, gCheatMultiPlants = false;\n"
  "bool gCheatFastPlants = false, gCheatSunRain = false, gCheatMoneyRain = false, gCheatInfiniteMowers = false;\n"
  "bool gCheatNoZombieWaves = false, gCheatHitboxes = false;"),
 # Sun Rain: sol del cielo cada ~1 s, tambien de noche
 ("void Board::UpdateSunSpawning()\n{\n\tif (StageIsNight() || ",
  "void Board::UpdateSunSpawning()\n{\n\tif ((StageIsNight() && !gCheatSunRain) || "),
 ("\tmSunCountDown--;\n\tif (mSunCountDown != 0)\n\t\treturn;\n",
  "\t// R36S: Cheat Codes \"Sun Rain\"\n"
  "\tif (gCheatSunRain && mSunCountDown > 60) mSunCountDown = 60;\n"
  "\tmSunCountDown--;\n\tif (mSunCountDown != 0)\n\t\treturn;\n"),
 # No Zombie Waves: no salen zombies nuevos (oleadas, tumbas, minijuegos)
 ("\tif (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER || \n"
  "\t\tmTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER ||\n"
  "\t\tmTutorialState == TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER || \n"
  "\t\tmTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_PULL)\n\t\treturn;\n\n\tif (HasLevelAwardDropped())\n\t\treturn;\n",
  "\tif (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER || \n"
  "\t\tmTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER ||\n"
  "\t\tmTutorialState == TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER || \n"
  "\t\tmTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_PULL)\n\t\treturn;\n\n\tif (HasLevelAwardDropped())\n\t\treturn;\n\n"
  "\t// R36S: Cheat Codes \"No Zombie Waves\" (se congela el contador de oleadas)\n"
  "\tif (gCheatNoZombieWaves && mApp->mGameScene == GameScenes::SCENE_PLAYING)\n\t\treturn;\n"),
 # Show Hitboxes: el modo de depuracion de colisiones del juego original
 ("void Board::DrawDebugObjectRects(Graphics* g)\n{\n\tif (mDebugTextMode != DebugTextMode::DEBUG_TEXT_COLLISION)",
  "void Board::DrawDebugObjectRects(Graphics* g)\n{\n\tif (mDebugTextMode != DebugTextMode::DEBUG_TEXT_COLLISION && !gCheatHitboxes) // R36S: Cheat Codes \"Show Hitboxes\""),
])

# Fast Plants: disparan y producen sol ~3 veces mas rapido
P = 'Lawn/Plant.cpp'
edit(P, [
 ("        mLaunchCounter = mLaunchRate - Sexy::Rand(15);\n",
  "        mLaunchCounter = mLaunchRate - Sexy::Rand(15);\n"
  "        if (gCheatFastPlants) mLaunchCounter = std::max(51, mLaunchCounter / 3); // R36S: Cheat Codes \"Fast Plants\" (>50: el 2do tiro de Repeater/Cattail sigue saliendo)\n"),
 ("        mLaunchCounter = RandRangeInt(mLaunchRate - 150, mLaunchRate);\n        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);\n",
  "        mLaunchCounter = RandRangeInt(mLaunchRate - 150, mLaunchRate);\n"
  "        if (gCheatFastPlants) mLaunchCounter /= 3; // R36S: Cheat Codes \"Fast Plants\"\n"
  "        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);\n"),
])
prepend_before(P, 'void Plant::UpdateShooter()', 'extern bool gCheatFastPlants; // R36S: Board.cpp\n')

# Money Rain: cada zombie suelta ademas una moneda de oro
Z = 'Lawn/Zombie.cpp'
edit(Z, [
 ("    else\n    {\n        mBoard->DropLootPiece(aCenterX, aCenterY, aZombieValue);\n    }\n}",
  "    else\n    {\n        mBoard->DropLootPiece(aCenterX, aCenterY, aZombieValue);\n    }\n"
  "    if (gCheatMoneyRain) // R36S: Cheat Codes \"Money Rain\"\n"
  "        mBoard->AddCoin(aCenterX - 20, aCenterY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_COIN);\n}"),
])
prepend_before(Z, 'void Zombie::DropLoot()', 'extern bool gCheatMoneyRain; // R36S: Board.cpp\n')

# Infinite Mowers: la podadora usada vuelve a entrar (como las de repuesto del Survival)
L = 'Lawn/LawnMower.cpp'
edit(L, [
 ("    if (mBoard->mBonusLawnMowersRemaining > 0 && !mBoard->HasLevelAwardDropped())\n    {\n"
  "        LawnMower* aLawnMower = mBoard->mLawnMowers.DataArrayAlloc();\n"
  "        aLawnMower->LawnMowerInitialize(mRow);\n"
  "        aLawnMower->mMowerState = LawnMowerState::MOWER_ROLLING_IN;\n"
  "        mBoard->mBonusLawnMowersRemaining--;\n    }",
  "    // R36S: Cheat Codes \"Infinite Mowers\"\n"
  "    if ((mBoard->mBonusLawnMowersRemaining > 0 || (gCheatInfiniteMowers && mApp->mGameScene == GameScenes::SCENE_PLAYING)) && !mBoard->HasLevelAwardDropped())\n    {\n"
  "        LawnMower* aLawnMower = mBoard->mLawnMowers.DataArrayAlloc();\n"
  "        aLawnMower->LawnMowerInitialize(mRow);\n"
  "        aLawnMower->mMowerState = LawnMowerState::MOWER_ROLLING_IN;\n"
  "        if (mBoard->mBonusLawnMowersRemaining > 0) mBoard->mBonusLawnMowersRemaining--;\n    }"),
])
prepend_before(L, 'void LawnMower::Die()', 'extern bool gCheatInfiniteMowers; // R36S: Board.cpp\n')

N = 'Lawn/Widget/NewOptionsDialog.cpp'
edit(N, [
 ("extern bool gCheatPlantAnywhere, gCheatFreezeZombies, gCheatMultiPlants; // Board.cpp",
  "extern bool gCheatPlantAnywhere, gCheatFreezeZombies, gCheatMultiPlants; // Board.cpp\n"
  "extern bool gCheatFastPlants, gCheatSunRain, gCheatMoneyRain, gCheatInfiniteMowers, gCheatNoZombieWaves, gCheatHitboxes; // Board.cpp\n"
  "extern bool gSlowMo, gFastMo; // LawnApp.cpp"),
 # orden: columna izquierda = plantas/sol, derecha = zombies/varios; Free Shop ultimo (solo Help)
 ("\t\tCHEAT_UNLIMITED_SUN = NUM_CODES, CHEAT_INSTANT_RECHARGE, CHEAT_FREE_PLANTING, CHEAT_INVINCIBLE_PLANTS,\n"
  "\t\tCHEAT_ONE_HIT_KILLS, CHEAT_AUTO_COLLECT, CHEAT_PLANT_ANYWHERE, CHEAT_FREEZE_ZOMBIES, CHEAT_MULTI_PLANTS,\n",
  "\t\tCHEAT_UNLIMITED_SUN = NUM_CODES, CHEAT_INSTANT_RECHARGE, CHEAT_FREE_PLANTING, CHEAT_PLANT_ANYWHERE,\n"
  "\t\tCHEAT_MULTI_PLANTS, CHEAT_FAST_PLANTS, CHEAT_INVINCIBLE_PLANTS, CHEAT_SUN_RAIN, CHEAT_AUTO_COLLECT,\n"
  "\t\tCHEAT_ONE_HIT_KILLS, CHEAT_FREEZE_ZOMBIES, CHEAT_NO_ZOMBIE_WAVES, CHEAT_INFINITE_MOWERS,\n"
  "\t\tCHEAT_MONEY_RAIN, CHEAT_SLOW_MOTION, CHEAT_HITBOXES,\n"),
 ("\t\t\t__S(\"Unlimited Sun\"), __S(\"Instant Recharge\"), __S(\"Free Planting\"), __S(\"Invincible Plants\"),\n"
  "\t\t\t__S(\"One-Hit Kills\"), __S(\"Auto Collect\"), __S(\"Plant Anywhere\"), __S(\"Freeze Zombies\"), __S(\"Multi Plants\"), __S(\"Free Shop\") };",
  "\t\t\t__S(\"Unlimited Sun\"), __S(\"Instant Recharge\"), __S(\"Free Planting\"), __S(\"Plant Anywhere\"),\n"
  "\t\t\t__S(\"Multi Plants\"), __S(\"Fast Plants\"), __S(\"Invincible Plants\"), __S(\"Sun Rain\"), __S(\"Auto Collect\"),\n"
  "\t\t\t__S(\"One-Hit Kills\"), __S(\"Freeze Zombies\"), __S(\"No Zombie Waves\"), __S(\"Infinite Mowers\"),\n"
  "\t\t\t__S(\"Money Rain\"), __S(\"Slow Motion\"), __S(\"Show Hitboxes\"), __S(\"Free Shop\") };"),
 ("\t\tcase CHEAT_MULTI_PLANTS:\t\t\treturn gCheatMultiPlants;\n",
  "\t\tcase CHEAT_MULTI_PLANTS:\t\t\treturn gCheatMultiPlants;\n"
  "\t\tcase CHEAT_FAST_PLANTS:\t\t\treturn gCheatFastPlants;\n"
  "\t\tcase CHEAT_SUN_RAIN:\t\t\t\treturn gCheatSunRain;\n"
  "\t\tcase CHEAT_MONEY_RAIN:\t\t\treturn gCheatMoneyRain;\n"
  "\t\tcase CHEAT_INFINITE_MOWERS:\t\treturn gCheatInfiniteMowers;\n"
  "\t\tcase CHEAT_NO_ZOMBIE_WAVES:\t\treturn gCheatNoZombieWaves;\n"
  "\t\tcase CHEAT_SLOW_MOTION:\t\t\treturn gSlowMo;\n"
  "\t\tcase CHEAT_HITBOXES:\t\t\t\treturn gCheatHitboxes;\n"),
 ("\t\tcase CHEAT_MULTI_PLANTS:\t\t\tgCheatMultiPlants = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n",
  "\t\tcase CHEAT_MULTI_PLANTS:\t\t\tgCheatMultiPlants = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_FAST_PLANTS:\t\t\tgCheatFastPlants = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_SUN_RAIN:\t\t\t\tgCheatSunRain = checked;\t\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_MONEY_RAIN:\t\t\tgCheatMoneyRain = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_INFINITE_MOWERS:\t\tgCheatInfiniteMowers = checked;\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_NO_ZOMBIE_WAVES:\t\tgCheatNoZombieWaves = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_SLOW_MOTION:\t\t\tgSlowMo = checked; gFastMo = false;\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"
  "\t\tcase CHEAT_HITBOXES:\t\t\t\tgCheatHitboxes = checked;\t\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n"),
 # con 8-9 filas: filas un poco mas juntas para que el dialogo entre en pantalla
 ("\tint RowStep() { return 36; }\n",
  "\tint RowStep() { return NumRows() > 6 ? 32 : 36; }\n"),
])
print('ok')
