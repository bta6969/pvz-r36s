#include <SDL.h>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>

#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

#include <glm/glm.hpp>
#include <glm/ext.hpp>

#include "graphics/GLInterface.h"
#include "graphics/GLImage.h"
#include "SexyAppBase.h"
#include "misc/AutoCrit.h"
#include "misc/CritSect.h"
#include "graphics/Graphics.h"
#include "graphics/MemoryImage.h"
#include "widget/WidgetManager.h"
// GLPlatform.h includes glad/gles2.h which conflicts with GLES2/gl2.h
// We need the macro definitions from GLPlatform.h but not the header include
// So we define them here instead
#define GLSL_VERT_MACROS \
	"#define VERT_IN attribute\n" \
	"#define V2F varying\n"

#define GLSL_FRAG_MACROS \
	"#define V2F varying\n" \
	"#define FRAG_OUT gl_FragColor\n" \
	"#define TEX2D texture2D\n"

extern bool gDesktopGLFallback;
// DDInterface::RESULT_OK is defined in graphics/unused/DDInterface.h
// Since we're using GLInterface (not DDInterface), define the constant here
#define DDINTERFACE_RESULT_OK 0

#define MAX_VERTICES 16384
#define GetColorFromTriVertex(theVertex, theColor) (theVertex.color?theVertex.color:theColor)

using namespace Sexy;

// GLES2 function pointers - loaded via SDL_GL_GetProcAddress
// Using 'gles_' prefix to avoid conflict with GLES2 header declarations
static void (*glesGenBuffers)(GLsizei, GLuint*) = nullptr;
static void (*glesBindBuffer)(GLenum, GLuint) = nullptr;
static void (*glesBufferData)(GLenum, GLsizeiptr, const void*, GLenum) = nullptr;
static void (*glesVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) = nullptr;
static void (*glesEnableVertexAttribArray)(GLuint) = nullptr;
static void (*glesDrawArrays)(GLenum, GLint, GLsizei) = nullptr;
static void (*glesDeleteTextures)(GLsizei, const GLuint*) = nullptr;
static void (*glesGenTextures)(GLsizei, GLuint*) = nullptr;
static void (*glesBindTexture)(GLenum, GLuint) = nullptr;
static void (*glesTexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*) = nullptr;
static void (*glesTexSubImage2D)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*) = nullptr;
static void (*glesTexParameteri)(GLenum, GLenum, GLint) = nullptr;
static void (*glesEnable)(GLenum) = nullptr;
static void (*glesDisable)(GLenum) = nullptr;
static void (*glesBlendFunc)(GLenum, GLenum) = nullptr;
static void (*glesClearColor)(GLfloat, GLfloat, GLfloat, GLfloat) = nullptr;
static void (*glesClear)(GLbitfield) = nullptr;
static void (*glesViewport)(GLint, GLint, GLsizei, GLsizei) = nullptr;
static void (*glesGetIntegerv)(GLenum, GLint*) = nullptr;
static GLenum (*glesGetError)() = nullptr;
static void (*glesActiveTexture)(GLenum) = nullptr;
static void (*glesUniform1i)(GLint, GLint) = nullptr;
static void (*glesUniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat*) = nullptr;
static GLuint (*glesCreateShader)(GLenum) = nullptr;
static void (*glesShaderSource)(GLuint, GLsizei, const GLchar* const*, const GLint*) = nullptr;
static void (*glesCompileShader)(GLuint) = nullptr;
static void (*glesGetShaderiv)(GLuint, GLenum, GLint*) = nullptr;
static void (*glesGetShaderInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*) = nullptr;
static GLuint (*glesCreateProgram)() = nullptr;
static void (*glesAttachShader)(GLuint, GLuint) = nullptr;
static void (*glesLinkProgram)(GLuint) = nullptr;
static void (*glesGetProgramiv)(GLuint, GLenum, GLint*) = nullptr;
static void (*glesGetProgramInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*) = nullptr;
static void (*glesValidateProgram)(GLuint) = nullptr;
static void (*glesDeleteShader)(GLuint) = nullptr;
static void (*glesUseProgram)(GLuint) = nullptr;
static void (*glesDetachShader)(GLuint, GLuint) = nullptr;
static void (*glesBindAttribLocation)(GLuint, GLuint, const GLchar*) = nullptr;
static GLint (*glesGetUniformLocation)(GLuint, const GLchar*) = nullptr;
static void (*glesGetActiveUniform)(GLuint, GLuint, GLsizei, GLsizei*, GLint*, GLenum*, GLchar*) = nullptr;
static void (*glesGetActiveAttrib)(GLuint, GLuint, GLsizei, GLsizei*, GLint*, GLenum*, GLchar*) = nullptr;
static GLint (*glesGetAttribLocation)(GLuint, const GLchar*) = nullptr;

static void LoadGLES2Functions();
static void EnsureGLES2FunctionsLoaded(GLInterface* glInterface);

static void LoadGLES2Functions()
{
    glesGenBuffers = (void(*)(GLsizei, GLuint*))SDL_GL_GetProcAddress("glGenBuffers");
    glesBindBuffer = (void(*)(GLenum, GLuint))SDL_GL_GetProcAddress("glBindBuffer");
    glesBufferData = (void(*)(GLenum, GLsizeiptr, const void*, GLenum))SDL_GL_GetProcAddress("glBufferData");
    glesVertexAttribPointer = (void(*)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*))SDL_GL_GetProcAddress("glVertexAttribPointer");
    glesEnableVertexAttribArray = (void(*)(GLuint))SDL_GL_GetProcAddress("glEnableVertexAttribArray");
    glesDrawArrays = (void(*)(GLenum, GLint, GLsizei))SDL_GL_GetProcAddress("glDrawArrays");
    glesDeleteTextures = (void(*)(GLsizei, const GLuint*))SDL_GL_GetProcAddress("glDeleteTextures");
    glesGenTextures = (void(*)(GLsizei, GLuint*))SDL_GL_GetProcAddress("glGenTextures");
    glesBindTexture = (void(*)(GLenum, GLuint))SDL_GL_GetProcAddress("glBindTexture");
    glesTexImage2D = (void(*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*))SDL_GL_GetProcAddress("glTexImage2D");
    glesTexSubImage2D = (void(*)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*))SDL_GL_GetProcAddress("glTexSubImage2D");
    glesTexParameteri = (void(*)(GLenum, GLenum, GLint))SDL_GL_GetProcAddress("glTexParameteri");
    glesEnable = (void(*)(GLenum))SDL_GL_GetProcAddress("glEnable");
    glesDisable = (void(*)(GLenum))SDL_GL_GetProcAddress("glDisable");
    glesBlendFunc = (void(*)(GLenum, GLenum))SDL_GL_GetProcAddress("glBlendFunc");
    glesClearColor = (void(*)(GLfloat, GLfloat, GLfloat, GLfloat))SDL_GL_GetProcAddress("glClearColor");
    glesClear = (void(*)(GLbitfield))SDL_GL_GetProcAddress("glClear");
    glesViewport = (void(*)(GLint, GLint, GLsizei, GLsizei))SDL_GL_GetProcAddress("glViewport");
    glesGetIntegerv = (void(*)(GLenum, GLint*))SDL_GL_GetProcAddress("glGetIntegerv");
    glesGetError = (GLenum(*)())SDL_GL_GetProcAddress("glGetError");
    glesActiveTexture = (void(*)(GLenum))SDL_GL_GetProcAddress("glActiveTexture");
    glesUniform1i = (void(*)(GLint, GLint))SDL_GL_GetProcAddress("glUniform1i");
    glesUniformMatrix4fv = (void(*)(GLint, GLsizei, GLboolean, const GLfloat*))SDL_GL_GetProcAddress("glUniformMatrix4fv");
    glesCreateShader = (GLuint(*)(GLenum))SDL_GL_GetProcAddress("glCreateShader");
    glesShaderSource = (void(*)(GLuint, GLsizei, const GLchar* const*, const GLint*))SDL_GL_GetProcAddress("glShaderSource");
    glesCompileShader = (void(*)(GLuint))SDL_GL_GetProcAddress("glCompileShader");
    glesGetShaderiv = (void(*)(GLuint, GLenum, GLint*))SDL_GL_GetProcAddress("glGetShaderiv");
    glesGetShaderInfoLog = (void(*)(GLuint, GLsizei, GLsizei*, GLchar*))SDL_GL_GetProcAddress("glGetShaderInfoLog");
    glesCreateProgram = (GLuint(*)())SDL_GL_GetProcAddress("glCreateProgram");
    glesAttachShader = (void(*)(GLuint, GLuint))SDL_GL_GetProcAddress("glAttachShader");
    glesLinkProgram = (void(*)(GLuint))SDL_GL_GetProcAddress("glLinkProgram");
    glesGetProgramiv = (void(*)(GLuint, GLenum, GLint*))SDL_GL_GetProcAddress("glGetProgramiv");
    glesGetProgramInfoLog = (void(*)(GLuint, GLsizei, GLsizei*, GLchar*))SDL_GL_GetProcAddress("glGetProgramInfoLog");
    glesValidateProgram = (void(*)(GLuint))SDL_GL_GetProcAddress("glValidateProgram");
    glesDeleteShader = (void(*)(GLuint))SDL_GL_GetProcAddress("glDeleteShader");
    glesUseProgram = (void(*)(GLuint))SDL_GL_GetProcAddress("glUseProgram");
    glesDetachShader = (void(*)(GLuint, GLuint))SDL_GL_GetProcAddress("glDetachShader");
    glesBindAttribLocation = (void(*)(GLuint, GLuint, const GLchar*))SDL_GL_GetProcAddress("glBindAttribLocation");
    glesGetUniformLocation = (GLint(*)(GLuint, const GLchar*))SDL_GL_GetProcAddress("glGetUniformLocation");
    glesGetActiveUniform = (void(*)(GLuint, GLuint, GLsizei, GLsizei*, GLint*, GLenum*, GLchar*))SDL_GL_GetProcAddress("glGetActiveUniform");
    glesGetActiveAttrib = (void(*)(GLuint, GLuint, GLsizei, GLsizei*, GLint*, GLenum*, GLchar*))SDL_GL_GetProcAddress("glGetActiveAttrib");
    glesGetAttribLocation = (GLint(*)(GLuint, const GLchar*))SDL_GL_GetProcAddress("glGetAttribLocation");

    printf("  LoadGLES2Functions: glesCreateShader=%p, glesCreateProgram=%p\n", glesCreateShader, glesCreateProgram);
    fflush(stdout);
}

static int gMinTextureWidth;
static int gMinTextureHeight;
static int gMaxTextureWidth;
static int gMaxTextureHeight;
static int gSupportedPixelFormats;
static bool gTextureSizeMustBePow2;
static int MAX_TEXTURE_SIZE;
static bool gLinearFilter = false;
bool gDesktopGLFallback = false;

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static int gFrameCount = 0;
static const bool gGLVerbose = getenv("PVZ_GLVERBOSE") != NULL;
static const bool gGLProfile = getenv("PVZ_PROFILE") != NULL;
namespace Sexy { extern bool gHideSoftCursor; extern bool gNavHighlight; extern Rect gNavHighlightRect; } // modo joystick (Input.cpp / GamepadNav.cpp)
static int gDrawCount = 0;
static int gBltCount = 0;
static bool gGLES2FunctionsLoaded = false;
static bool gShaderInitialized = false;

static GLVertex* gVertices;
static int gNumVertices;
static GLenum gVertexMode;
static GLuint gProgram;
static GLuint gVbo;
static GLint gUfViewMtx, gUfProjMtx, gUfTexture, gUfUseTexture, gUfPremul;

// ---------------------------------------------------------------------------
// Batcher (R36S): antes cada sprite/letra hacia glBufferData + glDrawArrays propio
// (>1000 por cuadro en pantallas con mucho texto -> ~110 ms por cuadro en Mali-G31).
// Ahora las primitivas se convierten a GL_TRIANGLES y se acumulan mientras el estado
// (textura, UseTexture, blend, filtro) no cambie. El estado de dibujo es "deseado"
// (gWant*) y se aplica recien al emitir el lote en GfxFlushBatch().
// ---------------------------------------------------------------------------
static GLuint gWantTex = 0;
static int gWantUseTex = 0;
static GLenum gWantSrc = GL_SRC_ALPHA, gWantDst = GL_ONE_MINUS_SRC_ALPHA;

// R36S: los modos normal (SRC_ALPHA, 1-SRC_ALPHA) y aditivo (SRC_ALPHA, ONE) se dibujan con el mismo
// blend premultiplicado (ONE, 1-SRC_ALPHA): el shader multiplica rgb por alfa y, si el vertice es aditivo
// (position.z = 1), deja alfa en 0 -> dst + rgb*a. Asi alternar normal/aditivo (zombies congelados o
// hipnotizados, brillos) ya no corta el lote. Resultado en pantalla identico.
struct GfxState
{
	GLuint mTex; int mUseTex; GLenum mSrc, mDst; bool mLinear; int mPremul;
	bool operator==(const GfxState& o) const { return mTex == o.mTex && mUseTex == o.mUseTex && mSrc == o.mSrc && mDst == o.mDst && mLinear == o.mLinear && mPremul == o.mPremul; }
};
static GfxState gBatchState;                 // estado de los vertices acumulados
static GLuint gAppliedTex = 0xFFFFFFFF;      // lo que GL tiene realmente (cache para evitar llamadas)
static int gAppliedUseTex = -1;
static int gAppliedPremul = -1;
static GLenum gAppliedSrc = 0, gAppliedDst = 0;
static GLuint aFilterTex = 0xFFFFFFFF;      // ultima textura a la que se le aplico filtro
static bool aFilterLinear = false;

static GLVertex* gPrim;                      // primitiva en construccion (entre GfxBegin y GfxEnd)
static int gPrimCount;

static const bool gNoPremul = getenv("PVZ_NOPREMUL") != NULL; // diagnostico A/B
static inline bool GfxWantPremul() { return !gNoPremul && gWantSrc == GL_SRC_ALPHA && (gWantDst == GL_ONE_MINUS_SRC_ALPHA || gWantDst == GL_ONE); }
static inline GfxState GfxCurrentState()
{
	if (GfxWantPremul())
	{
		GfxState aState = { gWantUseTex ? gWantTex : 0, gWantUseTex, GL_ONE, GL_ONE_MINUS_SRC_ALPHA, gLinearFilter, 1 };
		return aState;
	}
	GfxState aState = { gWantUseTex ? gWantTex : 0, gWantUseTex, gWantSrc, gWantDst, gLinearFilter, 0 };
	return aState;
}

static void GfxApplyState(const GfxState& theState)
{
	if (theState.mUseTex != gAppliedUseTex) { glesUniform1i(gUfUseTexture, theState.mUseTex); gAppliedUseTex = theState.mUseTex; }
	if (theState.mPremul != gAppliedPremul) { glesUniform1i(gUfPremul, theState.mPremul); gAppliedPremul = theState.mPremul; }
	if (theState.mSrc != gAppliedSrc || theState.mDst != gAppliedDst) { glesBlendFunc(theState.mSrc, theState.mDst); gAppliedSrc = theState.mSrc; gAppliedDst = theState.mDst; }
	if (theState.mUseTex)
	{
		if (theState.mTex != gAppliedTex) { glesBindTexture(GL_TEXTURE_2D, theState.mTex); gAppliedTex = theState.mTex; }
		if (theState.mTex != aFilterTex || theState.mLinear != aFilterLinear)
		{
			GLint aFilter = theState.mLinear ? GL_LINEAR : GL_NEAREST;
			glesTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, aFilter);
			glesTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, aFilter);
			aFilterTex = theState.mTex; aFilterLinear = theState.mLinear;
		}
	}
}

static void GfxDrawRaw(GLenum theMode, const GLVertex* theVerts, int theCount)
{
	glesBindBuffer(GL_ARRAY_BUFFER, gVbo);
	glesBufferData(GL_ARRAY_BUFFER, sizeof(GLVertex) * theCount, theVerts, GL_DYNAMIC_DRAW);
	glesDrawArrays(theMode, 0, theCount);
	gDrawCount++;
}

static void GfxFlushBatch()
{
	if (gNumVertices == 0) return;
	GfxApplyState(gBatchState);
	GfxDrawRaw(GL_TRIANGLES, gVertices, gNumVertices);
	gNumVertices = 0;
}

// Para subir/borrar texturas: vaciar el lote y enlazar de verdad
static void GfxRawBindTexture(GLuint theTex)
{
	GfxFlushBatch();
	glesBindTexture(GL_TEXTURE_2D, theTex);
	gAppliedTex = theTex;
	aFilterTex = 0xFFFFFFFF; // la subida fija el filtro de esta textura por su cuenta
}

static inline void BatchBindTexture(GLuint theTex) { gWantTex = theTex; }
static inline void BatchUseTexture(int theUse) { gWantUseTex = theUse; }
static inline void BatchBlendFunc(GLenum theSrc, GLenum theDst) { gWantSrc = theSrc; gWantDst = theDst; }

static void GfxBegin(GLenum vertexMode)
{
	if (gVertexMode != (GLenum)-1) return;
	gVertexMode = vertexMode;
	gPrimCount = 0;
}

static void GfxEnd()
{
	if (gVertexMode == (GLenum)-1) return;
	GLenum aMode = gVertexMode;
	gVertexMode = (GLenum)-1;
	int n = gPrimCount;
	gPrimCount = 0;

	int aTris;
	if (aMode == GL_TRIANGLES) aTris = n / 3;
	else if (aMode == GL_TRIANGLE_STRIP || aMode == GL_TRIANGLE_FAN) aTris = n >= 3 ? n - 2 : 0;
	else aTris = -1; // lineas/puntos: se dibujan directo

	GfxState aState = GfxCurrentState();
	// flag aditivo por vertice (position.z): solo cuenta con blend premultiplicado
	float aAddFlag = (aState.mPremul && gWantDst == GL_ONE) ? 1.0f : 0.0f;
	for (int i = 0; i < n; i++) gPrim[i].sz = aAddFlag;
	if (aTris < 0 || aTris * 3 > MAX_VERTICES)
	{
		GfxFlushBatch();
		GfxApplyState(aState);
		if (n > 0) GfxDrawRaw(aMode, gPrim, n);
		return;
	}
	if (aTris == 0) return;

	if (gNumVertices > 0 && (!(aState == gBatchState) || gNumVertices + aTris * 3 > MAX_VERTICES))
		GfxFlushBatch();
	gBatchState = aState;

	GLVertex* aOut = gVertices + gNumVertices;
	if (aMode == GL_TRIANGLES)
		memcpy(aOut, gPrim, sizeof(GLVertex) * aTris * 3);
	else if (aMode == GL_TRIANGLE_STRIP)
		for (int i = 0; i < aTris; i++) { *aOut++ = gPrim[i]; *aOut++ = gPrim[i + 1]; *aOut++ = gPrim[i + 2]; }
	else
		for (int i = 0; i < aTris; i++) { *aOut++ = gPrim[0]; *aOut++ = gPrim[i + 1]; *aOut++ = gPrim[i + 2]; }
	gNumVertices += aTris * 3;
	static const bool aNoBatch = getenv("PVZ_NOBATCH") != NULL; // diagnostico A/B
	if (aNoBatch) GfxFlushBatch();
}

static void GfxAddVertices(const GLVertex *arr, int arrCount)
{
	if (gVertexMode == (GLenum)-1) return;

	if (gPrimCount + arrCount > MAX_VERTICES)
	{
		GLenum oldMode = gVertexMode;
		GfxEnd();
		GfxBegin(oldMode);
	}
	memcpy(gPrim + gPrimCount, arr, sizeof(GLVertex) * std::min(arrCount, MAX_VERTICES));
	gPrimCount += std::min(arrCount, MAX_VERTICES);
}

static void GfxAddVertices(VertexList &arr)
{
	if (gVertexMode == (GLenum)-1) return;

	if (gPrimCount + (int)arr.size() > MAX_VERTICES)
	{
		GLenum oldMode = gVertexMode;
		GfxEnd();
		GfxBegin(oldMode);
	}

	for (int i = 0; i < (int)arr.size() && gPrimCount < MAX_VERTICES; i++)
		gPrim[gPrimCount++] = arr[i];
}

static void GfxAddVertices(const TriVertex arr[][3], int arrCount, unsigned int theColor, float tx, float ty, float aMaxTotalU, float aMaxTotalV)
{
	if (gVertexMode == (GLenum)-1) return;

	for (int aTriangleNum=0; aTriangleNum < arrCount; aTriangleNum++)
	{
		if (gPrimCount + 3 > MAX_VERTICES)
		{
			GLenum oldMode = gVertexMode;
			GfxEnd();
			GfxBegin(oldMode);
		}

		TriVertex* aTriVerts = (TriVertex*) arr[aTriangleNum];

		for (int i = 0; i < 3; i++)
		{
			GLVertex& v = gPrim[gPrimCount+i];
			v.sx = aTriVerts[i].x + tx;
			v.sy = aTriVerts[i].y + ty;
			v.sz = 0;
			v.color = GetColorFromTriVertex(aTriVerts[i], theColor);
			v.tu = aTriVerts[i].u * aMaxTotalU;
			v.tv = aTriVerts[i].v * aMaxTotalV;
		}

		gPrimCount += 3;
	}
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static const char *SHADER_CODE =
"V2F vec4 v_color;\n"
"V2F vec2 v_uv;\n"
"V2F float v_add;\n"
"\n"
"#ifdef VERTEX\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"VERT_IN vec3 position;\n"
"VERT_IN vec4 color;\n"
"VERT_IN vec2 uv;\n"
"void main()\n"
"{\n"
"    v_color = color;\n"
"    v_uv = uv;\n"
"    v_add = position.z;\n"
"    gl_Position = projection * view * vec4( position.xy, 0., 1. );\n"
"}\n"
"#endif\n"
"\n"
"#ifdef FRAGMENT\n"
"uniform sampler2D TextureSamp;\n"
"uniform int UseTexture;\n"
"uniform int Premul;\n"
"void main() \n"
"{\n"
"    vec4 c;\n"
"    if (UseTexture == 1)\n"
"        c = TEX2D(TextureSamp, v_uv) * v_color;\n"
"    else\n"
"        c = v_color;\n"
"    if (Premul == 1)\n"
"        c = vec4(c.rgb * c.a, c.a * (1.0 - v_add));\n"
"    FRAG_OUT = c;\n"
"}\n"
"#endif";

static GLuint shaderCompile(const char *src, uint32_t srcLen, GLenum type)
{
	// GLSL ES 1.00 for native ES contexts; GLSL 1.20 for desktop GL fallback.
	const char *versionLine = gDesktopGLFallback
		? "#version 120\n"
		: "#version 100\nprecision highp float;\n"; // R36S: con mediump (fp16) los uv daban lineas en la diagonal de los quads

	const char *macros = (type == GL_VERTEX_SHADER)
		? GLSL_VERT_MACROS "#define VERTEX\n"
		: GLSL_FRAG_MACROS "#define FRAGMENT\n";

	const GLchar *strings[3]  = { versionLine, macros, src };
	GLint         lengths[3]  = { (GLint)strlen(versionLine), (GLint)strlen(macros), (GLint)srcLen };

	GLuint shader = glesCreateShader(type);
	if (shader == 0) {
		fprintf(stderr, "=== MY_CODE_ERROR [%s] glesCreateShader returned 0 ===\n", (type == GL_VERTEX_SHADER) ? "VERTEX" : "FRAGMENT");
		fflush(stderr);
		exit(1);
	}

	glesShaderSource(shader, 3, strings, lengths);
	glesCompileShader(shader);

	GLint ok;
	glesGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
	if (!ok)
	{
		GLint logLen;
		glesGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
		char *log = (char*)malloc(logLen + 1);
		if (log)
		{
			glesGetShaderInfoLog(shader, logLen, &logLen, log);
			log[logLen] = '\0';
			fprintf(stderr, "Shader error: %s\n%s%s%s", log, strings[0], strings[1], strings[2]);
			fflush(stderr);
			free(log);
		}
		glesDeleteShader(shader);
		exit(1);
	}

	const char* shaderTypeStr = (type == GL_VERTEX_SHADER) ? "VERTEX" : "FRAGMENT";
	fprintf(stderr, "=== MY_CODE_SUCCESS [%s] compiled OK, shader=%u ===\n", shaderTypeStr, shader);
	fflush(stderr);

	return shader;
}

static GLuint shaderLoad(const char *shaderContents)
{
    GLuint vert = shaderCompile(shaderContents, strlen(shaderContents), GL_VERTEX_SHADER);
    GLuint frag = shaderCompile(shaderContents, strlen(shaderContents), GL_FRAGMENT_SHADER);

    printf("  shaderLoad: vert=%u, frag=%u\n", vert, frag);
    fflush(stdout);

    GLuint ref = glesCreateProgram();
    if (ref == 0) {
        fprintf(stderr, "=== MY_CODE_ERROR [PROGRAM] glesCreateProgram returned 0 ===\n");
        fflush(stderr);
        exit(1);
    }

    glesAttachShader(ref, vert);
    glesAttachShader(ref, frag);

    const char *attribs[] = {"position", "color", "uv"};
    for (int i=0; i<3; i++)
        glesBindAttribLocation(ref, i, attribs[i]);

    glesLinkProgram(ref);

    // Check link status
    GLint isLinked;
    glesGetProgramiv(ref, GL_LINK_STATUS, &isLinked);
    if (!isLinked)
    {
        GLint maxLength;
        glesGetProgramiv(ref, GL_INFO_LOG_LENGTH, &maxLength);
        if (maxLength > 0)
        {
            char *log = (char*)malloc(maxLength + 1);
            if (log)
            {
                memset(log, 0, maxLength + 1);
                GLint actualLength;
                glesGetProgramInfoLog(ref, maxLength, &actualLength, log);
                fprintf(stderr, "=== MY_CODE_ERROR [LINK] log: '%s' ===\n", log);
                fflush(stderr);
                free(log);
            }
        }
        exit(1);
    }

    printf("  shaderLoad: program=%u linked successfully\n", ref);
    fflush(stdout);

    glesDetachShader(ref, vert);
    glesDetachShader(ref, frag);

    return ref;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static void CopyImageToTexture8888(MemoryImage *theImage, int offx, int offy, int theWidth, int theHeight, int theDestPitch, int theDestHeight, bool rightPad, bool bottomPad, bool create)
{
	uint32_t *aDest = new uint32_t[theDestPitch * theDestHeight](); // relleno en 0 (transparente)

	if (theImage->mColorTable == NULL)
	{
		uint32_t *srcRow = (uint32_t*)theImage->GetBits() + offy * theImage->GetWidth() + offx;
		uint32_t *dstRow = aDest;

		for(int y=0; y<theHeight; y++)
		{
			uint32_t *src = srcRow;
			uint32_t *dst = dstRow;
			for(int x=0; x<theWidth; x++)
			{
				uint32_t aPixel = *src++;
				*dst++ = (aPixel & 0xFF00FF00) | ((aPixel >> 16) & 0xFF) | ((aPixel & 0xFF) << 16);
			}

			if (rightPad)
				*dst = *(dst-1);

			srcRow += theImage->GetWidth();
			dstRow += theDestPitch;
		}
	}
	else // palette
	{
		uint8_t *srcRow = (uint8_t*)theImage->mColorIndices + offy * theImage->GetWidth() + offx;
		uint32_t *dstRow = aDest;
		uint32_t *palette = (uint32_t*)theImage->mColorTable;

		for(int y=0; y<theHeight; y++)
		{
			uint8_t *src = srcRow;
			uint32_t *dst = dstRow;
			for(int x=0; x<theWidth; x++)
			{
				uint32_t aPixel = palette[*src++];
				*dst++ = (aPixel & 0xFF00FF00) | ((aPixel >> 16) & 0xFF) | ((aPixel & 0xFF) << 16);
			}

			if (rightPad)
				*dst = *(dst-1);

			srcRow += theImage->GetWidth();
			dstRow += theDestPitch;
		}
	}

	if (bottomPad)
	{
		uint32_t *dstrow = aDest + (theDestPitch*theHeight);
		memcpy(dstrow, dstrow-theDestPitch, theDestPitch*sizeof(*dstrow)); // repetir la ultima fila (filtrado lineal)
	}

	if (create)
		glesTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, theDestPitch, theDestHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, aDest);
	else
		glesTexSubImage2D(GL_TEXTURE_2D, 0, offx, offy, theDestPitch, theDestHeight, GL_RGBA, GL_UNSIGNED_BYTE, aDest);

	delete[] aDest;
}

static void CopyImageToTexture4444(MemoryImage *theImage, int offx, int offy, int theWidth, int theHeight, int theDestPitch, int theDestHeight, bool rightPad, bool bottomPad, bool create)
{
	uint16_t *aDest = new uint16_t[theDestPitch * theDestHeight](); // relleno en 0 (transparente)

	if (theImage->mColorTable == NULL)
	{
		uint32_t *srcRow = (uint32_t*)theImage->GetBits() + offy * theImage->GetWidth() + offx;
		uint16_t *dstRow = aDest;

		for(int y=0; y<theHeight; y++)
		{
			uint32_t *src = srcRow;
			uint16_t *dst = dstRow;
			for(int x=0; x<theWidth; x++)
			{
				uint32_t aPixel = *src++;
				*dst++ = ((aPixel>>8)&0xF000) | ((aPixel>>4)&0x0F00) | (aPixel&0x00F0) | ((aPixel>>28)&0x000F);
			}

			if (rightPad)
				*dst = *(dst-1);

			srcRow += theImage->GetWidth();
			dstRow += theDestPitch;
		}
	}
	else // palette
	{
		uint8_t *srcRow = (uint8_t*)theImage->mColorIndices + offy * theImage->GetWidth() + offx;
		uint16_t *dstRow = aDest;
		uint32_t *palette = (uint32_t*)theImage->mColorTable;

		for(int y=0; y<theHeight; y++)
		{
			uint8_t *src = srcRow;
			uint16_t *dst = dstRow;
			for(int x=0; x<theWidth; x++)
			{
				uint32_t aPixel = palette[*src++];
				*dst++ = ((aPixel>>8)&0xF000) | ((aPixel>>4)&0x0F00) | (aPixel&0x00F0) | ((aPixel>>28)&0x000F);
			}

			if (rightPad)
				*dst = *(dst-1);

			srcRow += theImage->GetWidth();
			dstRow += theDestPitch;
		}
	}

	if (bottomPad)
	{
		uint16_t *dstrow = aDest + (theDestPitch*theHeight);
		memcpy(dstrow, dstrow-theDestPitch, theDestPitch*sizeof(*dstrow)); // repetir la ultima fila (filtrado lineal)
	}

	if (create)
		glesTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, theDestPitch, theDestHeight, 0, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, aDest);
	else
		glesTexSubImage2D(GL_TEXTURE_2D, 0, offx, offy, theDestPitch, theDestHeight, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, aDest);

	delete[] aDest;
}

static void CopyImageToTexture565(MemoryImage *theImage, int offx, int offy, int theWidth, int theHeight, int theDestPitch, int theDestHeight, bool rightPad, bool bottomPad, bool create)
{
	uint16_t *aDest = new uint16_t[theDestPitch * theDestHeight](); // relleno en 0 (transparente)

	if (theImage->mColorTable == NULL)
	{
		uint32_t *srcRow = (uint32_t*)theImage->GetBits() + offy * theImage->GetWidth() + offx;
		uint16_t *dstRow = aDest;

		for(int y=0; y<theHeight; y++)
		{
			uint32_t *src = srcRow;
			uint16_t *dst = dstRow;
			for(int x=0; x<theWidth; x++)
			{
				uint32_t aPixel = *src++;
				*dst++ = ((aPixel>>8)&0xF800) | ((aPixel>>5)&0x07E0) | ((aPixel>>3)&0x001F);
			}

			if (rightPad)
				*dst = *(dst-1);

			srcRow += theImage->GetWidth();
			dstRow += theDestPitch;
		}
	}
	else
	{
		uint8_t *srcRow = (uint8_t*)theImage->mColorIndices + offy * theImage->GetWidth() + offx;
		uint16_t *dstRow = aDest;
		uint32_t *palette = (uint32_t*)theImage->mColorTable;

		for(int y=0; y<theHeight; y++)
		{
			uint8_t *src = srcRow;
			uint16_t *dst = dstRow;
			for(int x=0; x<theWidth; x++)
			{
				uint32_t aPixel = palette[*src++];
				*dst++ = ((aPixel>>8)&0xF800) | ((aPixel>>5)&0x07E0) | ((aPixel>>3)&0x001F);
			}

			if (rightPad)
				*dst = *(dst-1);

			srcRow += theImage->GetWidth();
			dstRow += theDestPitch;
		}
	}

	if (bottomPad)
	{
		uint16_t *dstrow = aDest + (theDestPitch*theHeight);
		memcpy(dstrow, dstrow-theDestPitch, theDestPitch*sizeof(*dstrow)); // repetir la ultima fila (filtrado lineal)
	}

	if (create)
		glesTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, theDestPitch, theDestHeight, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, aDest);
	else
		glesTexSubImage2D(GL_TEXTURE_2D, 0, offx, offy, theDestPitch, theDestHeight, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, aDest);

	delete[] aDest;
}

static void CopyImageToTexturePalette8(MemoryImage *theImage, int offx, int offy, int theWidth, int theHeight, int theDestPitch, int theDestHeight, bool rightPad, bool bottomPad, bool create)
{
	printf("PALETTE %d %d - %d %d - %d %d\n", offx, offy, theWidth, theHeight, theDestPitch, theDestHeight);
	fflush(stdout);

	uint32_t *aDest = new uint32_t[theDestPitch * theDestHeight](); // relleno en 0 (transparente)

	uint8_t *srcRow = (uint8_t*)theImage->mColorIndices + offy * theImage->GetWidth() + offx;
	uint32_t *dstRow = aDest;
	uint16_t *palette = (uint16_t*)theImage->mColorTable;

	for(int y=0; y<theHeight; y++)
	{
		uint8_t *src = srcRow;
		uint32_t *dst = dstRow;
		for(int x=0; x<theWidth; x++)
		{
			uint32_t aPixel = palette[*src++];
			*dst++ = (aPixel&0xFF00FF00) | ((aPixel>>16)&0xFF) | ((aPixel<<16)&0xFF0000);
		}

		if (rightPad) 
			*dst = *(dst-1);

		srcRow += theImage->GetWidth();
		dstRow += theDestPitch;
	}

	if (bottomPad)
	{
		uint32_t *dstrow = aDest + (theDestPitch*theHeight);
		memcpy(dstrow, dstrow-theDestPitch, theDestPitch*sizeof(*dstrow)); // repetir la ultima fila (filtrado lineal)
	}

	if (create)
		glesTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, theDestPitch, theDestHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, aDest);
	else
		glesTexSubImage2D(GL_TEXTURE_2D, 0, offx, offy, theDestPitch, theDestHeight, GL_RGBA, GL_UNSIGNED_BYTE, aDest);

	delete[] aDest;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
GLuint gDbgLastTex = 0;
static void CopyImageToTexture(MemoryImage *theImage, int offx, int offy, int texWidth, int texHeight, PixelFormat theFormat, bool create)
{
	glesTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (gLinearFilter) ? GL_LINEAR : GL_NEAREST);
	glesTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (gLinearFilter) ? GL_LINEAR : GL_NEAREST);

	glesTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glesTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	int aWidth = std::min(texWidth,(theImage->GetWidth()-offx));
	int aHeight = std::min(texHeight,(theImage->GetHeight()-offy));

	bool rightPad = aWidth<texWidth;
	bool bottomPad = aHeight<texHeight;

	if (getenv("PVZ_GLDEBUG"))
	{
		static int aUploadLog = 0;
		if (aUploadLog < 40)
		{
			aUploadLog++;
			uint32_t aMid = 0, aNonZero = 0;
			uint32_t* aBits = theImage->mColorTable ? NULL : (uint32_t*)theImage->GetBits();
			if (aBits)
			{
				aMid = aBits[(theImage->GetHeight()/2) * theImage->GetWidth() + theImage->GetWidth()/2];
				for (int k = 0; k < theImage->GetWidth() * theImage->GetHeight(); k++) if (aBits[k]) aNonZero++;
			}
			GLint aBound = 0; glesGetIntegerv(GL_TEXTURE_BINDING_2D, &aBound);
			SDL_Log("MY_CODE_TEXUP: img=%p %dx%d fmt=%d tex=%dx%d off=%d,%d create=%d bound=%d palette=%d mid=0x%08X nonzero=%u ctx=%p err=0x%X",
				theImage, theImage->GetWidth(), theImage->GetHeight(), (int)theFormat, texWidth, texHeight, offx, offy, create, aBound,
				theImage->mColorTable != NULL, aMid, aNonZero, SDL_GL_GetCurrentContext(), glesGetError());
		}
	}

	if(aWidth>0 && aHeight>0)
	{
		switch (theFormat)
		{
			case PixelFormat_A8R8G8B8:	CopyImageToTexture8888(theImage, offx, offy, aWidth, aHeight, texWidth, texHeight, rightPad, bottomPad, create); break;
			case PixelFormat_A4R4G4B4:	CopyImageToTexture4444(theImage, offx, offy, aWidth, aHeight, texWidth, texHeight, rightPad, bottomPad, create); break;
			case PixelFormat_R5G6B5:	CopyImageToTexture565(theImage, offx, offy, aWidth, aHeight, texWidth, texHeight, rightPad, bottomPad, create); break;
			case PixelFormat_Palette8:	CopyImageToTexturePalette8(theImage, offx, offy, aWidth, aHeight, texWidth, texHeight, rightPad, bottomPad, create); break;
			case PixelFormat_Unknown: break;
		}
		if (getenv("PVZ_GLDEBUG")) { static int aE=0; GLenum aErr=glesGetError(); if (aErr || aE<5) { aE++; SDL_Log("MY_CODE_TEXUP: post-upload err=0x%X fmt=%d %dx%d", aErr, (int)theFormat, texWidth, texHeight);} }
	}
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static int GetClosestPowerOf2Above(int theNum)
{
	int aPower2 = 1;
	while (aPower2 < theNum)
		aPower2<<=1;
	return aPower2;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static bool IsPowerOf2(int theNum)
{
	int aNumBits = 0;
	while (theNum>0)
	{
		aNumBits += theNum&1;
		theNum >>= 1;
	}

	return aNumBits==1;
}
///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static void GetBestTextureDimensions(int &theWidth, int &theHeight, bool isEdge, bool usePow2, uint32_t theImageFlags)
{
//	theImageFlags = D3DImageFlag_MinimizeNumSubdivisions;
	if (theImageFlags & D3DImageFlag_Use64By64Subdivisions)
	{
		theWidth = theHeight = 64;
		return;
	}

	static int* aGoodTextureSize;
	static bool haveInited = false;
	if (!haveInited)
	{
		haveInited = true;
		// Cap MAX_TEXTURE_SIZE to prevent bad allocations
		int safeMaxTextureSize = MAX_TEXTURE_SIZE;
		if (safeMaxTextureSize < 64) safeMaxTextureSize = 64;
		if (safeMaxTextureSize > 8192) safeMaxTextureSize = 8192;
		aGoodTextureSize = new int[safeMaxTextureSize];
		MAX_TEXTURE_SIZE = safeMaxTextureSize; // Update global to match

		int i;
		int aPow2 = 1;
		for (i=0; i<MAX_TEXTURE_SIZE; i++)
		{
			if (i > aPow2)
				aPow2 <<= 1;

			int aGoodValue = aPow2;
			if ((aGoodValue - i ) > 64)
			{
				aGoodValue >>= 1;
				while (true)
				{
					int aLeftOver = i % aGoodValue;
					if (aLeftOver<64 || IsPowerOf2(aLeftOver))
						break;

					aGoodValue >>= 1;
				}
			}
			aGoodTextureSize[i] = aGoodValue;
		}
	}

	int aWidth = theWidth;
	int aHeight = theHeight;

	if (usePow2)
	{
		if (isEdge || (theImageFlags & D3DImageFlag_MinimizeNumSubdivisions))
		{
			aWidth = aWidth >= gMaxTextureWidth ? gMaxTextureWidth : GetClosestPowerOf2Above(aWidth);
			aHeight = aHeight >= gMaxTextureHeight ? gMaxTextureHeight : GetClosestPowerOf2Above(aHeight);
		}
		else
		{
			aWidth = aWidth >= gMaxTextureWidth ? gMaxTextureWidth : aGoodTextureSize[aWidth];
			aHeight = aHeight >= gMaxTextureHeight ? gMaxTextureHeight : aGoodTextureSize[aHeight];
		}
	}

	else
	{
		// NPOT: tamano exacto + 2 (una columna/fila que repite el borde y otra transparente), asi lo que
		// se muestree fuera de la imagen da transparente como con el relleno de las potencias de 2.
		// Ancho multiplo de 4: con formatos de 16 bits (565/4444) y ancho impar las filas no quedan alineadas
		// a 4 bytes (GL_UNPACK_ALIGNMENT) y la textura se sube corrida (lineas diagonales).
		aWidth = std::min((aWidth + 2 + 3) & ~3, gMaxTextureWidth);
		aHeight = std::min(aHeight + 2, gMaxTextureHeight);
	}

	if (aWidth < gMinTextureWidth)
		aWidth = gMinTextureWidth;

	if (aHeight < gMinTextureHeight)
		aHeight = gMinTextureHeight;

	theWidth = aWidth;
	theHeight = aHeight;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
TextureData::TextureData()
{
	mWidth = 0;
	mHeight = 0;
	mTexVecWidth = 0;
	mTexVecHeight = 0;
	mBitsChangedCount = 0;
	mTexMemSize = 0;
	mTexPieceWidth = 64;
	mTexPieceHeight = 64;

	//mPalette = NULL;
	mPixelFormat = PixelFormat_Unknown;
	mImageFlags = 0;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
TextureData::~TextureData()
{
	ReleaseTextures();
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void TextureData::ReleaseTextures()
{
	if (!mTextures.empty())
		GfxFlushBatch(); // el lote pendiente puede usar estas texturas
	for(int i=0; i<(int)mTextures.size(); i++)
	{
		GLuint* aSurface = &mTextures[i].mTexture;
		if (*aSurface == gAppliedTex) gAppliedTex = 0xFFFFFFFF;
		if (*aSurface == aFilterTex) aFilterTex = 0xFFFFFFFF;
		if (*aSurface == gWantTex) gWantTex = 0;
		glesDeleteTextures(1, aSurface);
	}

	mTextures.clear();

	mTexMemSize = 0;

	/*
	if (mPalette!=NULL)
	{
		mPalette->Release();
		mPalette = NULL;
	}
	*/
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void TextureData::CreateTextureDimensions(MemoryImage *theImage)
{
	int aWidth = theImage->GetWidth();
	int aHeight = theImage->GetHeight();
	unsigned int i;

	// Calculate inner piece sizes
	mTexPieceWidth = aWidth;
	mTexPieceHeight = aHeight;
	// R36S: GLES2 en Mali acepta texturas NPOT (CLAMP_TO_EDGE, sin mipmaps). Con potencias de 2 las imagenes
	// se partian en muchas piezas (una fuente de 2636 px -> 42 piezas de 64) y cada pieza es un draw call.
	static const bool aForcePow2 = getenv("PVZ_POW2") != NULL; // diagnostico A/B
	bool usePow2 = aForcePow2; //gTextureSizeMustBePow2 || mPixelFormat==PixelFormat_Palette8;
	GetBestTextureDimensions(mTexPieceWidth, mTexPieceHeight, false, usePow2, mImageFlags);

	// Calculate right boundary piece sizes
	int aRightWidth = aWidth % mTexPieceWidth;
	int aRightHeight = mTexPieceHeight;
	if (aRightWidth > 0)
		GetBestTextureDimensions(aRightWidth, aRightHeight, true, usePow2, mImageFlags);
	else
		aRightWidth = mTexPieceWidth;

	// Calculate bottom boundary piece sizes
	int aBottomWidth = mTexPieceWidth;
	int aBottomHeight = aHeight % mTexPieceHeight;
	if (aBottomHeight > 0)
		GetBestTextureDimensions(aBottomWidth, aBottomHeight, true, usePow2, mImageFlags);
	else
		aBottomHeight = mTexPieceHeight;

	// Calculate corner piece size
	int aCornerWidth = aRightWidth;
	int aCornerHeight = aBottomHeight;
	GetBestTextureDimensions(aCornerWidth, aCornerHeight, true, usePow2, mImageFlags);

	// Allocate texture array
	mTexVecWidth = (aWidth + mTexPieceWidth - 1) / mTexPieceWidth;
	mTexVecHeight = (aHeight + mTexPieceHeight - 1) / mTexPieceHeight;
	mTextures.resize(mTexVecWidth * mTexVecHeight);

	// Assign inner pieces
	for (i = 0; i < mTextures.size(); i++)
	{
		TextureDataPiece& aPiece = mTextures[i];
		aPiece.mTexture = 0;
		aPiece.mWidth = mTexPieceWidth;
		aPiece.mHeight = mTexPieceHeight;
	}

	// Assign right pieces
	for (i = mTexVecWidth - 1; i < mTextures.size(); i += mTexVecWidth)
	{
		TextureDataPiece& aPiece = mTextures[i];
		aPiece.mWidth = aRightWidth;
		aPiece.mHeight = aRightHeight;
	}

	// Assign bottom pieces
	for (i = mTexVecWidth * (mTexVecHeight - 1); i < mTextures.size(); i++)
	{
		TextureDataPiece& aPiece = mTextures[i];
		aPiece.mWidth = aBottomWidth;
		aPiece.mHeight = aBottomHeight;
	}

	// Assign corner piece
	mTextures.back().mWidth = aCornerWidth;
	mTextures.back().mHeight = aCornerHeight;
	/**/

	mMaxTotalU = aWidth / (float)mTexPieceWidth;
	mMaxTotalV = aHeight / (float)mTexPieceHeight;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void TextureData::CreateTextures(MemoryImage *theImage)
{
	Uint32 aProfStart = gGLProfile ? SDL_GetTicks() : 0;
	theImage->DeleteSWBuffers(); // don't need these buffers for 3d drawing

	// Choose appropriate pixel format
	PixelFormat aFormat = PixelFormat_A8R8G8B8;
	//theImage->mD3DFlags = D3DImageFlag_UseA4R4G4B4;

	theImage->CommitBits();
	if (!theImage->mHasAlpha && !theImage->mHasTrans && (gSupportedPixelFormats & PixelFormat_R5G6B5))
	{
		if (!(theImage->mD3DFlags & D3DImageFlag_UseA8R8G8B8))
			aFormat = PixelFormat_R5G6B5;
	}

	if (theImage->mColorIndices != NULL && (gSupportedPixelFormats & PixelFormat_Palette8))
	{
		/*
		palEntry aPalette[256];
		for (int i=0; i<256; i++)
		{
			uint32_t aPixel = theImage->mColorTable[i];
			*(uint32_t*)(aPalette+i) = (aPixel&0xFF00FF00) | ((aPixel>>16)&0xFF) | ((aPixel<<16)&0xFF0000);
		}
		HRESULT aResult = theDraw->CreatePalette(DDPCAPS_8BIT | DDPCAPS_ALPHA | DDPCAPS_ALLOW256,aPalette, &aDDPalette, NULL);
		if (SUCCEEDED(aResult))
			aFormat = PixelFormat_Palette8;
		else
		{
			std::string anError = GetDirectXErrorString(aResult);
			gSupportedPixelFormats &= ~PixelFormat_Palette8;
		}
		*/
	}

	if ((theImage->mD3DFlags & D3DImageFlag_UseA4R4G4B4) && aFormat==PixelFormat_A8R8G8B8 && (gSupportedPixelFormats & PixelFormat_A4R4G4B4))
		aFormat = PixelFormat_A4R4G4B4;

	if (aFormat==PixelFormat_A8R8G8B8 && !(gSupportedPixelFormats & PixelFormat_A8R8G8B8))
		aFormat = PixelFormat_A4R4G4B4;

	// Release texture if image size has changed
	bool createTextures = false;
	if (mWidth!=theImage->mWidth || mHeight!=theImage->mHeight || aFormat!=mPixelFormat || theImage->mD3DFlags!=mImageFlags)
	{
		ReleaseTextures();

		mPixelFormat = aFormat;
		mImageFlags = theImage->mD3DFlags;
		CreateTextureDimensions(theImage);
		createTextures = true;
	}

	int i,x,y;

	int aHeight = theImage->GetHeight();
	int aWidth = theImage->GetWidth();

	int aFormatSize = 4;
	if (aFormat==PixelFormat_R5G6B5)
		aFormatSize = 2;
	else if (aFormat==PixelFormat_A4R4G4B4)
		aFormatSize = 2;

	i=0;
	for(y=0; y<aHeight; y+=mTexPieceHeight)
	{
		for(x=0; x<aWidth; x+=mTexPieceWidth, i++)
		{
			TextureDataPiece &aPiece = mTextures[i];
			if (createTextures)
			{
				glesGenTextures(1, &aPiece.mTexture);
				mTexMemSize += aPiece.mWidth*aPiece.mHeight*aFormatSize;
			}
			GfxRawBindTexture(aPiece.mTexture);
			if (theImage->mWidth >= 400) gDbgLastTex = aPiece.mTexture;

			CopyImageToTexture(theImage,x,y,aPiece.mWidth,aPiece.mHeight,aFormat, createTextures);
		}
	}

	mWidth = theImage->mWidth;
	mHeight = theImage->mHeight;
	mBitsChangedCount = theImage->mBitsChangedCount;
	mPixelFormat = aFormat;
	if (gGLProfile)
	{
		Uint32 aMs = SDL_GetTicks() - aProfStart;
		if (aMs >= 5)
			SDL_Log("MY_CODE_PROF: texture %dx%d fmt=%d %u ms (%s)", mWidth, mHeight, (int)aFormat, aMs, theImage->mFilePath.c_str());
	}
}
	
///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void TextureData::CheckCreateTextures(MemoryImage *theImage)
{
	if(mPixelFormat==PixelFormat_Unknown || theImage->mWidth != mWidth || theImage->mHeight != mHeight || theImage->mBitsChangedCount != mBitsChangedCount || theImage->mD3DFlags != mImageFlags)
		CreateTextures(theImage);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
GLuint& TextureData::GetTexture(int x, int y, int &width, int &height, float &u1, float &v1, float &u2, float &v2)
{
	int tx = x/mTexPieceWidth;
	int ty = y/mTexPieceHeight;

	TextureDataPiece &aPiece = mTextures[ty*mTexVecWidth + tx];

	int left = x%mTexPieceWidth;
	int top = y%mTexPieceHeight;
	int right = left+width;
	int bottom = top+height;

	if(right > aPiece.mWidth)
		right = aPiece.mWidth;

	if(bottom > aPiece.mHeight)
		bottom = aPiece.mHeight;

	width = right-left;
	height = bottom-top;

	u1 = (float)left/aPiece.mWidth;
	v1 = (float)top/aPiece.mHeight;
	u2 = (float)right/aPiece.mWidth;
	v2 = (float)bottom/aPiece.mHeight;

	return aPiece.mTexture;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
GLuint& TextureData::GetTextureF(float x, float y, float &width, float &height, float &u1, float &v1, float &u2, float &v2)
{
	int tx = x/mTexPieceWidth;
	int ty = y/mTexPieceHeight;

	TextureDataPiece &aPiece = mTextures[ty*mTexVecWidth + tx];

	float left = x - tx*mTexPieceWidth;
	float top = y - ty*mTexPieceHeight;
	float right = left+width;
	float bottom = top+height;

	if(right > aPiece.mWidth)
		right = aPiece.mWidth;

	if(bottom > aPiece.mHeight)
		bottom = aPiece.mHeight;

	width = right-left;
	height = bottom-top;

	u1 = (float)left/aPiece.mWidth;
	v1 = (float)top/aPiece.mHeight;
	u2 = (float)right/aPiece.mWidth;
	v2 = (float)bottom/aPiece.mHeight;

	return aPiece.mTexture;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static void SetLinearFilter(bool linear)
{
	gLinearFilter = linear; // se aplica en GfxApplyState() al emitir el lote
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void TextureData::Blt(float theX, float theY, const Rect& theSrcRect, const Color& theColor)
{
	int srcLeft = theSrcRect.mX;
	int srcTop = theSrcRect.mY;
	int srcRight = srcLeft + theSrcRect.mWidth;
	int srcBottom = srcTop + theSrcRect.mHeight;
	int srcX, srcY;
	float dstX, dstY;
	int aWidth,aHeight;
	float u1,v1,u2,v2;

	srcY = srcTop;
	dstY = theY;

	uint32_t aColor = (theColor.mRed << 0) | (theColor.mGreen << 8) | (theColor.mBlue << 16) | (theColor.mAlpha << 24);

	if ((srcLeft >= srcRight) || (srcTop >= srcBottom))
		return;

	glesActiveTexture(GL_TEXTURE0);
	BatchUseTexture(1);

	if (gGLVerbose && gFrameCount % 60 == 1) {
		printf("  Blt: X=%.1f Y=%.1f, Rect=(%d,%d,%d,%d), Color=0x%08x\n", theX, theY, theSrcRect.mX, theSrcRect.mY, theSrcRect.mWidth, theSrcRect.mHeight, aColor);
		fflush(stdout);
	}

	while(srcY < srcBottom)
	{
		srcX = srcLeft;
		dstX = theX;
		while(srcX < srcRight)
		{
			aWidth = srcRight-srcX;
			aHeight = srcBottom-srcY;
			GLuint& aTexture = GetTexture(srcX, srcY, aWidth, aHeight, u1, v1, u2, v2);

			float x = dstX - 0.5f;
			float y = dstY - 0.5f;

			GLVertex aVertex[4] = {
				{ {x},        {y},         {0},{aColor},{u1},{v1} },
				{ {x},        {y+aHeight}, {0},{aColor},{u1},{v2} },
				{ {x+aWidth}, {y},         {0},{aColor},{u2},{v1} },
				{ {x+aWidth}, {y+aHeight}, {0},{aColor},{u2},{v2} }
			};

			if (gGLVerbose && gFrameCount % 60 == 1) {
				printf("  Blt tile: x=%.1f y=%.1f w=%d h=%d uv=(%.2f,%.2f)-(%.2f,%.2f) tex=%u\n", x, y, aWidth, aHeight, u1, v1, u2, v2, aTexture);
				fflush(stdout);
			}

			BatchBindTexture(aTexture);

			GfxBegin(GL_TRIANGLE_STRIP);
			GfxAddVertices(aVertex, 4);
			GfxEnd();

			srcX += aWidth;
			dstX += aWidth;
		}

		srcY += aHeight;
		dstY += aHeight;
	}
}

static inline float GetCoord(const GLVertex& theVertex, int theCoord)
{
	switch (theCoord)
	{
	case 0: return theVertex.sx;
	case 1: return theVertex.sy;
	case 2: return theVertex.sz;
	case 3: return theVertex.tu;
	case 4: return theVertex.tv;
	default: return 0;
	}
}

static inline GLVertex Interpolate(const GLVertex &v1, const GLVertex &v2, float t)
{
	GLVertex aVertex = v1;
	aVertex.sx = v1.sx + t*(v2.sx-v1.sx);
	aVertex.sy = v1.sy + t*(v2.sy-v1.sy);
	aVertex.tu = v1.tu + t*(v2.tu-v1.tu);
	aVertex.tv = v1.tv + t*(v2.tv-v1.tv);
	if (v1.color!=v2.color)
	{
		int r = ((v1.color >> 0) & 0xff) + t*( ((v2.color >> 0) & 0xff) - ((v1.color >> 0) & 0xff) );
		int g = ((v1.color >> 8) & 0xff) + t*( ((v2.color >> 8) & 0xff) - ((v1.color >> 8) & 0xff) );
		int b = ((v1.color >> 16) & 0xff) + t*( ((v2.color >> 16) & 0xff) - ((v1.color >> 16) & 0xff) );
		int a = ((v1.color >> 24) & 0xff) + t*( ((v2.color >> 24) & 0xff) - ((v1.color >> 24) & 0xff) );
		aVertex.color = (r << 0) | (g << 8) | (b << 16) | (a << 24);
	}

	return aVertex;
}

template<class Pred>
struct PointClipper
{
	Pred mPred;

	void ClipPoint(int n, float clipVal, const GLVertex& v1, const GLVertex& v2, VertexList& out)
	{
		if (!mPred(GetCoord(v1, n), clipVal))
		{
			if (!mPred(GetCoord(v2, n), clipVal)) // both inside
				out.push_back(v2);
			else // inside -> outside
			{
				float t = (clipVal - GetCoord(v1, n)) / (GetCoord(v2, n) - GetCoord(v1, n));
				out.push_back(Interpolate(v1, v2, t));
			}
		}
		else
		{
			if (!mPred(GetCoord(v2, n), clipVal)) // outside -> inside
			{
				float t = (clipVal - GetCoord(v1, n)) / (GetCoord(v2, n) - GetCoord(v1, n));
				out.push_back(Interpolate(v1, v2, t));
				out.push_back(v2);
			}
			//			else // outside -> outside
		}
	}

	void ClipPoints(int n, float clipVal, VertexList& in, VertexList& out)
	{
		if (in.size() < 2)
			return;

		ClipPoint(n, clipVal, in[in.size() - 1], in[0], out);
		for (VertexList::size_type i = 0; i < in.size() - 1; i++)
			ClipPoint(n, clipVal, in[i], in[i + 1], out);
	}
};

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static void DrawPolyClipped(const Rect *theClipRect, const VertexList &theList)
{
	VertexList l1, l2;
	l1 = theList;

	int left = theClipRect->mX;
	int right = left + theClipRect->mWidth;
	int top = theClipRect->mY;
	int bottom = top + theClipRect->mHeight;

	VertexList *in = &l1, *out = &l2;
	PointClipper<std::less<float> > aLessClipper;
	PointClipper<std::greater_equal<float> > aGreaterClipper;

	aLessClipper.ClipPoints(0,left,*in,*out); std::swap(in,out); out->clear();
	aLessClipper.ClipPoints(1,top,*in,*out); std::swap(in,out); out->clear();
	aGreaterClipper.ClipPoints(0,right,*in,*out); std::swap(in,out); out->clear();
	aGreaterClipper.ClipPoints(1,bottom,*in,*out);

	VertexList &aList = *out;

	if (aList.size() >= 3)
	{
		GfxBegin(GL_TRIANGLE_FAN);
		GfxAddVertices(aList);
		GfxEnd();
	}
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static void DoPolyTextureClip(VertexList &theList)
{
	VertexList l2;

	float left = 0;
	float right = 1;
	float top = 0;
	float bottom = 1;

	VertexList *in = &theList, *out = &l2;
	PointClipper<std::less<float> > aLessClipper;
	PointClipper<std::greater_equal<float> > aGreaterClipper;

	aLessClipper.ClipPoints(3,left,*in,*out); std::swap(in,out); out->clear();
	aLessClipper.ClipPoints(4,top,*in,*out); std::swap(in,out); out->clear();
	aGreaterClipper.ClipPoints(3,right,*in,*out); std::swap(in,out); out->clear();
	aGreaterClipper.ClipPoints(4,bottom,*in,*out);
}


void TextureData::BltTransformed(const SexyMatrix3 &theTrans, const Rect& theSrcRect, const Color& theColor, const Rect *theClipRect, float theX, float theY, bool center)
{
	int srcLeft = theSrcRect.mX;
	int srcTop = theSrcRect.mY;
	int srcRight = srcLeft + theSrcRect.mWidth;
	int srcBottom = srcTop + theSrcRect.mHeight;
	int srcX, srcY;
	float dstX, dstY;
	int aWidth;
	int aHeight;
	float u1,v1,u2,v2;
	float startx = 0, starty = 0;
	float pixelcorrect = 0.5f;

	if (center)
	{
		startx = -theSrcRect.mWidth/2.0f;
		starty = -theSrcRect.mHeight/2.0f;
		pixelcorrect = 0.0f;
	}			

	srcY = srcTop;
	dstY = starty;

	uint32_t aColor = (theColor.mRed << 0) | (theColor.mGreen << 8) | (theColor.mBlue << 16) | (theColor.mAlpha << 24);

	if ((srcLeft >= srcRight) || (srcTop >= srcBottom))
		return;

	glesActiveTexture(GL_TEXTURE0);
	BatchUseTexture(1);

	while(srcY < srcBottom)
	{
		srcX = srcLeft;
		dstX = startx;
		while(srcX < srcRight)
		{
			aWidth = srcRight-srcX;
			aHeight = srcBottom-srcY;
			GLuint& aTexture = GetTexture(srcX, srcY, aWidth, aHeight, u1, v1, u2, v2);

			float x = dstX; // - 0.5f;
			float y = dstY; // - 0.5f;

			SexyVector2 p[4] = { SexyVector2(x, y), SexyVector2(x,y+aHeight), SexyVector2(x+aWidth, y) , SexyVector2(x+aWidth, y+aHeight) };
			SexyVector2 tp[4];

			int i;
			for (i=0; i<4; i++)
			{
				tp[i] = theTrans*p[i];
				tp[i].x -= pixelcorrect - theX;
				tp[i].y -= pixelcorrect - theY;
			}

			bool clipped = false;
			if (theClipRect != NULL)
			{
				int left = theClipRect->mX;
				int right = left + theClipRect->mWidth;
				int top = theClipRect->mY;
				int bottom = top + theClipRect->mHeight;
				for (i=0; i<4; i++)
				{
					if (tp[i].x<left || tp[i].x>=right || tp[i].y<top || tp[i].y>=bottom)
					{
						clipped = true;
						break;
					}
				}
			}

			GLVertex aVertex[4] = {
				{ {tp[0].x},{tp[0].y},{0},{aColor},{u1},{v1} },
				{ {tp[1].x},{tp[1].y},{0},{aColor},{u1},{v2} },
				{ {tp[2].x},{tp[2].y},{0},{aColor},{u2},{v1} },
				{ {tp[3].x},{tp[3].y},{0},{aColor},{u2},{v2} }
			};

			BatchBindTexture(aTexture);

			if (!clipped)
			{
				GfxBegin(GL_TRIANGLE_STRIP);
				GfxAddVertices(aVertex, 4);
				GfxEnd();
			}
			else
			{
				VertexList aList;
				aList.push_back(aVertex[0]);
				aList.push_back(aVertex[1]);
				aList.push_back(aVertex[3]);
				aList.push_back(aVertex[2]);

				DrawPolyClipped(theClipRect, aList);
			}

			srcX += aWidth;
			dstX += aWidth;
		}

		srcY += aHeight;
		dstY += aHeight;
	}
}

void TextureData::BltTriangles(const TriVertex theVertices[][3], int theNumTriangles, unsigned int theColor, float tx, float ty)
{
	if ((mMaxTotalU <= 1.0) && (mMaxTotalV <= 1.0))
	{
		glesActiveTexture(GL_TEXTURE0);
		BatchBindTexture(mTextures[0].mTexture);
		BatchUseTexture(1);

		GfxBegin(GL_TRIANGLES);
		GfxAddVertices(theVertices, theNumTriangles, theColor, tx, ty, mMaxTotalU, mMaxTotalV);
		GfxEnd();
	}
	else
	{
		for (int aTriangleNum = 0; aTriangleNum < theNumTriangles; aTriangleNum++)
		{
			TriVertex* aTriVerts = (TriVertex*) theVertices[aTriangleNum];

			GLVertex aVertex[3] = {
				{ {aTriVerts[0].x + tx},{aTriVerts[0].y + ty},	{0},{GetColorFromTriVertex(aTriVerts[0],theColor)},	{aTriVerts[0].u*mMaxTotalU},{aTriVerts[0].v*mMaxTotalV} },
				{ {aTriVerts[1].x + tx},{aTriVerts[1].y + ty},	{0},{GetColorFromTriVertex(aTriVerts[1],theColor)},	{aTriVerts[1].u*mMaxTotalU},{aTriVerts[1].v*mMaxTotalV} },
				{ {aTriVerts[2].x + tx},{aTriVerts[2].y + ty},	{0},{GetColorFromTriVertex(aTriVerts[2],theColor)},	{aTriVerts[2].u*mMaxTotalU},{aTriVerts[2].v*mMaxTotalV} }
			};

			float aMinU = mMaxTotalU, aMinV = mMaxTotalV;
			float aMaxU = 0, aMaxV = 0;

			int i,j,k;
			for (i=0; i<3; i++)
			{
				if(aVertex[i].tu < aMinU)
					aMinU = aVertex[i].tu;

				if(aVertex[i].tv < aMinV)
					aMinV = aVertex[i].tv;

				if(aVertex[i].tu > aMaxU)
					aMaxU = aVertex[i].tu;

				if(aVertex[i].tv > aMaxV)
					aMaxV = aVertex[i].tv;
			}

			VertexList aMasterList;
			aMasterList.push_back(aVertex[0]);
			aMasterList.push_back(aVertex[1]);
			aMasterList.push_back(aVertex[2]);


			VertexList aList;

			int aLeft = floorf(aMinU);
			int aTop = floorf(aMinV);
			int aRight = ceilf(aMaxU);
			int aBottom = ceilf(aMaxV);
			if (aLeft < 0)
				aLeft = 0;
			if (aTop < 0)
				aTop = 0;
			if (aRight > mTexVecWidth)
				aRight = mTexVecWidth;
			if (aBottom > mTexVecHeight)
				aBottom = mTexVecHeight;

			TextureDataPiece &aStandardPiece = mTextures[0];
			for (i=aTop; i<aBottom; i++)
			{
				for (j=aLeft; j<aRight; j++)
				{
					TextureDataPiece &aPiece = mTextures[i*mTexVecWidth + j];


					VertexList aList = aMasterList;
					for(k=0; k<3; k++)
					{
						aList[k].tu -= j;
						aList[k].tv -= i;
						if (i==mTexVecHeight-1)
							aList[k].tv *= (float)aStandardPiece.mHeight / aPiece.mHeight;
						if (j==mTexVecWidth-1)
							aList[k].tu *= (float)aStandardPiece.mWidth / aPiece.mWidth;
					}

					DoPolyTextureClip(aList);
					if (aList.size() >= 3)
					{
						BatchBindTexture(aPiece.mTexture);
						GfxBegin(GL_TRIANGLE_FAN);
						GfxAddVertices(aList);
						GfxEnd();
					}
				}
			}
		}
	}
}


GLInterface::GLInterface(SexyAppBase* theApp)
{
	mApp = theApp;
	mWidth = mApp->mWidth;
	mHeight = mApp->mHeight;
	mDisplayWidth = mWidth;
	mDisplayHeight = mHeight;

	mPresentationRect = Rect( 0, 0, mWidth, mHeight );

	SDL_DisplayMode aMode;
	SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex((SDL_Window*)mApp->mWindow), &aMode);
	mRefreshRate = aMode.refresh_rate;
	if (!mRefreshRate) mRefreshRate = 60;
	mMillisecondsPerFrame = 1000/mRefreshRate;

	mScreenImage = 0;

	mNextCursorX = 0;
	mNextCursorY = 0;
	mCursorX = 0;
	mCursorY = 0;

	gVertexMode = (GLenum)-1;
	gNumVertices = 0;
	gVertices = new GLVertex[MAX_VERTICES];
	gPrim = new GLVertex[MAX_VERTICES];
	memset(gVertices, 0, sizeof(GLVertex) * MAX_VERTICES);
}

GLInterface::~GLInterface()
{
	Flush();

	ImageSet::iterator anItr;
	for(anItr = mImageSet.begin(); anItr != mImageSet.end(); ++anItr)
	{
		MemoryImage *anImage = *anItr;
		delete (TextureData*)anImage->mD3DData;
		anImage->mD3DData = NULL;
	}

	delete[] gVertices;
	delete[] gPrim;
}

void GLInterface::SetDrawMode(int theDrawMode)
{
	if (theDrawMode == Graphics::DRAWMODE_NORMAL)
	{
		BatchBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}
	else // Additive
	{
		BatchBlendFunc(GL_SRC_ALPHA, GL_ONE);
	}
}

void GLInterface::AddGLImage(GLImage* theGLImage)
{
	AutoCrit anAutoCrit(mCritSect);

	mGLImageSet.insert(theGLImage);
}

void GLInterface::RemoveGLImage(GLImage* theGLImage)
{
	AutoCrit anAutoCrit(mCritSect);

	GLImageSet::iterator anItr = mGLImageSet.find(theGLImage);
	if (anItr != mGLImageSet.end())
		mGLImageSet.erase(anItr);
}

void GLInterface::Remove3DData(MemoryImage* theImage)
{
	if (theImage->mD3DData != NULL)
	{
		delete (TextureData*)theImage->mD3DData;
		theImage->mD3DData = NULL;

		AutoCrit aCrit(mCritSect); // Make images thread safe
		mImageSet.erase(theImage);
	}
}

GLImage* GLInterface::GetScreenImage()
{
	return mScreenImage;
}

void GLInterface::UpdateViewport()
{
	// Restrict to 4:3
	// https://bumbershootsoft.wordpress.com/2018/11/29/forcing-an-aspect-ratio-in-3d-with-opengl/

	// Ensure GLES2 functions are loaded (context should be current here)
	EnsureGLES2FunctionsLoaded(this);
	if (!gGLES2FunctionsLoaded || !glesCreateShader || !glesCreateProgram) {
		// Not ready yet - skip viewport update
		return;
	}

	int width, viewport_width;
	int height, viewport_height;
	int viewport_x = 0;
	int viewport_y = 0;

	SDL_GL_GetDrawableSize((SDL_Window*)mApp->mWindow, &width, &height);

	viewport_width = width;
	viewport_height = height;
	if (width * 3 > height * 4)
	{
		viewport_width = height * 4 / 3;
		viewport_x = (width - viewport_width) / 2;
	}
	else if (width * 3 < height * 4)
	{
		viewport_height = width * 3 / 4;
		viewport_y = (height - viewport_height) / 2;
	}
	GfxFlushBatch();
	glesViewport(viewport_x, viewport_y, viewport_width, viewport_height);
	mPresentationRect = Rect( viewport_x, viewport_y, viewport_width, viewport_height );
}

static void EnsureGLES2FunctionsLoaded(GLInterface* glInterface)
{
	if (gGLES2FunctionsLoaded) return;

	// Ensure context is current
	if (glInterface && glInterface->mApp && glInterface->mApp->mWindow && glInterface->mApp->mContext) {
		SDL_GL_MakeCurrent((SDL_Window*)glInterface->mApp->mWindow, (SDL_GLContext)glInterface->mApp->mContext);
	}

	LoadGLES2Functions();
	gGLES2FunctionsLoaded = true;

	if (!glesCreateShader || !glesCreateProgram) {
		SDL_Log("ERROR: GLES2 function pointers still null after loading!");
	}
}

int GLInterface::Init(bool IsWindowed)
{
	static bool inited = false;
	SDL_Log("MY_CODE_INIT: GLInterface::Init called, inited=%d, IsWindowed=%d, mApp->mWindow=%p, mApp->mContext=%p, mApp->mWidth=%d, mApp->mHeight=%d", inited, IsWindowed, mApp->mWindow, mApp->mContext, mApp->mWidth, mApp->mHeight);
	if (!inited)
	{
		inited = true;

		SDL_Log("MY_CODE_INIT: First init, mWidth=%d, mHeight=%d", mWidth, mHeight);

		// Don't load GLES2 functions here - context may not be current yet.
		// Will be loaded lazily in PreDraw() or GfxBegin().
	}
	else
	{
		SDL_Log("MY_CODE_INIT: Already inited, mWidth=%d, mHeight=%d", mWidth, mHeight);
	}

	// Initialize screen image (like the old GLInterface.cpp does)
	SDL_Log("MY_CODE_INIT: Calling SetVideoOnlyDraw(false)");
	SetVideoOnlyDraw(false);
	SDL_Log("MY_CODE_INIT: SetVideoOnlyDraw returned, mScreenImage=%p", mScreenImage);

	// Igual que la referencia (platform/switch): devolver 1 = exito. InitGLInterface() usa
	// 'if (aResult)' para fijar mScreenBounds (remapeo del mouse) y llamar PostGLInterfaceInitHook().
	return 1;
}

bool GLInterface::Redraw(Rect* theClipRect)
{
	if (!PreDraw())
		return false;
	Flush();
	return true;
}

void GLInterface::SetVideoOnlyDraw(bool videoOnly)
{
	if (mScreenImage) delete mScreenImage;
	mScreenImage = new GLImage(this);
	//mScreenImage->SetSurface(useSecondary ? mSecondarySurface : mDrawSurface);
	//mScreenImage->mNoLock = mVideoOnlyDraw;
	//mScreenImage->mVideoMemory = mVideoOnlyDraw;
	SDL_Log("MY_CODE_SETVID: SetVideoOnlyDraw called, mWidth=%d, mHeight=%d", mWidth, mHeight);
	mScreenImage->Create(mWidth, mHeight);
	mScreenImage->SetImageMode(false, false);
}

void GLInterface::SetCursorPos(int theCursorX, int theCursorY)
{
	mNextCursorX = theCursorX;
	mNextCursorY = theCursorY;
}

bool GLInterface::PreDraw()
{
	// Inicializacion perezosa (el contexto ya es current en el hilo principal)
	if (!gGLES2FunctionsLoaded)
		EnsureGLES2FunctionsLoaded(this);
	if (!gGLES2FunctionsLoaded || !glesCreateShader || !glesCreateProgram)
		return false;

	if (!gShaderInitialized)
	{
		gProgram = shaderLoad(SHADER_CODE);
		gUfViewMtx = glesGetUniformLocation(gProgram, "view");
		gUfProjMtx = glesGetUniformLocation(gProgram, "projection");
		gUfTexture = glesGetUniformLocation(gProgram, "TextureSamp");
		gUfUseTexture = glesGetUniformLocation(gProgram, "UseTexture");
		gUfPremul = glesGetUniformLocation(gProgram, "Premul");

		glesGenBuffers(1, &gVbo);
		glesBindBuffer(GL_ARRAY_BUFFER, gVbo);
		glesBufferData(GL_ARRAY_BUFFER, sizeof(GLVertex) * MAX_VERTICES, 0, GL_DYNAMIC_DRAW);

		glesVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GLVertex), 0);
		glesEnableVertexAttribArray(0);
		glesVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(GLVertex), (void*)(sizeof(float)*3));
		glesEnableVertexAttribArray(1);
		glesVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(GLVertex), (void*)(sizeof(float)*3 + sizeof(uint32_t)));
		glesEnableVertexAttribArray(2);

		int aMaxSize = 0;
		glesGetIntegerv(GL_MAX_TEXTURE_SIZE, &aMaxSize);
		if (aMaxSize <= 0 || aMaxSize > 8192)
			aMaxSize = 1024;
		MAX_TEXTURE_SIZE = aMaxSize;

		gTextureSizeMustBePow2 = false;
		gMinTextureWidth = 8;
		gMinTextureHeight = 8;
		gMaxTextureWidth = aMaxSize;
		gMaxTextureHeight = aMaxSize;
		// Palette8 queda fuera: su ruta de copia asume una paleta de 16 bits
		gSupportedPixelFormats = PixelFormat_A8R8G8B8 | PixelFormat_A4R4G4B4 | PixelFormat_R5G6B5;
		gLinearFilter = false;

		// Igual que la referencia (platform/switch): ortho una sola vez + estado fijo
		glesUseProgram(gProgram);
		glm::mat4 aViewMtx(1.0f);
		glm::mat4 aProjMtx = glm::ortho<float>(0, mWidth-1, mHeight-1, 0, -10, 10);
		glesUniformMatrix4fv(gUfViewMtx, 1, GL_FALSE, glm::value_ptr(aViewMtx));
		glesUniformMatrix4fv(gUfProjMtx, 1, GL_FALSE, glm::value_ptr(aProjMtx));
		glesUniform1i(gUfTexture, 0);
		glesActiveTexture(GL_TEXTURE0);

		glesEnable(GL_BLEND);
		glesDisable(GL_DITHER);
		glesDisable(GL_DEPTH_TEST);
		glesDisable(GL_CULL_FACE);

		glesClearColor(0, 0, 0, 1);
		glesClear(GL_COLOR_BUFFER_BIT);

		gShaderInitialized = true;
		SDL_Log("MY_CODE_GL: GLES2 inicializado, program=%u, MAX_TEXTURE_SIZE=%d, %dx%d", gProgram, MAX_TEXTURE_SIZE, mWidth, mHeight);
	}

	// Por llamada: solo estado barato (NO limpiar la pantalla: se llama en cada FillRect/DrawLine/Redraw)
	gLinearFilter = false;
	BatchBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	return true;
}

void GLInterface::Flush()
{
	static int flushCount = 0;
	if (flushCount < 5 || flushCount % 100 == 0) {
		SDL_Log("MY_CODE_FLUSH: Flush #%d, calling SDL_GL_SwapWindow", flushCount);
	}
	// Modo Gamepad: recuadro amarillo sobre el elemento seleccionado del menu
	if (gNavHighlight && gShaderInitialized)
	{
		const Rect& r = gNavHighlightRect;
		const float t = 4.0f;
		const float aBars[4][4] = {
			{ (float)r.mX - t, (float)r.mY - t, (float)r.mWidth + 2 * t, t },
			{ (float)r.mX - t, (float)(r.mY + r.mHeight), (float)r.mWidth + 2 * t, t },
			{ (float)r.mX - t, (float)r.mY, t, (float)r.mHeight },
			{ (float)(r.mX + r.mWidth), (float)r.mY, t, (float)r.mHeight } };
		BatchUseTexture(0);
		BatchBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		for (int b = 0; b < 4; b++)
		{
			float x = aBars[b][0], y = aBars[b][1], w = aBars[b][2], h = aBars[b][3];
			uint32_t aCol = 0xE600DCFF; // amarillo (ABGR)
			GLVertex aQuad[4] = {
				{ {x},{y},{0},{aCol},{0},{0} }, { {x},{y + h},{0},{aCol},{0},{0} },
				{ {x + w},{y},{0},{aCol},{0},{0} }, { {x + w},{y + h},{0},{aCol},{0},{0} } };
			GfxBegin(GL_TRIANGLE_STRIP);
			GfxAddVertices(aQuad, 4);
			GfxEnd();
		}
	}
	// Cursor por software (KMSDRM no muestra cursor de hardware en la R36S). PVZ_SOFT_CURSOR=1
	static const bool aSoftCursor = getenv("PVZ_SOFT_CURSOR") != NULL;
	if (aSoftCursor && !gHideSoftCursor && gShaderInitialized && mApp->mWidgetManager && mApp->mMouseIn)
	{
		float cx = (float)mApp->mWidgetManager->mLastMouseX;
		float cy = (float)mApp->mWidgetManager->mLastMouseY;
		// Flecha: contorno negro y relleno blanco (coordenadas logicas del juego), agrandada x1.5
		const float aSize = 1.5f;
		const float aOut[][2] = { {0,0}, {0,22}, {6,17}, {10,26}, {14,24}, {10,15}, {17,15} };
		const float aIn[][2]  = { {1.5f,3.5f}, {1.5f,18.5f}, {6.2f,14.6f}, {10.6f,23.6f}, {12.2f,22.8f}, {7.9f,13.6f}, {13.5f,13.6f} };
		glesUseProgram(gProgram);
		BatchUseTexture(0);
		BatchBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		for (int pass = 0; pass < 2; pass++)
		{
			const float (*aPts)[2] = pass == 0 ? aOut : aIn;
			uint32_t aCol = pass == 0 ? 0xFF000000 : 0xFFFFFFFF;
			GLVertex aFan[7];
			for (int k = 0; k < 7; k++)
			{
				aFan[k].sx = cx + aPts[k][0] * aSize; aFan[k].sy = cy + aPts[k][1] * aSize; aFan[k].sz = 0;
				aFan[k].color = aCol; aFan[k].tu = 0; aFan[k].tv = 0;
			}
			// Abanico manual en triangulos: (0,1,2) (0,2,5) (0,5,6) cuerpo + (2,3,4) (2,4,5) cola
			const int aIdx[] = { 0,1,2, 0,2,5, 0,5,6, 2,3,4, 2,4,5 };
			GLVertex aTris[15];
			for (int k = 0; k < 15; k++) aTris[k] = aFan[aIdx[k]];
			GfxBegin(GL_TRIANGLES);
			GfxAddVertices(aTris, 15);
			GfxEnd();
		}
	}
	GfxFlushBatch(); // emitir lo pendiente antes de leer/presentar el cuadro
	// Debug: volcar el back buffer a PPM para verificar qué se dibuja (PVZ_DUMP_FRAMES=1)
	static const Uint32 aDumpMs = getenv("PVZ_DUMP_MS") ? (Uint32)atoi(getenv("PVZ_DUMP_MS")) : 0;
	static Uint32 aNextDump = 0; static int aDumpIdx = 0;
	bool aTimedDump = false;
	static const int aDumpMax = getenv("PVZ_DUMP_MAX") ? atoi(getenv("PVZ_DUMP_MAX")) : 60;
	if (aDumpMs > 0 && aDumpIdx < aDumpMax && SDL_GetTicks() >= aNextDump) { aTimedDump = true; aNextDump = SDL_GetTicks() + aDumpMs; aDumpIdx++; }
	static const bool aDumpFixed = getenv("PVZ_DUMP_FRAMES") != NULL;
	if ((aDumpFixed && (flushCount == 1 || flushCount == 60 || flushCount == 300 ||
		flushCount == 600 || flushCount == 1200 || flushCount == 2400)) ||
		aTimedDump)
	{
		int aW = 0, aH = 0;
		SDL_GL_GetDrawableSize((SDL_Window*)mApp->mWindow, &aW, &aH);
		std::vector<unsigned char> aPix((size_t)aW * aH * 4);
		glReadPixels(0, 0, aW, aH, GL_RGBA, GL_UNSIGNED_BYTE, aPix.data());
		char aName[64];
		snprintf(aName, sizeof(aName), "/tmp/pvz_frame_%06u.ppm", aTimedDump ? SDL_GetTicks() / 100 : (Uint32)flushCount);
		FILE* aFP = fopen(aName, "wb");
		if (aFP)
		{
			fprintf(aFP, "P6\n%d %d\n255\n", aW, aH);
			for (int y = aH - 1; y >= 0; y--)
				for (int x = 0; x < aW; x++)
					fwrite(&aPix[((size_t)y * aW + x) * 4], 1, 3, aFP);
			fclose(aFP);
		}
		SDL_Log("MY_CODE_DUMP: %s mouse=%d,%d in=%d", aName, mApp->mWidgetManager ? mApp->mWidgetManager->mLastMouseX : -1, mApp->mWidgetManager ? mApp->mWidgetManager->mLastMouseY : -1, (int)mApp->mMouseIn);
	}
	SDL_GL_SwapWindow((SDL_Window*)mApp->mWindow);
	gFrameCount++;
	int aFrameDraws = gDrawCount; (void)aFrameDraws;
	if (gGLProfile)
	{
		static Uint32 aLastSwap = 0;
		Uint32 aNowSwap = SDL_GetTicks();
		if (aLastSwap && aNowSwap - aLastSwap >= 100)
			SDL_Log("MY_CODE_PROF: frame %u took %u ms (%d draws)", gFrameCount, aNowSwap - aLastSwap, gDrawCount);
		if (gFrameCount % 300 == 0)
			SDL_Log("MY_CODE_PROF: frame %u draws=%d", gFrameCount, gDrawCount);
		aLastSwap = aNowSwap;
	}
	gDrawCount = 0;
	if (flushCount < 5 || flushCount % 100 == 0) {
		SDL_Log("MY_CODE_FLUSH: SDL_GL_SwapWindow called, error=%s", SDL_GetError());
	}
	flushCount++;
}

bool GLInterface::CreateImageTexture(MemoryImage *theImage)
{
	bool wantPurge = false;

	if(theImage->mD3DData==NULL)
	{
		theImage->mD3DData = new TextureData();
		
		// The actual purging was deferred
		wantPurge = theImage->mPurgeBits;

		AutoCrit aCrit(mCritSect); // Make images thread safe
		mImageSet.insert(theImage);
	}

	TextureData *aData = (TextureData*)theImage->mD3DData;
	aData->CheckCreateTextures(theImage);
	
	if (wantPurge)
		theImage->PurgeBits();

	return aData->mPixelFormat != PixelFormat_Unknown;
}

bool GLInterface::RecoverBits(MemoryImage* theImage)
{
	if (theImage->mD3DData == NULL)
		return false;

	TextureData* aData = (TextureData*) theImage->mD3DData;
	if (aData->mBitsChangedCount != theImage->mBitsChangedCount) // bits have changed since texture was created
		return false;

	printf("recover\n");
	fflush(stdout);
	for (int aPieceRow = 0; aPieceRow < aData->mTexVecHeight; aPieceRow++)
	{
		for (int aPieceCol = 0; aPieceCol < aData->mTexVecWidth; aPieceCol++)
		{
			TextureDataPiece* aPiece = &aData->mTextures[aPieceRow*aData->mTexVecWidth + aPieceCol];

			int offx = aPieceCol*aData->mTexPieceWidth;
			int offy = aPieceRow*aData->mTexPieceHeight;
			int aWidth = std::min(theImage->mWidth-offx, aPiece->mWidth);
			int aHeight = std::min(theImage->mHeight-offy, aPiece->mHeight);

			glesActiveTexture(GL_TEXTURE0);
			GfxRawBindTexture(aPiece->mTexture);

			// GLES2 doesn't have glGetTexImage - use framebuffer readback instead
			// For now, skip readback as it's rarely needed (used for texture recovery)
			// TODO: Implement with framebuffer if actually needed

			/*
			switch (aData->mPixelFormat)
			{
			case PixelFormat_A8R8G8B8:	CopyTexture8888ToImage(aDesc.lpSurface, aDesc.lPitch, theImage, offx, offy, aWidth, aHeight); break;
			case PixelFormat_A4R4G4B4:	CopyTexture4444ToImage(aDesc.lpSurface, aDesc.lPitch, theImage, offx, offy, aWidth, aHeight); break;
			case PixelFormat_R5G6B5: CopyTexture565ToImage(aDesc.lpSurface, aDesc.lPitch, theImage, offx, offy, aWidth, aHeight); break;
			case PixelFormat_Palette8:	CopyTexturePalette8ToImage(aDesc.lpSurface, aDesc.lPitch, theImage, offx, offy, aWidth, aHeight, aData->mPalette); break;
			case PixelFormat_Unknown: break;
			}

			D3DInterface::CheckDXError(aPiece->mTexture->Unlock(NULL),"Texture Unlock");
			*/
		}
	}

	return true;
}

void GLInterface::PushTransform(const SexyMatrix3 &theTransform, bool concatenate)
{
	if (mTransformStack.empty() || !concatenate)
		mTransformStack.push_back(theTransform);
	else
	{
		SexyMatrix3 &aTrans = mTransformStack.back();
		mTransformStack.push_back(theTransform*aTrans);
	}
}

void GLInterface::PopTransform()
{
	if (!mTransformStack.empty())
		mTransformStack.pop_back();
}

static void DbgCheckSrc(const char* theWhat, MemoryImage* theImage, const Rect& theSrc, float theX, float theY)
{
	static const bool aOn = getenv("PVZ_SRCDBG") != NULL;
	if (!aOn) return;
	if (theSrc.mX < 0 || theSrc.mY < 0 || theSrc.mX + theSrc.mWidth > theImage->mWidth || theSrc.mY + theSrc.mHeight > theImage->mHeight)
	{
		static int aN = 0;
		if (aN++ < 200) SDL_Log("MY_CODE_SRCDBG: %s img=%s %dx%d src=(%d,%d,%d,%d) at %.0f,%.0f", theWhat, theImage->mFilePath.c_str(), theImage->mWidth, theImage->mHeight, theSrc.mX, theSrc.mY, theSrc.mWidth, theSrc.mHeight, theX, theY);
	}
}

void GLInterface::Blt(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode, bool linearFilter)
{
	DbgCheckSrc("Blt", (MemoryImage*)theImage, theSrcRect, theX, theY);

	if (!mTransformStack.empty())
	{
		BltClipF(theImage,theX,theY,theSrcRect,NULL,theColor,theDrawMode);
		return;
	}

	if (!PreDraw())
		return;

	MemoryImage* aSrcMemoryImage = (MemoryImage*) theImage;

	if (!CreateImageTexture(aSrcMemoryImage))
		return;

	SetDrawMode(theDrawMode);

	TextureData *aData = (TextureData*)aSrcMemoryImage->mD3DData;

	SetLinearFilter(linearFilter);
	aData->Blt(theX,theY,theSrcRect,theColor);
	gBltCount++;
	if (gGLVerbose && gFrameCount % 60 == 1) {
		printf("  Blt: Image=%p, X=%.1f Y=%.1f, Rect=(%d,%d,%d,%d)\n", theImage, theX, theY, theSrcRect.mX, theSrcRect.mY, theSrcRect.mWidth, theSrcRect.mHeight);
		fflush(stdout);
	}
}

void GLInterface::BltClipF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect *theClipRect, const Color& theColor, int theDrawMode)
{
	SexyTransform2D aTransform;
	aTransform.Translate(theX, theY);

	BltTransformed(theImage,theClipRect,theColor,theDrawMode,theSrcRect,aTransform,true);
}

void GLInterface::BltMirror(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode, bool linearFilter)
{
	SexyTransform2D aTransform;		

	aTransform.Translate(-theSrcRect.mWidth,0);
	aTransform.Scale(-1, 1);
	aTransform.Translate(theX, theY);

	BltTransformed(theImage,NULL,theColor,theDrawMode,theSrcRect,aTransform,linearFilter);
}

void GLInterface::StretchBlt(Image* theImage,  const Rect& theDestRect, const Rect& theSrcRect, const Rect* theClipRect, const Color &theColor, int theDrawMode, bool fastStretch, bool mirror)
{
	float xScale = (float)theDestRect.mWidth / theSrcRect.mWidth;
	float yScale = (float)theDestRect.mHeight / theSrcRect.mHeight;

	SexyTransform2D aTransform;
	if (mirror)
	{
		aTransform.Translate(-theSrcRect.mWidth,0);
		aTransform.Scale(-xScale, yScale);
	}
	else
		aTransform.Scale(xScale, yScale);

	aTransform.Translate(theDestRect.mX, theDestRect.mY);
	BltTransformed(theImage,theClipRect,theColor,theDrawMode,theSrcRect,aTransform,!fastStretch);
}

void GLInterface::BltRotated(Image* theImage, float theX, float theY, const Rect* theClipRect, const Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY, const Rect& theSrcRect)
{
	SexyTransform2D aTransform;

	aTransform.Translate(-theRotCenterX, -theRotCenterY);
	aTransform.RotateRad(theRot);
	aTransform.Translate(theX+theRotCenterX,theY+theRotCenterY);

	BltTransformed(theImage,theClipRect,theColor,theDrawMode,theSrcRect,aTransform,true);
}

void GLInterface::BltTransformed(Image* theImage, const Rect* theClipRect, const Color& theColor, int theDrawMode, const Rect &theSrcRect, const SexyMatrix3 &theTransform, bool linearFilter, float theX, float theY, bool center)
{
	DbgCheckSrc("BltT", (MemoryImage*)theImage, theSrcRect, theTransform.m02, theTransform.m12);
	if (!PreDraw())
		return;

	MemoryImage* aSrcMemoryImage = (MemoryImage*) theImage;

	if (!CreateImageTexture(aSrcMemoryImage))
		return;

	SetDrawMode(theDrawMode);

	TextureData *aData = (TextureData*)aSrcMemoryImage->mD3DData;

	if (!mTransformStack.empty())
	{
		SetLinearFilter(true); // force linear filtering in the case of a global transform
		if (theX!=0 || theY!=0)
		{
			SexyTransform2D aTransform;
			if (center)
				aTransform.Translate(-theSrcRect.mWidth/2.0f,-theSrcRect.mHeight/2.0f);

			aTransform = theTransform * aTransform;
			aTransform.Translate(theX,theY);
			aTransform = mTransformStack.back() * aTransform;

			aData->BltTransformed(aTransform, theSrcRect, theColor, theClipRect);
		}
		else
		{
			SexyTransform2D aTransform = mTransformStack.back()*theTransform;
			aData->BltTransformed(aTransform, theSrcRect, theColor, theClipRect, theX, theY, center);
		}
	}
	else
	{
		SetLinearFilter(linearFilter);
		aData->BltTransformed(theTransform, theSrcRect, theColor, theClipRect, theX, theY, center);
	}
}

void GLInterface::DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor, int theDrawMode)
{
	if (!PreDraw())
		return;

	SetDrawMode(theDrawMode);

	float x1, y1, x2, y2;

	if (!mTransformStack.empty())
	{
		SexyVector2 p1(theStartX,theStartY);
		SexyVector2 p2(theEndX,theEndY);
		p1 = mTransformStack.back()*p1;
		p2 = mTransformStack.back()*p2;

		x1 = p1.x;
		y1 = p1.y;
		x2 = p2.x;
		y2 = p2.y;
	}
	else
	{
		x1 = theStartX;
		y1 = theStartY;
		x2 = theEndX;
		y2 = theEndY;
	}

	BatchUseTexture(0);

	GLVertex aVertex[3] = {
		{ {x1},{y1},{0},{theColor.ToInt()},{0},{0} },
		{ {x2},{y2},{0},{theColor.ToInt()},{0},{0} },
		{ {x2+0.5f},{y2+0.5f},{0},{theColor.ToInt()},{0},{0} },
	};

	GfxBegin(GL_LINE_STRIP);
	GfxAddVertices(aVertex, 3);
	GfxEnd();
}

void GLInterface::FillRect(const Rect& theRect, const Color& theColor, int theDrawMode)
{
	if (!PreDraw())
		return;

	SetDrawMode(theDrawMode);

	float x = theRect.mX - 0.5f;
	float y = theRect.mY - 0.5f;
	float aWidth = theRect.mWidth;
	float aHeight = theRect.mHeight;

	GLVertex aVertex[4] = {
		{ {x},        {y},         {0},{theColor.ToInt()},{0},{0} },
		{ {x},        {y+aHeight}, {0},{theColor.ToInt()},{0},{0} },
		{ {x+aWidth}, {y},         {0},{theColor.ToInt()},{0},{0} },
		{ {x+aWidth}, {y+aHeight}, {0},{theColor.ToInt()},{0},{0} }
	};

	if (!mTransformStack.empty())
	{
		SexyVector2 p[4] = { SexyVector2(x, y), SexyVector2(x,y+aHeight), SexyVector2(x+aWidth, y) , SexyVector2(x+aWidth, y+aHeight) };

		int i;
		for (i=0; i<4; i++)
		{
			p[i] = mTransformStack.back()*p[i];
			p[i].x -= 0.5f;
			p[i].y -= 0.5f;
			aVertex[i].sx = p[i].x;
			aVertex[i].sy = p[i].y;
		}
	}

	BatchUseTexture(0);

	GfxBegin(GL_TRIANGLE_STRIP);
	GfxAddVertices(aVertex, 4);
	GfxEnd();
}

void GLInterface::DrawTriangle(const TriVertex &p1, const TriVertex &p2, const TriVertex &p3, const Color &theColor, int theDrawMode)
{
	if (!PreDraw())
		return;

	SetDrawMode(theDrawMode);

	unsigned int aColor = (theColor.mRed << 0) | (theColor.mGreen << 8) | (theColor.mBlue << 16) | (theColor.mAlpha << 24);
	unsigned int col1 = GetColorFromTriVertex(p1, aColor);
	unsigned int col2 = GetColorFromTriVertex(p1, aColor);
	unsigned int col3 = GetColorFromTriVertex(p1, aColor);

	BatchUseTexture(0);

	GLVertex aVertex[3] = {
		{ {p1.x}, {p1.y}, {0}, {col1}, {0},{0} },
		{ {p2.x}, {p2.y}, {0}, {col2}, {0},{0} },
		{ {p3.x}, {p3.y}, {0}, {col3}, {0},{0} },
	};

	GfxBegin(GL_TRIANGLE_STRIP);
	GfxAddVertices(aVertex, 3);
	GfxEnd();
}

void GLInterface::DrawTriangleTex(const TriVertex &p1, const TriVertex &p2, const TriVertex &p3, const Color &theColor, int theDrawMode, Image *theTexture, bool blend)
{
	TriVertex aVertices[1][3] = {{p1, p2, p3}};
	DrawTrianglesTex(aVertices,1,theColor,theDrawMode,theTexture,blend);
}

void GLInterface::DrawTrianglesTex(const TriVertex theVertices[][3], int theNumTriangles, const Color &theColor, int theDrawMode, Image *theTexture, float tx, float ty, bool blend)
{
	if (!PreDraw()) return;

	MemoryImage* aSrcMemoryImage = (MemoryImage*)theTexture;

	if (!CreateImageTexture(aSrcMemoryImage))
		return;

	SetDrawMode(theDrawMode);

	TextureData *aData = (TextureData*)aSrcMemoryImage->mD3DData;

	SetLinearFilter(blend);

	unsigned int aColor = (theColor.mRed << 0) | (theColor.mGreen << 8) | (theColor.mBlue << 16) | (theColor.mAlpha << 24);
	aData->BltTriangles(theVertices, theNumTriangles, aColor, tx, ty);
}

void GLInterface::DrawTrianglesTexStrip(const TriVertex theVertices[], int theNumTriangles, const Color &theColor, int theDrawMode, Image *theTexture, float tx, float ty, bool blend)
{
	TriVertex aList[100][3];
	int aTriNum = 0;
	while (aTriNum < theNumTriangles)
	{
		int aMaxTriangles = std::min(100,theNumTriangles - aTriNum);
		for (int i=0; i<aMaxTriangles; i++)
		{
			aList[i][0] = theVertices[aTriNum];
			aList[i][1] = theVertices[aTriNum+1];
			aList[i][2] = theVertices[aTriNum+2];
			aTriNum++;
		}
		DrawTrianglesTex(aList,aMaxTriangles,theColor,theDrawMode,theTexture, tx, ty, blend);
	}
}

void GLInterface::FillPoly(const Point theVertices[], int theNumVertices, const Rect *theClipRect, const Color &theColor, int theDrawMode, int tx, int ty)
{
	if (theNumVertices<3)
		return;

	if (!PreDraw())
		return;

	SetDrawMode(theDrawMode);
	unsigned int aColor = (theColor.mRed << 0) | (theColor.mGreen << 8) | (theColor.mBlue << 16) | (theColor.mAlpha << 24);

	BatchUseTexture(0);

	VertexList aList;
	for (int i=0; i<theNumVertices; i++)
	{
		GLVertex vert = { {theVertices[i].mX + (float)tx}, {theVertices[i].mY + (float)ty}, {0}, {aColor}, {0}, {0} };
		if (!mTransformStack.empty())
		{
			SexyVector2 v(vert.sx,vert.sy);
			v = mTransformStack.back()*v;
			vert.sx = v.x;
			vert.sy = v.y;
		}

		aList.push_back(vert);
	}

	if (theClipRect != NULL)
		DrawPolyClipped(theClipRect,aList);
	else
	{
		GfxBegin(GL_TRIANGLE_FAN);
		GfxAddVertices(aList);
		GfxEnd();
	}
}
