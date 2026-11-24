"""Minijuegos ocultos (pagina Limbo del menu Mini-Games).
- Se muestran solos al terminar Aventura (cuando se desbloquean Puzzle y Survival).
- Truco nuevo "Hidden Mini-Games" en Cheat Codes (solo en Help, como Free Shop).
- Intro/Upsell no son minijuegos (y Intro tapa a Squirrel): solo con mTodCheatKeys.
Uso: python patch_hiddengames.py  (desde la raiz del proyecto o con la ruta como arg)"""
import sys, os
ROOT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')

def sub(path, old, new, count=1):
    p = os.path.join(ROOT, path)
    s = open(p, encoding='utf-8').read()
    if new in s:
        print('ya aplicado:', path, new[:50].strip()); return
    assert s.count(old) == count, (path, old[:60], s.count(old))
    open(p, 'w', encoding='utf-8', newline='').write(s.replace(old, new))
    print('ok:', path, new[:50].strip())

CS = 'Lawn/Widget/ChallengeScreen.cpp'
sub(CS, '#include "widget/WidgetManager.h"\n',
    '#include "widget/WidgetManager.h"\n\nbool gCheatHiddenGames = false; // R36S: Cheat Codes "Unlock Hidden Mini-Games"\n')
sub(CS, '\treturn mApp->mTodCheatKeys && mPageIndex != CHALLENGE_PAGE_SURVIVAL && mPageIndex != CHALLENGE_PAGE_PUZZLE;',
    '\t// R36S: la pagina Limbo (minijuegos ocultos) se habilita al terminar Aventura o con el truco\n'
    '\treturn (mApp->mTodCheatKeys || gCheatHiddenGames || mApp->HasFinishedAdventure()) && mPageIndex != CHALLENGE_PAGE_SURVIVAL && mPageIndex != CHALLENGE_PAGE_PUZZLE;')
sub(CS, '\t\tmChallengeButtons[aChallengeMode]->mVisible = GetChallengeDefinition(aChallengeMode).mPage == mPageIndex;\n',
    '\t\tmChallengeButtons[aChallengeMode]->mVisible = GetChallengeDefinition(aChallengeMode).mPage == mPageIndex &&\n'
    '\t\t\t(mApp->mTodCheatKeys || (aChallengeMode + 1 != GAMEMODE_UPSELL && aChallengeMode + 1 != GAMEMODE_INTRO)); // R36S: no son minijuegos\n')

ND = 'Lawn/Widget/NewOptionsDialog.cpp'
sub(ND, 'extern bool gSlowMo, gFastMo; // LawnApp.cpp\n',
    'extern bool gSlowMo, gFastMo; // LawnApp.cpp\nextern bool gCheatHiddenGames; // ChallengeScreen.cpp\n')
sub(ND, '\t\tCHEAT_FREE_SHOP,\t// ultimo: no es de nivel, solo se muestra en Help\n',
    '\t\tCHEAT_FREE_SHOP,\t// desde aca: no son de nivel, solo se muestran en Help\n\t\tCHEAT_HIDDEN_GAMES,\n')
sub(ND, '__S("Show Hitboxes"), __S("Free Shop") };',
    '__S("Show Hitboxes"), __S("Free Shop"), __S("Hidden Mini-Games") };')
sub(ND, '\t\tcase CHEAT_HITBOXES:\t\t\t\treturn gCheatHitboxes;\n',
    '\t\tcase CHEAT_HITBOXES:\t\t\t\treturn gCheatHitboxes;\n\t\tcase CHEAT_HIDDEN_GAMES:\t\t\treturn gCheatHiddenGames;\n')
sub(ND, '\t\tcase CHEAT_HITBOXES:\t\t\t\tgCheatHitboxes = checked;\t\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n',
    '\t\tcase CHEAT_HITBOXES:\t\t\t\tgCheatHitboxes = checked;\t\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n'
    '\t\tcase CHEAT_HIDDEN_GAMES:\t\t\tgCheatHiddenGames = checked;\t\tmApp->PlaySample(Sexy::SOUND_TAP);\tbreak;\n')
