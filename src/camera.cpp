#include "app.hpp"
#include <algorithm>

static const double kMouseSens=0.0022;
static const double kLookSpeed=1.4;

void updateCamera(double dt){
    if(gMouseLook){
        gPhysicalCamera.manualLookYaw   += gMouseDX * kMouseSens;
        gPhysicalCamera.manualLookPitch -= gMouseDY * kMouseSens;
        gMouseDX=0;
        gMouseDY=0;
    }
    if(gKeys[VK_LEFT])  gPhysicalCamera.manualLookYaw -= kLookSpeed * dt;
    if(gKeys[VK_RIGHT]) gPhysicalCamera.manualLookYaw += kLookSpeed * dt;
    if(gKeys[VK_UP])    gPhysicalCamera.manualLookPitch += kLookSpeed * dt;
    if(gKeys[VK_DOWN])  gPhysicalCamera.manualLookPitch -= kLookSpeed * dt;
    const double pi=3.14159265358979323846;
    while(gPhysicalCamera.manualLookYaw>pi) gPhysicalCamera.manualLookYaw-=2.0*pi;
    while(gPhysicalCamera.manualLookYaw<-pi) gPhysicalCamera.manualLookYaw+=2.0*pi;
    gPhysicalCamera.manualLookPitch=std::max(-1.45,std::min(1.45,gPhysicalCamera.manualLookPitch));

    const double boost=(gKeys[VK_SHIFT]?3.0:1.0);
    const double radiusStep=18.0*gMass*boost*dt;
    const double angleStep=0.70*boost*dt;
    const double inclinationStep=35.0*boost*dt;

    if(gPhysicalCamera.trajectory==CameraTrajectoryMode::StableOrbit){
        if(gKeys['W']) gPhysicalCamera.radius-=radiusStep;
        if(gKeys['S']) gPhysicalCamera.radius+=radiusStep;
    } else {
        if(gKeys['W']) gPhysicalCamera.plungeRateScale=std::min(8.0,gPhysicalCamera.plungeRateScale+1.2*dt*boost);
        if(gKeys['S']) gPhysicalCamera.plungeRateScale=std::max(0.10,gPhysicalCamera.plungeRateScale-1.2*dt*boost);
    }
    if(gKeys['A']) gPhysicalCamera.azimuthRad-=angleStep;
    if(gKeys['D']) gPhysicalCamera.azimuthRad+=angleStep;
    if(gKeys['Q'] || gKeys[VK_CONTROL]) gPhysicalCamera.inclinationDeg-=inclinationStep;
    if(gKeys['E'] || gKeys[VK_SPACE]) gPhysicalCamera.inclinationDeg+=inclinationStep;

    if(!gControls.paused) advancePhysicalCamera(gPhysicalCamera,gMass,dt);

    if(gPhysicalCamera.trajectory==CameraTrajectoryMode::StableOrbit){
        gPhysicalCamera.radius=clampStableObserverRadius(gPhysicalCamera.radius,gMass);
    } else {
        gPhysicalCamera.radius=std::max(gPhysicalCamera.radius,singularityGuardRadius(gMass)*1.01);
    }
    gPhysicalCamera.inclinationDeg=std::max(5.0,std::min(175.0,gPhysicalCamera.inclinationDeg));

    gDiskN=diskNormalFromAngles(gControls.diskTiltDeg,gControls.diskTwistDeg);
    gPhysicalFrame=makePhysicalCameraFrame(gPhysicalCamera,gMass);
    gCamPos=gPhysicalFrame.position;
    gFwd=gPhysicalFrame.forward;
    gRight=gPhysicalFrame.right;
    gUp=gPhysicalFrame.up;
}

void resetCamera(){
    gPhysicalCamera=defaultPhysicalCameraState(gMass);
    gFov=0.42;
    updateCamera(0.0);
}

void activatePreset(int index, bool resetView){
    const BlackHolePreset& preset=presetByIndex(index);
    gActivePreset=&preset;
    applyPreset(gControls,preset);
    gMass=preset.renderMass;
    gDiskN=diskNormalFromAngles(gControls.diskTiltDeg,gControls.diskTwistDeg);
    if(resetView) resetCamera();
    else {
        if(gPhysicalCamera.trajectory==CameraTrajectoryMode::StableOrbit){
            gPhysicalCamera.radius=clampStableObserverRadius(gPhysicalCamera.radius,gMass);
        } else {
            gPhysicalCamera.radius=std::max(gPhysicalCamera.radius,singularityGuardRadius(gMass)*1.01);
        }
        updateCamera(0.0);
    }
}
