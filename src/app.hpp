#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>
#include <vector>
#include <cstdint>
#include <cmath>

struct Vec3{double x,y,z;};
static inline Vec3 add(const Vec3&a,const Vec3&b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static inline Vec3 sub(const Vec3&a,const Vec3&b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static inline Vec3 mul(const Vec3&a,double s){return {a.x*s,a.y*s,a.z*s};}
static inline double dot(const Vec3&a,const Vec3&b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline double len(const Vec3&a){return std::sqrt(dot(a,a));}
static inline Vec3 norm(const Vec3&a){double l=len(a);return l>0?mul(a,1.0/l):a;}
static inline Vec3 cross(const Vec3&a,const Vec3&b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}

extern int gWidth; extern int gHeight;
extern HWND gWnd; extern HDC gDC; extern HGLRC gGL; extern bool gRunning;
extern GLuint gTex; extern bool gTexInit;
extern bool gGPU; extern GLuint gProg; 
extern GLint uTimeLoc, uResLoc, uAspectLoc, uFovLoc;
extern GLint uCamPosLoc, uFwdLoc, uRightLoc, uUpLoc, uDiskNLoc;

extern double gYaw, gPitch, gCamDist; 
extern Vec3 gCamPos, gFwd, gRight, gUp; 
extern Vec3 gDiskN; 
extern bool gKeys[256];
extern double gPrevTime;

typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC)(GLenum);
typedef void   (APIENTRY *PFNGLSHADERSOURCEPROC)(GLuint, GLsizei, const char* const*, const GLint*);
typedef void   (APIENTRY *PFNGLCOMPILESHADERPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGETSHADERIVPROC)(GLuint, GLenum, GLint*);
typedef void   (APIENTRY *PFNGLGETSHADERINFOLOGPROC)(GLuint, GLsizei, GLsizei*, char*);
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC)(void);
typedef void   (APIENTRY *PFNGLATTACHSHADERPROC)(GLuint, GLuint);
typedef void   (APIENTRY *PFNGLLINKPROGRAMPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGETPROGRAMIVPROC)(GLuint, GLenum, GLint*);
typedef void   (APIENTRY *PFNGLGETPROGRAMINFOLOGPROC)(GLuint, GLsizei, GLsizei*, char*);
typedef void   (APIENTRY *PFNGLUSEPROGRAMPROC)(GLuint);
typedef void   (APIENTRY *PFNGLDELETESHADERPROC)(GLuint);
typedef GLint  (APIENTRY *PFNGLGETUNIFORMLOCATIONPROC)(GLuint, const char*);
typedef void   (APIENTRY *PFNGLUNIFORM1FPROC)(GLint, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORM2FPROC)(GLint, GLfloat, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORM1IPROC)(GLint, GLint);
typedef void   (APIENTRY *PFNGLUNIFORM3FPROC)(GLint, GLfloat, GLfloat, GLfloat);

extern PFNGLCREATESHADERPROC        p_glCreateShader;
extern PFNGLSHADERSOURCEPROC        p_glShaderSource;
extern PFNGLCOMPILESHADERPROC       p_glCompileShader;
extern PFNGLGETSHADERIVPROC         p_glGetShaderiv;
extern PFNGLGETSHADERINFOLOGPROC    p_glGetShaderInfoLog;
extern PFNGLCREATEPROGRAMPROC       p_glCreateProgram;
extern PFNGLATTACHSHADERPROC        p_glAttachShader;
extern PFNGLLINKPROGRAMPROC         p_glLinkProgram;
extern PFNGLGETPROGRAMIVPROC        p_glGetProgramiv;
extern PFNGLGETPROGRAMINFOLOGPROC   p_glGetProgramInfoLog;
extern PFNGLUSEPROGRAMPROC          p_glUseProgram;
extern PFNGLDELETESHADERPROC        p_glDeleteShader;
extern PFNGLGETUNIFORMLOCATIONPROC  p_glGetUniformLocation;
extern PFNGLUNIFORM1FPROC           p_glUniform1f;
extern PFNGLUNIFORM2FPROC           p_glUniform2f;
extern PFNGLUNIFORM1IPROC           p_glUniform1i;
extern PFNGLUNIFORM3FPROC           p_glUniform3f;

#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER   0x8B31
#define GL_COMPILE_STATUS  0x8B81
#define GL_LINK_STATUS     0x8B82
#endif

LRESULT CALLBACK WndProc(HWND hWnd,UINT msg,WPARAM wParam,LPARAM lParam);
bool initWindow();
bool initGPU();
void ensureTexture();
void drawQuad();
void renderCPU(std::vector<uint8_t>&buf,double timeSec);
void drawRay(double timeSec);
void updateCamera(double dt);
