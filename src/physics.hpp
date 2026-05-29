#pragma once

#include "vec3.hpp"

struct Color {
    double r, g, b;
};

struct BlackHolePreset {
    const char* name;
    double massSolar;
    double distanceMpc;
    double observedCrescentMicroArcsec;
    double renderMass;
    double diskTiltDeg;
    double diskTwistDeg;
    double diskSpin;
};

struct SimulationControls {
    double exposure;
    double starDensity;
    double diskTiltDeg;
    double diskTwistDeg;
    double diskSpin;
    int quality;
    bool showStars;
    bool paused;
    bool showHud;
    int presetIndex;
};

enum class CameraTrajectoryMode {
    StableOrbit,
    RadialPlunge
};

struct PhysicalCameraState {
    CameraTrajectoryMode trajectory;
    double radius;
    double inclinationDeg;
    double azimuthRad;
    double orbitRateScale;
    double plungeRateScale;
    double manualLookYaw;
    double manualLookPitch;
};

struct PhysicalCameraFrame {
    Vec3 position;
    Vec3 forward;
    Vec3 right;
    Vec3 up;
    Vec3 velocity;
    double radius;
    double angularRate;
    double localSpeedFractionC;
};

struct DiskBasis {
    Vec3 u;
    Vec3 v;
};

struct RayPlaneBasis {
    Vec3 normal;
    Vec3 e1;
    Vec3 e2;
    bool valid;
};

const BlackHolePreset& m87Preset();
const BlackHolePreset& sgrAPreset();
const BlackHolePreset& presetByIndex(int index);

SimulationControls defaultSimulationControls();
void applyPreset(SimulationControls& controls, const BlackHolePreset& preset);
void adjustExposure(SimulationControls& controls, int steps);
void adjustStarDensity(SimulationControls& controls, int steps);
void adjustDiskTilt(SimulationControls& controls, int steps);
void adjustDiskTwist(SimulationControls& controls, int steps);
void adjustDiskSpin(SimulationControls& controls, int steps);
void adjustQuality(SimulationControls& controls, int steps);

double gravitationalRadiusKm(double massSolar);
double schwarzschildRadiusAu(double massSolar);
double apparentSchwarzschildShadowDiameterMicroArcsec(double massSolar, double distanceMpc);
double eventHorizonRadius(double renderMass);
double photonSphereRadius(double renderMass);
double iscoRadius(double renderMass);
double singularityGuardRadius(double renderMass);
double clampStableObserverRadius(double radius, double renderMass);
double circularOrbitAngularRate(double renderMass, double radius);
double localCircularOrbitSpeedFractionC(double renderMass, double radius);
double radialFreefallSpeedFractionC(double renderMass, double radius);
PhysicalCameraState defaultPhysicalCameraState(double renderMass);
void beginRadialPlunge(PhysicalCameraState& camera, double renderMass);
void restoreStableOrbit(PhysicalCameraState& camera, double renderMass);
void advancePhysicalCamera(PhysicalCameraState& camera, double renderMass, double dt);
PhysicalCameraFrame makePhysicalCameraFrame(const PhysicalCameraState& camera, double renderMass);
Vec3 aberrateDirectionToStaticFrame(const Vec3& localDirection, const Vec3& observerVelocity);
Vec3 diskNormalFromAngles(double tiltDeg, double twistDeg);
DiskBasis makeDiskBasis(const Vec3& diskNormal);
RayPlaneBasis makeRayPlaneBasis(const Vec3& cameraPosition,
                                const Vec3& rayDirection,
                                const Vec3& fallbackForward,
                                const Vec3& fallbackRight);
double rayAngularStep(double tangentialComponent, double baseStep);
double diskRadiusInPlane(const Vec3& point, const Vec3& diskNormal);
double diskImageWeight(int imageIndex);
Color radioIntensityPalette(double intensity);
Color applyRelativisticColorShift(Color color, double dopplerFactor);
Color sampleStarField(const Vec3& direction, double timeSec, double density);
Color toneMap(Color color, double exposure);
