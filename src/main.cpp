#include "app.hpp"
#include <vector>
#include <chrono>
#include <cstdio>

#pragma comment(lib, "opengl32.lib")

static void setUniform3f(GLint loc,float x,float y,float z){
    if(loc>=0) p_glUniform3f(loc,x,y,z);
}

static void updateWindowTitle(double fps){
    wchar_t title[384];
    const wchar_t* mode=gGPU?L"GPU":L"CPU";
    swprintf(title,384,
        L"Black Hole | %s | %.0f FPS | %S | M=%.1f | stars %.1f | exposure %.2f | H HUD",
        mode,fps,gActivePreset->name,gMass,gControls.starDensity,gControls.exposure);
    SetWindowTextW(gWnd,title);
}

int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,INT){
    if(!initWindow()) return 0;
    auto t0=std::chrono::steady_clock::now();
    std::vector<uint8_t> buf;
    ensureTexture();
    if(!initGPU()) gGPU=false;
    activatePreset(0,true);
    updateCamera(0.0);
    MSG msg{};
    double lastFps=0.0;
    while(gRunning){
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT) gRunning=false;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        auto t1=std::chrono::steady_clock::now();
        double timeSec=std::chrono::duration<double>(t1-t0).count();
        double dt=timeSec-gPrevTime;
        if(dt<0) dt=0;
        if(dt>0.05) dt=0.05;
        gPrevTime=timeSec;

        updateCamera(dt);
        if(!gControls.paused){
            gSimTime += dt * gControls.diskSpin;
        }

        gFrameCount++;
        gFpsAccum+=dt;
        if(gFpsAccum>=0.5){
            lastFps=gFrameCount/gFpsAccum;
            updateWindowTitle(lastFps);
            gFrameCount=0;
            gFpsAccum=0.0;
        }

        if(gWidth<1 || gHeight<1) continue;

        setupGLState();
        glClearColor(0.001f,0.001f,0.002f,1.f);
        glClear(GL_COLOR_BUFFER_BIT);

        if(gGPU && gProg){
            p_glUseProgram(gProg);
            if(uTimeLoc>=0)   p_glUniform1f(uTimeLoc,(GLfloat)gSimTime);
            if(uResLoc>=0)    p_glUniform2f(uResLoc,(GLfloat)gWidth,(GLfloat)gHeight);
            if(uAspectLoc>=0) p_glUniform1f(uAspectLoc,(GLfloat)(double(gWidth)/double(gHeight)));
            if(uFovLoc>=0)    p_glUniform1f(uFovLoc,(GLfloat)gFov);
            if(uMassLoc>=0)   p_glUniform1f(uMassLoc,(GLfloat)gMass);
            if(uExposureLoc>=0)    p_glUniform1f(uExposureLoc,(GLfloat)gControls.exposure);
            if(uStarDensityLoc>=0) p_glUniform1f(uStarDensityLoc,(GLfloat)gControls.starDensity);
            if(uShowStarsLoc>=0)   p_glUniform1i(uShowStarsLoc,gControls.showStars?1:0);
            if(uQualityLoc>=0)     p_glUniform1i(uQualityLoc,gControls.quality);
            setUniform3f(uCamPosLoc,(GLfloat)gCamPos.x,(GLfloat)gCamPos.y,(GLfloat)gCamPos.z);
            setUniform3f(uFwdLoc,(GLfloat)gFwd.x,(GLfloat)gFwd.y,(GLfloat)gFwd.z);
            setUniform3f(uRightLoc,(GLfloat)gRight.x,(GLfloat)gRight.y,(GLfloat)gRight.z);
            setUniform3f(uUpLoc,(GLfloat)gUp.x,(GLfloat)gUp.y,(GLfloat)gUp.z);
            setUniform3f(uCamVelLoc,(GLfloat)gPhysicalFrame.velocity.x,
                         (GLfloat)gPhysicalFrame.velocity.y,
                         (GLfloat)gPhysicalFrame.velocity.z);
            setUniform3f(uDiskNLoc,(GLfloat)gDiskN.x,(GLfloat)gDiskN.y,(GLfloat)gDiskN.z);
            drawFullscreenPass();
            p_glUseProgram(0);
        } else {
            ensureTexture();
            renderCPU(buf,gSimTime);
            glBindTexture(GL_TEXTURE_2D,gTex);
            glPixelStorei(GL_UNPACK_ALIGNMENT,1);
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,gWidth,gHeight,GL_RGB,GL_UNSIGNED_BYTE,buf.data());
            drawQuad();
        }
        drawHud(lastFps);
        SwapBuffers(gDC);
    }
    if(gMouseLook){ ReleaseCapture(); ShowCursor(TRUE); }
    destroyHudFont();
    if(gGL){ wglMakeCurrent(nullptr,nullptr); wglDeleteContext(gGL); }
    if(gDC && gWnd) ReleaseDC(gWnd,gDC);
    if(gWnd) DestroyWindow(gWnd);
    return 0;
}
