"""Limites del cursor segun la resolucion real de la pantalla.
Antes el cursor podia llegar al pixel 799,599 (logico): la flecha se dibuja hacia abajo/derecha
de la punta, asi que en esos bordes quedaba fuera de pantalla y se perdia.
Ahora se detecta el area de juego en pantalla (mPresentationRect = viewport real, p.ej. 640x480)
y se deja un margen en pixeles de pantalla para que siempre se vea parte de la flecha.
Uso: python patch_cursorbounds.py [raiz del proyecto]"""
import sys, os
ROOT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
p = os.path.join(ROOT, 'SexyAppFramework/platform/pc/Input.cpp')
s = open(p, encoding='utf-8').read()
if 'CURSOR_MARGIN_RIGHT' in s:
    print('ya aplicado'); sys.exit(0)
old = '''static void VirtualCursorClamp(Sexy::WidgetManager* theWM)
{
	if (!gCurInit) { gCurInit = true; gCurX = theWM->mMouseDestRect.mWidth / 2.0f; gCurY = theWM->mMouseDestRect.mHeight / 2.0f; }
	gCurX = std::max(0.0f, std::min((float)(theWM->mMouseDestRect.mWidth - 1), gCurX));
	gCurY = std::max(0.0f, std::min((float)(theWM->mMouseDestRect.mHeight - 1), gCurY));
}'''
new = '''// Limites del cursor segun la resolucion real: mMouseSourceRect = area de juego en pantalla
// (viewport, p.ej. 640x480 en la R36S), mMouseDestRect = coordenadas logicas (800x600).
// La flecha se dibuja hacia abajo/derecha de la punta: a la derecha y abajo se deja un margen
// (en pixeles de pantalla) para que no se salga de la pantalla y se pierda.
static const int CURSOR_MARGIN_RIGHT = 16;
static const int CURSOR_MARGIN_BOTTOM = 24;

static void VirtualCursorClamp(Sexy::WidgetManager* theWM)
{
	const Sexy::Rect& aDst = theWM->mMouseDestRect;
	const Sexy::Rect& aSrc = theWM->mMouseSourceRect;
	if (!gCurInit) { gCurInit = true; gCurX = aDst.mWidth / 2.0f; gCurY = aDst.mHeight / 2.0f; }
	float aScaleX = aSrc.mWidth > 0 ? (float)aDst.mWidth / aSrc.mWidth : 1.0f;   // logico por pixel de pantalla
	float aScaleY = aSrc.mHeight > 0 ? (float)aDst.mHeight / aSrc.mHeight : 1.0f;
	float aMaxX = std::max(0.0f, aDst.mWidth - 1 - CURSOR_MARGIN_RIGHT * aScaleX);
	float aMaxY = std::max(0.0f, aDst.mHeight - 1 - CURSOR_MARGIN_BOTTOM * aScaleY);
	static int aLogW = -1, aLogH = -1;
	if (aSrc.mWidth != aLogW || aSrc.mHeight != aLogH)
	{
		aLogW = aSrc.mWidth; aLogH = aSrc.mHeight;
		SDL_Log("MY_CODE_CURSOR: pantalla %dx%d (area de juego en %d,%d), logico %dx%d, cursor 0..%d x 0..%d",
			aSrc.mWidth, aSrc.mHeight, aSrc.mX, aSrc.mY, aDst.mWidth, aDst.mHeight, (int)aMaxX, (int)aMaxY);
	}
	gCurX = std::max(0.0f, std::min(aMaxX, gCurX));
	gCurY = std::max(0.0f, std::min(aMaxY, gCurY));
}'''
assert s.count(old) == 1
s = s.replace(old, new)
open(p, 'w', encoding='utf-8', newline='').write(s)
print('ok')
