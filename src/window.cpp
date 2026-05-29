#include "app.hpp"
#include <algorithm>
#include <cmath>

static void centerCursor(HWND hWnd){
    RECT cr{};
    GetClientRect(hWnd,&cr);
    POINT c{(cr.right-cr.left)/2,(cr.bottom-cr.top)/2};
    ClientToScreen(hWnd,&c);
    SetCursorPos(c.x,c.y);
}

LRESULT CALLBACK WndProc(HWND hWnd,UINT msg,WPARAM wParam,LPARAM lParam){
    switch(msg){
        case WM_DESTROY:
            gRunning=false;
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            gWidth=LOWORD(lParam);
            gHeight=HIWORD(lParam);
            if(gHeight<1) gHeight=1;
            glViewport(0,0,gWidth,gHeight);
            if(gMouseLook) centerCursor(hWnd);
            return 0;
        case WM_KEYUP:
            if(wParam<256) gKeys[wParam]=false;
            return 0;
        case WM_KEYDOWN:{
            if(wParam<256) gKeys[wParam]=true;
            if(wParam==VK_ESCAPE){
                if(gMouseLook){
                    gMouseLook=false;
                    ReleaseCapture();
                    ShowCursor(TRUE);
                } else {
                    gRunning=false;
                    PostQuitMessage(0);
                }
            } else if(wParam=='R') resetCamera();
            else if(wParam=='H' || wParam==VK_F1) gControls.showHud=!gControls.showHud;
            else if(wParam=='F') beginRadialPlunge(gPhysicalCamera,gMass);
            else if(wParam=='1') activatePreset(0,true);
            else if(wParam=='2') activatePreset(1,true);
            else if(wParam=='P') gControls.paused=!gControls.paused;
            else if(wParam=='T') gControls.showStars=!gControls.showStars;
            else if(wParam=='Y') adjustQuality(gControls,1);
            else if(wParam=='B') adjustStarDensity(gControls,-1);
            else if(wParam=='N') adjustStarDensity(gControls,1);
            else if(wParam=='U') adjustDiskTilt(gControls,-2);
            else if(wParam=='I') adjustDiskTilt(gControls,2);
            else if(wParam=='J') adjustDiskTwist(gControls,-3);
            else if(wParam=='K') adjustDiskTwist(gControls,3);
            else if(wParam=='O') gPhysicalCamera.orbitRateScale=std::max(0.0,gPhysicalCamera.orbitRateScale*0.85);
            else if(wParam=='L') gPhysicalCamera.orbitRateScale=std::min(8.0,std::max(0.02,gPhysicalCamera.orbitRateScale*1.18));
            else if(wParam==VK_OEM_COMMA) adjustExposure(gControls,-1);
            else if(wParam==VK_OEM_PERIOD) adjustExposure(gControls,1);
            else if(wParam=='['){
                gMass=std::max(1.0,gMass*0.85);
                if(gPhysicalCamera.trajectory==CameraTrajectoryMode::StableOrbit) gPhysicalCamera.radius=clampStableObserverRadius(gPhysicalCamera.radius,gMass);
                else gPhysicalCamera.radius=std::max(gPhysicalCamera.radius,singularityGuardRadius(gMass)*1.01);
            }
            else if(wParam==']'){
                gMass=std::min(80.0,gMass*1.18);
                if(gPhysicalCamera.trajectory==CameraTrajectoryMode::StableOrbit) gPhysicalCamera.radius=clampStableObserverRadius(gPhysicalCamera.radius,gMass);
                else gPhysicalCamera.radius=std::max(gPhysicalCamera.radius,singularityGuardRadius(gMass)*1.01);
            }
            else if(wParam=='Z') gFov=std::max(0.35,gFov-0.05);
            else if(wParam=='X') gFov=std::min(2.2,gFov+0.05);
            else if(wParam=='C') adjustDiskSpin(gControls,-1);
            else if(wParam=='V') adjustDiskSpin(gControls,1);
            return 0;
        }
        case WM_RBUTTONDOWN:
            gMouseLook=true;
            SetCapture(hWnd);
            ShowCursor(FALSE);
            centerCursor(hWnd);
            return 0;
        case WM_RBUTTONUP:
            if(gMouseLook){
                gMouseLook=false;
                ReleaseCapture();
                ShowCursor(TRUE);
            }
            return 0;
        case WM_MOUSEMOVE:{
            if(!gMouseLook) return 0;
            RECT cr{};
            GetClientRect(hWnd,&cr);
            int cx=(cr.right-cr.left)/2;
            int cy=(cr.bottom-cr.top)/2;
            POINT cur{};
            GetCursorPos(&cur);
            ScreenToClient(hWnd,&cur);
            gMouseDX += cur.x - cx;
            gMouseDY += cur.y - cy;
            centerCursor(hWnd);
            return 0;
        }
        case WM_MOUSEWHEEL:{
            int delta=GET_WHEEL_DELTA_WPARAM(wParam);
            double factor=(delta>0)?1.12:0.89;
            if(gPhysicalCamera.trajectory==CameraTrajectoryMode::StableOrbit){
                gPhysicalCamera.radius=clampStableObserverRadius(gPhysicalCamera.radius*factor,gMass);
            } else {
                gPhysicalCamera.plungeRateScale=std::max(0.10,std::min(8.0,gPhysicalCamera.plungeRateScale*factor));
            }
            return 0;
        }
        case WM_ACTIVATE:
            if(LOWORD(wParam)==WA_INACTIVE && gMouseLook){
                gMouseLook=false;
                ReleaseCapture();
                ShowCursor(TRUE);
            }
            return 0;
    }
    return DefWindowProcW(hWnd,msg,wParam,lParam);
}

bool initWindow(){
    WNDCLASSW wc{};
    wc.style=CS_OWNDC;
    wc.lpfnWndProc=WndProc;
    wc.hInstance=GetModuleHandle(nullptr);
    wc.lpszClassName=L"BHWnd";
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(IDC_ARROW));
    if(!RegisterClassW(&wc)) return false;
    DWORD style=WS_OVERLAPPEDWINDOW|WS_VISIBLE;
    RECT r{0,0,gWidth,gHeight};
    AdjustWindowRect(&r,style,FALSE);
    gWnd=CreateWindowW(wc.lpszClassName,L"Black Hole",style,CW_USEDEFAULT,CW_USEDEFAULT,
        r.right-r.left,r.bottom-r.top,nullptr,nullptr,wc.hInstance,nullptr);
    if(!gWnd) return false;
    gDC=GetDC(gWnd);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize=sizeof(pfd);
    pfd.nVersion=1;
    pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    pfd.iPixelType=PFD_TYPE_RGBA;
    pfd.cColorBits=24;
    pfd.cDepthBits=24;
    pfd.iLayerType=PFD_MAIN_PLANE;
    int pf=ChoosePixelFormat(gDC,&pfd);
    if(!pf) return false;
    if(!SetPixelFormat(gDC,pf,&pfd)) return false;
    gGL=wglCreateContext(gDC);
    if(!gGL) return false;
    if(!wglMakeCurrent(gDC,gGL)) return false;
    glViewport(0,0,gWidth,gHeight);
    typedef BOOL (APIENTRY *PFNWGLSWAPINTERVALEXTPROC)(int);
    PFNWGLSWAPINTERVALEXTPROC swapInterval=(PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
    if(swapInterval) swapInterval(0);
    setupGLState();
    initHudFont();
    return true;
}
