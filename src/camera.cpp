#include "app.hpp"
#include <algorithm>

void updateCamera(double dt){
    double cy=std::cos(gYaw), sy=std::sin(gYaw);
    double cp=std::cos(gPitch), sp=std::sin(gPitch);
    gFwd={cp*sy, sp, -cp*cy};
    gRight=norm(cross(gFwd,{0,1,0}));
    gUp=cross(gRight,gFwd);
    double speed=5.0; double boost=(gKeys[VK_SHIFT]?2.5:1.0);
    Vec3 move{0,0,0};
    if(gKeys['W']) move=add(move,mul(gFwd, speed*boost*dt));
    if(gKeys['S']) move=add(move,mul(gFwd,-speed*boost*dt));
    if(gKeys['A']) move=add(move,mul(gRight,-speed*boost*dt));
    if(gKeys['D']) move=add(move,mul(gRight, speed*boost*dt));
    gCamPos=add(gCamPos, move);
    gDiskN=norm({0.0,0.35,1.0});
}

