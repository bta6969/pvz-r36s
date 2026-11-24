"""1) GL: normal + aditivo en el mismo lote (blend premultiplicado, flag aditivo por vertice en position.z).
   Antes, cada pieza de un zombie congelado (brillo azul aditivo) cortaba el lote -> 2 draw calls por pieza.
   PVZ_NOPREMUL=1 vuelve al comportamiento anterior (A/B).
2) Pausa: Codes / Cheat Codes abajo a la izquierda de la pantalla; Free Shop solo en Help.
Ejecutar una vez desde la raiz (despues de patch_morecheats2.py)."""
def edit(p, pairs):
    s = open(p, encoding='utf-8', errors='surrogateescape').read()
    for a, b in pairs:
        assert s.count(a) == 1, (p, a)
        s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', errors='surrogateescape').write(s)

G = 'SexyAppFramework/platform/pc/graphics/GLInterfaceModern.cpp'
edit(G, [
 ("static GLint gUfViewMtx, gUfProjMtx, gUfTexture, gUfUseTexture;",
  "static GLint gUfViewMtx, gUfProjMtx, gUfTexture, gUfUseTexture, gUfPremul;"),
 ("struct GfxState\n{\n\tGLuint mTex; int mUseTex; GLenum mSrc, mDst; bool mLinear;\n"
  "\tbool operator==(const GfxState& o) const { return mTex == o.mTex && mUseTex == o.mUseTex && mSrc == o.mSrc && mDst == o.mDst && mLinear == o.mLinear; }\n};",
  "// R36S: los modos normal (SRC_ALPHA, 1-SRC_ALPHA) y aditivo (SRC_ALPHA, ONE) se dibujan con el mismo\n"
  "// blend premultiplicado (ONE, 1-SRC_ALPHA): el shader multiplica rgb por alfa y, si el vertice es aditivo\n"
  "// (position.z = 1), deja alfa en 0 -> dst + rgb*a. Asi alternar normal/aditivo (zombies congelados o\n"
  "// hipnotizados, brillos) ya no corta el lote. Resultado en pantalla identico.\n"
  "struct GfxState\n{\n\tGLuint mTex; int mUseTex; GLenum mSrc, mDst; bool mLinear; int mPremul;\n"
  "\tbool operator==(const GfxState& o) const { return mTex == o.mTex && mUseTex == o.mUseTex && mSrc == o.mSrc && mDst == o.mDst && mLinear == o.mLinear && mPremul == o.mPremul; }\n};"),
 ("static int gAppliedUseTex = -1;", "static int gAppliedUseTex = -1;\nstatic int gAppliedPremul = -1;"),
 ("static inline GfxState GfxCurrentState()\n{\n\tGfxState aState = { gWantUseTex ? gWantTex : 0, gWantUseTex, gWantSrc, gWantDst, gLinearFilter };\n\treturn aState;\n}",
  "static const bool gNoPremul = getenv(\"PVZ_NOPREMUL\") != NULL; // diagnostico A/B\n"
  "static inline bool GfxWantPremul() { return !gNoPremul && gWantSrc == GL_SRC_ALPHA && (gWantDst == GL_ONE_MINUS_SRC_ALPHA || gWantDst == GL_ONE); }\n"
  "static inline GfxState GfxCurrentState()\n{\n"
  "\tif (GfxWantPremul())\n"
  "\t{\n"
  "\t\tGfxState aState = { gWantUseTex ? gWantTex : 0, gWantUseTex, GL_ONE, GL_ONE_MINUS_SRC_ALPHA, gLinearFilter, 1 };\n"
  "\t\treturn aState;\n"
  "\t}\n"
  "\tGfxState aState = { gWantUseTex ? gWantTex : 0, gWantUseTex, gWantSrc, gWantDst, gLinearFilter, 0 };\n\treturn aState;\n}"),
 ("\tif (theState.mUseTex != gAppliedUseTex) { glesUniform1i(gUfUseTexture, theState.mUseTex); gAppliedUseTex = theState.mUseTex; }\n",
  "\tif (theState.mUseTex != gAppliedUseTex) { glesUniform1i(gUfUseTexture, theState.mUseTex); gAppliedUseTex = theState.mUseTex; }\n"
  "\tif (theState.mPremul != gAppliedPremul) { glesUniform1i(gUfPremul, theState.mPremul); gAppliedPremul = theState.mPremul; }\n"),
 ("\tGfxState aState = GfxCurrentState();\n\tif (aTris < 0 || aTris * 3 > MAX_VERTICES)",
  "\tGfxState aState = GfxCurrentState();\n"
  "\t// flag aditivo por vertice (position.z): solo cuenta con blend premultiplicado\n"
  "\tfloat aAddFlag = (aState.mPremul && gWantDst == GL_ONE) ? 1.0f : 0.0f;\n"
  "\tfor (int i = 0; i < n; i++) gPrim[i].sz = aAddFlag;\n"
  "\tif (aTris < 0 || aTris * 3 > MAX_VERTICES)"),
 ('"V2F vec2 v_uv;\\n"\n', '"V2F vec2 v_uv;\\n"\n"V2F float v_add;\\n"\n'),
 ('"    v_uv = uv;\\n"\n"    gl_Position = projection * view * vec4( position, 1. );\\n"',
  '"    v_uv = uv;\\n"\n"    v_add = position.z;\\n"\n"    gl_Position = projection * view * vec4( position.xy, 0., 1. );\\n"'),
 ('"uniform int UseTexture;\\n"\n"void main() \\n"\n"{\\n"\n"    if (UseTexture == 1)\\n"\n'
  '"        FRAG_OUT = TEX2D(TextureSamp, v_uv) * v_color;\\n"\n"    else\\n"\n"        FRAG_OUT = v_color;\\n"',
  '"uniform int UseTexture;\\n"\n"uniform int Premul;\\n"\n"void main() \\n"\n"{\\n"\n"    vec4 c;\\n"\n"    if (UseTexture == 1)\\n"\n'
  '"        c = TEX2D(TextureSamp, v_uv) * v_color;\\n"\n"    else\\n"\n"        c = v_color;\\n"\n'
  '"    if (Premul == 1)\\n"\n"        c = vec4(c.rgb * c.a, c.a * (1.0 - v_add));\\n"\n"    FRAG_OUT = c;\\n"'),
 ('\t\tgUfUseTexture = glesGetUniformLocation(gProgram, "UseTexture");\n',
  '\t\tgUfUseTexture = glesGetUniformLocation(gProgram, "UseTexture");\n\t\tgUfPremul = glesGetUniformLocation(gProgram, "Premul");\n'),
])

N = 'Lawn/Widget/NewOptionsDialog.cpp'
edit(N, [
 # Free Shop al final: el menu de pausa muestra todo menos el ultimo
 ("CHEAT_ONE_HIT_KILLS, CHEAT_AUTO_COLLECT, CHEAT_FREE_SHOP, CHEAT_PLANT_ANYWHERE, CHEAT_FREEZE_ZOMBIES,\n",
  "CHEAT_ONE_HIT_KILLS, CHEAT_AUTO_COLLECT, CHEAT_PLANT_ANYWHERE, CHEAT_FREEZE_ZOMBIES,\n"
  "\t\tCHEAT_FREE_SHOP,\t// ultimo: no es de nivel, solo se muestra en Help\n"),
 ("__S(\"One-Hit Kills\"), __S(\"Auto Collect\"), __S(\"Free Shop\"), __S(\"Plant Anywhere\"), __S(\"Freeze Zombies\") };",
  "__S(\"One-Hit Kills\"), __S(\"Auto Collect\"), __S(\"Plant Anywhere\"), __S(\"Freeze Zombies\"), __S(\"Free Shop\") };"),
 ("\t\tcase CHEAT_FREE_SHOP:\t\t\treturn gCheatFreeShop;\n\t\tcase CHEAT_PLANT_ANYWHERE:\t\treturn gCheatPlantAnywhere;\n\t\tdefault:\t\t\t\t\t\treturn gCheatFreezeZombies;",
  "\t\tcase CHEAT_PLANT_ANYWHERE:\t\treturn gCheatPlantAnywhere;\n\t\tcase CHEAT_FREEZE_ZOMBIES:\t\treturn gCheatFreezeZombies;\n\t\tdefault:\t\t\t\t\t\treturn gCheatFreeShop;"),
 ("\tCheatCodesDialog(LawnApp* theApp, bool theGameCheats) :",
  "\tCheatCodesDialog(LawnApp* theApp, bool theGameCheats, bool theInGame) :"),
 ("\t\tmLast = theGameCheats ? NUM_CHEATS : NUM_CODES;\n",
  "\t\tmLast = theGameCheats ? NUM_CHEATS : NUM_CODES;\n"
  "\t\tif (theGameCheats && theInGame) mLast = CHEAT_FREE_SHOP; // en partida: solo trucos de nivel\n"),
 ("void ShowCheatCodesDialog(LawnApp* theApp, bool theGameCheats)\n{\n\tCheatCodesDialog* aDialog = new CheatCodesDialog(theApp, theGameCheats);",
  "void ShowCheatCodesDialog(LawnApp* theApp, bool theGameCheats, bool theInGame)\n{\n\tCheatCodesDialog* aDialog = new CheatCodesDialog(theApp, theGameCheats, theInGame);"),
 ("        ShowCheatCodesDialog(mApp, true);\n        break;\n",
  "        ShowCheatCodesDialog(mApp, true, true);\n        break;\n"),
 # botones abajo a la izquierda de la pantalla (hijos del dialogo, fuera de su rectangulo)
 ("    mCodesButton->Resize(20, 45, mCodesButton->mWidth, mCodesButton->mHeight);\n"
  "    mCheatsButton->Resize(423 - 20 - mCheatsButton->mWidth, 45, mCheatsButton->mWidth, mCheatsButton->mHeight);\n",
  "    // abajo a la izquierda de la pantalla (fuera de la lapida: el dialogo no recorta, ver mClip)\n"
  "    mCodesButton->Resize(10 - theX, BOARD_HEIGHT - 100 - theY, mCodesButton->mWidth, mCodesButton->mHeight);\n"
  "    mCheatsButton->Resize(10 - theX, BOARD_HEIGHT - 70 - theY, mCheatsButton->mWidth, mCheatsButton->mHeight);\n"),
 ("    mCodesButton->SetVisible(!theFromGameSelector);\n",
  "    mCodesButton->SetVisible(!theFromGameSelector);\n"
  "    mClip = theFromGameSelector; // en pausa los botones Codes / Cheat Codes quedan fuera del rectangulo del dialogo\n"),
])
edit('Lawn/Widget/NewOptionsDialog.h', [
 ("void ShowCheatCodesDialog(LawnApp* theApp, bool theGameCheats); // false = Codes, true = Cheat Codes",
  "// theInGame: desde el menu de pausa (Cheat Codes sin Free Shop)\n"
  "void ShowCheatCodesDialog(LawnApp* theApp, bool theGameCheats, bool theInGame = false); // false = Codes, true = Cheat Codes"),
])
print('ok')
