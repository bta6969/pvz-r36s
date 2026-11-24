"""Separa Codes (Mustache...) de Cheat Codes (Unlimited Sun, Instant Recharge, Free Planting,
Invincible Plants). Ejecutar una vez desde la raiz del proyecto."""
def edit(p, pairs):
    s = open(p, encoding='utf-8', errors='surrogateescape').read()
    for a, b in pairs:
        assert s.count(a) == 1, (p, a)
        s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

# --- globales y helpers (Board) ---
edit('Lawn/Board.h', [
 ("extern int gGameSpeed;", "extern bool gCheatUnlimitedSun, gCheatInstantRecharge, gCheatInvinciblePlants; // R36S: Cheat Codes (Board.cpp)\nextern int gGameSpeed;"),
 ("\tbool\t\t\t\t\t\t\tSpeedButtonVisible();", "\tbool\t\t\t\t\t\t\tSpeedButtonVisible();\n\tbool\t\t\t\t\t\t\tPlantsInvincible();"),
])
edit('Lawn/Board.cpp', [
 ("int gGameSpeed = 2;\n", "int gGameSpeed = 2;\n\n// R36S: trucos del dialogo Cheat Codes (Help del menu). Duran la sesion, como los codigos.\nbool gCheatUnlimitedSun = false, gCheatInstantRecharge = false, gCheatInvinciblePlants = false;\n"),
 ("bool Board::SpeedButtonVisible()\n", "// R36S: Invincible Plants no aplica en I, Zombie (ahi las plantas son el rival)\nbool Board::PlantsInvincible()\n{\n	return gCheatInvinciblePlants && !mApp->IsIZombieLevel();\n}\n\nbool Board::SpeedButtonVisible()\n"),
 ("void Board::UpdateGame()\n{\n	UpdateGameObjects();\n",
  "void Board::UpdateGame()\n{\n	if (gCheatUnlimitedSun && mSunMoney < 9990)\n		mSunMoney = 9990; // R36S: Unlimited Sun\n	UpdateGameObjects();\n"),
 ("		if (GetCircleRectOverlap(theX, theY, theRadius, aPlant->GetPlantRect()))\n		{\n			mPlantsEaten++;",
  "		if (GetCircleRectOverlap(theX, theY, theRadius, aPlant->GetPlantRect()) && !PlantsInvincible())\n		{\n			mPlantsEaten++;"),
])
edit('Lawn/SeedPacket.cpp', [
 ("	if (!mActive && mRefreshing)\n	{\n		mRefreshCounter++;",
  "	if (!mActive && mRefreshing && gCheatInstantRecharge)\n		mRefreshCounter = mRefreshTime; // R36S: Instant Recharge\n	if (!mActive && mRefreshing)\n	{\n		mRefreshCounter++;"),
])
edit('Lawn/Plant.cpp', [
 ("void Plant::Squish()\n{\n    if (NotOnGround())\n        return;\n",
  "void Plant::Squish()\n{\n    if (NotOnGround() || (IsOnBoard() && mBoard->PlantsInvincible())) // R36S: Invincible Plants\n        return;\n"),
])
edit('Lawn/Zombie.cpp', [
 ("    thePlant->mPlantHealth -= DAMAGE_PER_EAT;\n    thePlant->mRecentlyEatenCountdown = 50;",
  "    if (mBoard->PlantsInvincible())\n        thePlant->mPlantHealth += DAMAGE_PER_EAT * 2; // R36S: Invincible Plants (compensa este mordisco y el extra de I, Zombie)\n    thePlant->mPlantHealth -= DAMAGE_PER_EAT;\n    thePlant->mRecentlyEatenCountdown = 50;"),
])
edit('Lawn/Projectile.cpp', [
 ("			aPlant->mPlantHealth -= aProjectileDef.mDamage;\n",
  "			if (!mBoard->PlantsInvincible()) aPlant->mPlantHealth -= aProjectileDef.mDamage; // R36S: Invincible Plants\n"),
 ("			aPlant->mPlantHealth -= GetProjectileDef().mDamage;\n",
  "			if (!mBoard->PlantsInvincible()) aPlant->mPlantHealth -= GetProjectileDef().mDamage; // R36S: Invincible Plants\n"),
])
print('ok')
