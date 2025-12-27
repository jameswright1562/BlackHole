#include "app.hpp"
#include <vector>
#include <chrono>

#pragma comment(lib, "opengl32.lib")

 

 

 

 

 

 

 

 

 

 

 

 

 

 

 

int WINAPI wWinMain(HINSTANCE hInst,HINSTANCE,LPWSTR,INT){
    if(!initWindow()) return 0;
    auto t0=std::chrono::steady_clock::now();
    std::vector<uint8_t> buf;
    ensureTexture();
    initGPU();
    MSG msg{};
    while(gRunning){
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT) gRunning=false; TranslateMessage(&msg); DispatchMessage(&msg);
        }
        auto t1=std::chrono::steady_clock::now();
        double timeSec=std::chrono::duration<double>(t1-t0).count();
        double dt=timeSec-gPrevTime; if(dt<0) dt=0; if(dt>0.05) dt=0.05; gPrevTime=timeSec;
        updateCamera(dt);
        glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT);
        if(gGPU){
            p_glUseProgram(gProg);
            if(uTimeLoc>=0) p_glUniform1f(uTimeLoc,(GLfloat)timeSec);
            if(uResLoc>=0) p_glUniform2f(uResLoc,(GLfloat)gWidth,(GLfloat)gHeight);
            if(uAspectLoc>=0) p_glUniform1f(uAspectLoc,(GLfloat)(double(gWidth)/double(gHeight)));
            if(uFovLoc>=0) p_glUniform1f(uFovLoc,(GLfloat)1.2f);
            p_glUniform3f(uCamPosLoc,(GLfloat)gCamPos.x,(GLfloat)gCamPos.y,(GLfloat)gCamPos.z);
            p_glUniform3f(uFwdLoc,(GLfloat)gFwd.x,(GLfloat)gFwd.y,(GLfloat)gFwd.z);
            p_glUniform3f(uRightLoc,(GLfloat)gRight.x,(GLfloat)gRight.y,(GLfloat)gRight.z);
            p_glUniform3f(uUpLoc,(GLfloat)gUp.x,(GLfloat)gUp.y,(GLfloat)gUp.z);
            p_glUniform3f(uDiskNLoc,(GLfloat)gDiskN.x,(GLfloat)gDiskN.y,(GLfloat)gDiskN.z);
            glDisable(GL_TEXTURE_2D);
            glBegin(GL_QUADS);
            glVertex2f(-1,-1); glVertex2f(1,-1); glVertex2f(1,1); glVertex2f(-1,1);
            glEnd();
            p_glUseProgram(0);
            drawRay(timeSec);
        } else {
            renderCPU(buf,timeSec);
            glBindTexture(GL_TEXTURE_2D,gTex);
            glPixelStorei(GL_UNPACK_ALIGNMENT,1);
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,gWidth,gHeight,GL_RGB,GL_UNSIGNED_BYTE,buf.data());
            drawQuad();
            drawRay(timeSec);
        }
        SwapBuffers(gDC);
    }
    if(gGL){wglMakeCurrent(nullptr,nullptr); wglDeleteContext(gGL);} if(gDC && gWnd){ReleaseDC(gWnd,gDC);} if(gWnd){DestroyWindow(gWnd);} 
    return 0;
}

