#include "app.hpp"

int gWidth=1280;
int gHeight=720;
HWND gWnd=0; HDC gDC=0; HGLRC gGL=0; bool gRunning=true;
GLuint gTex=0; bool gTexInit=false;
bool gGPU=true; GLuint gProg=0;
GLint uTimeLoc=-1, uResLoc=-1, uAspectLoc=-1, uFovLoc=-1, uMassLoc=-1;
GLint uCamPosLoc=-1, uFwdLoc=-1, uRightLoc=-1, uUpLoc=-1, uDiskNLoc=-1;
GLint uCamVelLoc=-1, uExposureLoc=-1, uStarDensityLoc=-1, uShowStarsLoc=-1, uQualityLoc=-1;

Vec3 gCamPos{0.0, 100.0, 600.0}, gFwd{0,0,-1}, gRight{1,0,0}, gUp{0,1,0};
Vec3 gDiskN{0.0, 1.0, 0.0};
bool gKeys[256]{};
double gPrevTime=0.0;
double gSimTime=0.0;
double gFov=0.42, gMass=10.0;
SimulationControls gControls=defaultSimulationControls();
PhysicalCameraState gPhysicalCamera=defaultPhysicalCameraState(10.0);
PhysicalCameraFrame gPhysicalFrame=makePhysicalCameraFrame(gPhysicalCamera,10.0);
const BlackHolePreset* gActivePreset=&m87Preset();
bool gMouseLook=false;
int gMouseDX=0, gMouseDY=0;
int gFrameCount=0;
double gFpsAccum=0.0;

PFNGLCREATESHADERPROC        p_glCreateShader=0;
PFNGLSHADERSOURCEPROC        p_glShaderSource=0;
PFNGLCOMPILESHADERPROC       p_glCompileShader=0;
PFNGLGETSHADERIVPROC         p_glGetShaderiv=0;
PFNGLGETSHADERINFOLOGPROC    p_glGetShaderInfoLog=0;
PFNGLCREATEPROGRAMPROC       p_glCreateProgram=0;
PFNGLATTACHSHADERPROC        p_glAttachShader=0;
PFNGLLINKPROGRAMPROC         p_glLinkProgram=0;
PFNGLGETPROGRAMIVPROC        p_glGetProgramiv=0;
PFNGLGETPROGRAMINFOLOGPROC   p_glGetProgramInfoLog=0;
PFNGLUSEPROGRAMPROC          p_glUseProgram=0;
PFNGLDELETESHADERPROC        p_glDeleteShader=0;
PFNGLGETUNIFORMLOCATIONPROC  p_glGetUniformLocation=0;
PFNGLUNIFORM1FPROC           p_glUniform1f=0;
PFNGLUNIFORM2FPROC           p_glUniform2f=0;
PFNGLUNIFORM1IPROC           p_glUniform1i=0;
PFNGLUNIFORM3FPROC           p_glUniform3f=0;

