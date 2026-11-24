#include "HyperlinkWidget.h"
#include "graphics/Graphics.h"
#include "graphics/ImageFont.h"
//#include "graphics/SysFont.h"
#include "WidgetManager.h"
#include "../../Resources.h" // bad
#include <SDL.h>

using namespace Sexy;

HyperlinkWidget::HyperlinkWidget(int theId, ButtonListener* theButtonListener) :
	ButtonWidget(theId, theButtonListener),
	mColor(255, 255, 255),
	mOverColor(255, 255, 255)
{
	mDoFinger = true;
	mUnderlineOffset = 3;
	mUnderlineSize = 1;
	mWantsFocus = true;
}

void HyperlinkWidget::Draw(Graphics* g)
{
	if (mFont == NULL)
		mFont = FONT_PICO129->Duplicate();
		//mFont = new SysFont(mWidgetManager->mApp, "Arial Unicode MS", 10); //baz changed

	int aFontX = (mWidth - mFont->StringWidth(mLabel))/2;
	int aFontY = (mHeight + mFont->GetAscent())/2 - 1;

	if (mIsOver)
		g->SetColor(mOverColor);
	else
		g->SetColor(mColor);

	g->SetFont(mFont);	
	g->DrawString(mLabel, aFontX, aFontY);

	for (int i = 0; i < mUnderlineSize; i++)
		g->FillRect(aFontX, aFontY+mUnderlineOffset+i, mFont->StringWidth(mLabel), 1);
}

void HyperlinkWidget::MouseEnter()
{
	ButtonWidget::MouseEnter();

	MarkDirtyFull();
}

void HyperlinkWidget::MouseLeave()
{
	ButtonWidget::MouseLeave();

	MarkDirtyFull();
}

void HyperlinkWidget::KeyDown(KeyCode theKey)
{
	if (theKey == KEYCODE_RETURN || theKey == KEYCODE_SPACE)
	{
		SDL_Log("MY_CODE_HYPERLINK: KeyDown key=%d, mDisabled=%d, mHasFocus=%d, mIsOver=%d", theKey, mDisabled, mHasFocus, mIsOver);
		if (!mDisabled && mButtonListener)
		{
			SDL_Log("MY_CODE_HYPERLINK: Calling ButtonPress(%d)", mId);
			mButtonListener->ButtonPress(mId);
		}
	}
}

void HyperlinkWidget::KeyUp(KeyCode theKey)
{
	if (theKey == KEYCODE_RETURN || theKey == KEYCODE_SPACE)
	{
		SDL_Log("MY_CODE_HYPERLINK: KeyUp key=%d, mDisabled=%d, mHasFocus=%d, mIsOver=%d", theKey, mDisabled, mHasFocus, mIsOver);
		if (!mDisabled && mButtonListener && (mIsOver || mHasFocus))
		{
			SDL_Log("MY_CODE_HYPERLINK: Calling ButtonDepress(%d)", mId);
			mButtonListener->ButtonDepress(mId);
		}
	}
}