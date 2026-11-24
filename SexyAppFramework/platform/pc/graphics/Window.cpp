#include <SDL.h>

#include "SexyAppBase.h"
#include "graphics/GLInterface.h"
#include "graphics/GLImage.h"
#include "widget/WidgetManager.h"

using namespace Sexy;

void SexyAppBase::MakeWindow()
{
	SDL_Log("MY_CODE_WINDOW: MakeWindow called, mWindow=%p, mContext=%p, mIsWindowed=%d", mWindow, mContext, mIsWindowed);
	if (mWindow)
	{
		SDL_SetWindowFullscreen((SDL_Window*)mWindow, (!mIsWindowed ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
		SDL_GL_MakeCurrent((SDL_Window*)mWindow, (SDL_GLContext)mContext);
		SDL_Log("MY_CODE_WINDOW: existing window, made current");
	}
	else
	{
		SDL_Init(SDL_INIT_VIDEO);

		// KMSDRM hints for R36S (check if defined first)
		SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
		SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
#ifdef SDL_HINT_KMSDRM_REQUIRE_DRM_MASTER
		SDL_SetHint(SDL_HINT_KMSDRM_REQUIRE_DRM_MASTER, "0");
#endif
#ifdef SDL_HINT_KMSDRM_DRM_DEVICE
		SDL_SetHint(SDL_HINT_KMSDRM_DRM_DEVICE, "/dev/dri/card0");
#endif

		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);

		mWindow = (void*)SDL_CreateWindow(
			SexyStringToStringFast(mTitle).c_str(),
			SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
			mWidth * IMG_DOWNSCALE, mHeight * IMG_DOWNSCALE,
			SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_BORDERLESS
		);

		mContext = (void*)SDL_GL_CreateContext((SDL_Window*)mWindow);
		SDL_Log("MY_CODE_WINDOW: created window=%p, context=%p", mWindow, mContext);
		int makeResult = SDL_GL_MakeCurrent((SDL_Window*)mWindow, (SDL_GLContext)mContext);
		SDL_Log("MY_CODE_WINDOW: SDL_GL_MakeCurrent result=%d, error=%s", makeResult, SDL_GetError());
		SDL_GL_SetSwapInterval(1);
	}

	if (mGLInterface == NULL)
	{
		mGLInterface = new GLInterface(this);
		// Set mIsPhysWindowed BEFORE InitGLInterface so it gets the correct value
		mIsPhysWindowed = mIsWindowed;
		InitGLInterface();
	}

	bool isActive = mActive;
	mActive = !!(SDL_GetWindowFlags((SDL_Window*)mWindow) & SDL_WINDOW_INPUT_FOCUS);

	mPhysMinimized = false;
	if (mMinimized)
	{
		if (mMuteOnLostFocus)
			Unmute(true);

		mMinimized = false;
		isActive = mActive; // set this here so we don't call RehupFocus again.
		RehupFocus();
	}

	if (isActive != mActive)
		RehupFocus();

	ReInitImages();

	mWidgetManager->mImage = mGLInterface->GetScreenImage();
	mWidgetManager->MarkAllDirty();

	mGLInterface->UpdateViewport();
	mWidgetManager->Resize(mScreenBounds, mGLInterface->mPresentationRect);
}