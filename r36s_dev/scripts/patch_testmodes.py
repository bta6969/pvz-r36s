"""Agrega TestModesHook a LawnApp.cpp (PVZ_TEST_MODES). Ejecutar una vez desde la raiz del proyecto."""
p = 'LawnApp.cpp'; s = open(p, encoding='utf-8', errors='surrogateescape').read()
HOOK = r'''// Prueba (PVZ_TEST_MODES="16,17,-1,..."): pasa el titulo, elige perfil (PVZ_TEST_PROFILE),
// activa trucos (PVZ_TEST_CHEATS=1) y recorre modos: cada uno corre PVZ_TEST_TICKS updates
// (default 2500) y vuelve al menu. -1 = creditos. En el jardin zen riega las plantas.
// Loguea updates/s (100 = sin lag) por modo.
static void TestModesHook(LawnApp* theApp)
{
	static const char* aList = getenv("PVZ_TEST_MODES");
	if (!aList) return;
	static int aTicks = 0, aStage = 0, aIdx = 0, aMode = 0, aDlgTicks = 0, aWater = 0;
	static bool aPicked = false;
	static std::vector<int> aModes;
	static Uint32 aWin = 0; static int aWinTicks = 0, aMinUps = 1000, aSumUps = 0, aNumUps = 0;
	static int aPerMode = getenv("PVZ_TEST_TICKS") ? atoi(getenv("PVZ_TEST_TICKS")) : 2500;
	if (aModes.empty())
	{
		for (const char* c = aList; *c; ) { aModes.push_back(atoi(c)); while (*c && *c != ',') c++; if (*c) c++; }
		aWin = SDL_GetTicks();
	}
	aTicks++;
	// updates por segundo en ventanas de 1 s
	if (++aWinTicks >= 100)
	{
		Uint32 aNow = SDL_GetTicks();
		int aUps = (int)(aWinTicks * 1000 / std::max<Uint32>(1, aNow - aWin));
		aWin = aNow; aWinTicks = 0;
		if (aStage == 3) { aMinUps = std::min(aMinUps, aUps); aSumUps += aUps; aNumUps++; }
	}
	// dialogos que aparecen solos (tutoriales, avisos): aceptarlos
	if (aStage == 3 && theApp->GetDialogCount() > 0)
	{
		if (++aDlgTicks > 300)
		{
			aDlgTicks = 0;
			for (auto it = theApp->mDialogMap.begin(); it != theApp->mDialogMap.end(); ++it)
			{
				SDL_Log("MY_CODE_TEST: modo %d acepta dialogo %d", aMode, it->first);
				it->second->ButtonDepress(Dialog::ID_YES);
				break;
			}
		}
	}
	else aDlgTicks = 0;

	if (aStage == 0 && theApp->mTitleScreen && theApp->mTitleScreen->mLoadingThreadComplete && aTicks > 200)
	{
		aStage = 1; aTicks = 0;
		theApp->mTitleScreen->MouseDown(0, 0, 1);
	}
	else if (aStage == 1 && theApp->mGameSelector && theApp->GetDialogCount() == 0 && aTicks > 300)
	{
		if (const char* aName = getenv("PVZ_TEST_PROFILE"))
		{
			PlayerInfo* aProfile = theApp->mProfileMgr->GetProfile(aName);
			if (aProfile) { theApp->mPlayerInfo = aProfile; theApp->mGameSelector->SyncProfile(false); }
			SDL_Log("MY_CODE_TEST: perfil '%s' %s nivel=%d monedas=%d", aName, aProfile ? "ok" : "NO EXISTE",
				aProfile ? aProfile->mLevel : -1, aProfile ? aProfile->mCoins : -1);
		}
		if (getenv("PVZ_TEST_CHEATS"))
		{
			theApp->mMustacheMode = theApp->mSuperMowerMode = theApp->mFutureMode = theApp->mSukhbirMode = true;
			theApp->mPinataMode = theApp->CanDoPinataMode();
			theApp->mDanceMode = theApp->CanDoDanceMode();
			theApp->mDaisyMode = theApp->CanDoDaisyMode();
			SDL_Log("MY_CODE_TEST: trucos pinata=%d dance=%d daisy=%d", theApp->mPinataMode, theApp->mDanceMode, theApp->mDaisyMode);
		}
		aStage = 2; aTicks = 0;
	}
	else if (aStage == 2 && theApp->mGameSelector && theApp->GetDialogCount() == 0 && aTicks > 200)
	{
		if (aIdx >= (int)aModes.size())
		{
			SDL_Log("MY_CODE_TEST: FIN");
			aStage = 9;
			return;
		}
		aMode = aModes[aIdx++];
		aTicks = 0; aPicked = false; aWater = 0; aMinUps = 1000; aSumUps = 0; aNumUps = 0;
		aStage = 3;
		SDL_Log("MY_CODE_TEST: modo %d inicio", aMode);
		theApp->KillGameSelector();
		if (aMode < 0)
			theApp->ShowAwardScreen(AwardType::AWARD_CREDITS_ZOMBIENOTE, false);
		else
			theApp->PreNewGame((GameMode)aMode, false);
	}
	else if (aStage == 3)
	{
		if (!aPicked && theApp->mSeedChooserScreen && theApp->GetDialogCount() == 0 && aTicks > 300)
		{
			aPicked = true;
			theApp->mSeedChooserScreen->PickRandomSeeds();
		}
		// jardin zen: tomar la regadera y regar cada planta
		if (theApp->mBoard && theApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && theApp->GetDialogCount() == 0
			&& aTicks > 400 && aTicks % 150 == 0 && aWater < 8)
		{
			Rect aRect;
			theApp->mBoard->GetZenButtonRect(GameObjectType::OBJECT_TYPE_WATERING_CAN, aRect);
			int aX = aRect.mX + aRect.mWidth / 2, aY = aRect.mY + aRect.mHeight / 2;
			theApp->mWidgetManager->MouseMove(aX, aY);
			theApp->mWidgetManager->MouseDown(aX, aY, 1);
			theApp->mWidgetManager->MouseUp(aX, aY, 1);
			int aN = 0;
			Plant* aPlant = nullptr;
			while (theApp->mBoard->IteratePlants(aPlant))
				if (aN++ == aWater) break;
			if (aPlant)
			{
				int aPX = aPlant->mX + 40, aPY = aPlant->mY + 40;
				theApp->mWidgetManager->MouseMove(aPX, aPY);
				theApp->mWidgetManager->MouseDown(aPX, aPY, 1);
				theApp->mWidgetManager->MouseUp(aPX, aPY, 1);
				SDL_Log("MY_CODE_TEST: zen riega planta %d (%d,%d) tipo %d", aWater, aPX, aPY, (int)aPlant->mSeedType);
			}
			aWater++;
		}
		if (aTicks > aPerMode)
		{
			SDL_Log("MY_CODE_TEST: modo %d fin escena=%d board=%d ups_min=%d ups_prom=%d", aMode, (int)theApp->mGameScene,
				theApp->mBoard != nullptr, aMinUps, aNumUps ? aSumUps / aNumUps : 0);
			while (!theApp->mDialogMap.empty()) theApp->KillDialog(theApp->mDialogMap.begin()->first);
			if (theApp->mAwardScreen || theApp->mCreditScreen)
			{
				theApp->KillAwardScreen();
				theApp->KillCreditScreen();
				theApp->mMusic->StopAllMusic();
				theApp->ShowGameSelector();
			}
			else
			{
				theApp->mBoardResult = BoardResult::BOARDRESULT_QUIT;
				theApp->DoBackToMain();
			}
			aStage = 2; aTicks = 0;
		}
	}
}

void LawnApp::UpdateFrames()
{
	TestModesHook(this);
'''
old = 'void LawnApp::UpdateFrames()\n{\n'
assert s.count(old) == 1
s = s.replace(old, HOOK)
open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)
print('ok')
