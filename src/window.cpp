#include "app.hpp"

LRESULT CALLBACK WndProc(HWND hWnd,UINT msg,WPARAM wParam,LPARAM lParam){
    switch(msg){
        case WM_DESTROY: gRunning=false; PostQuitMessage(0); return 0;
        case WM_SIZE: gWidth=LOWORD(lParam); gHeight=HIWORD(lParam); glViewport(0,0,gWidth,gHeight); return 0;
        case WM_KEYUP: if(wParam<256) gKeys[wParam]=false; return 0;
        case WM_KEYDOWN:
            if(wParam<256) gKeys[wParam]=true;
            if(wParam==VK_LEFT) gYaw-=0.05;
            else if(wParam==VK_RIGHT) gYaw+=0.05;
            else if(wParam==VK_UP) gPitch+=0.05;
            else if(wParam==VK_DOWN) gPitch-=0.05;
            else if(wParam=='Z') gCamDist=std::max(2.0,gCamDist-0.5);
            else if(wParam=='X') gCamDist=std::min(50.0,gCamDist+0.5);
            if(gPitch>1.2) gPitch=1.2; if(gPitch<-1.2) gPitch=-1.2;
            return 0;
    }
    return DefWindowProcW(hWnd,msg,wParam,lParam);
}

bool initWindow(){
    WNDCLASSW wc{}; wc.style=CS_OWNDC; wc.lpfnWndProc=WndProc; wc.hInstance=GetModuleHandle(nullptr); wc.lpszClassName=L"BHWnd"; wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(IDC_ARROW));
    if(!RegisterClassW(&wc)) return false;
    DWORD style=WS_OVERLAPPEDWINDOW|WS_VISIBLE;
    RECT r{0,0,gWidth,gHeight}; AdjustWindowRect(&r,style,FALSE);
    gWnd=CreateWindowW(wc.lpszClassName,L"Black Hole",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,wc.hInstance,nullptr);
    if(!gWnd) return false;
    gDC=GetDC(gWnd);
    PIXELFORMATDESCRIPTOR pfd{}; pfd.nSize=sizeof(pfd); pfd.nVersion=1; pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER; pfd.iPixelType=PFD_TYPE_RGBA; pfd.cColorBits=24; pfd.cDepthBits=24; pfd.iLayerType=PFD_MAIN_PLANE;
    int pf=ChoosePixelFormat(gDC,&pfd); if(!pf) return false; if(!SetPixelFormat(gDC,pf,&pfd)) return false;
    gGL=wglCreateContext(gDC); if(!gGL) return false; if(!wglMakeCurrent(gDC,gGL)) return false;
    glViewport(0,0,gWidth,gHeight);
    typedef BOOL (APIENTRY *PFNWGLSWAPINTERVALEXTPROC)(int);
    PFNWGLSWAPINTERVALEXTPROC swapInterval=(PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
    if(swapInterval) swapInterval(0);
    return true;
}

