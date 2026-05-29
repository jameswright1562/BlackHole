#include "../src/physics.hpp"

#include <cmath>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void expectNear(double actual, double expected, double tolerance, const std::string& name) {
    if (std::abs(actual - expected) > tolerance) {
        std::cerr << name << " expected " << expected << " +/- " << tolerance
                  << " but got " << actual << "\n";
        ++failures;
    }
}

void expectTrue(bool value, const std::string& name) {
    if (!value) {
        std::cerr << name << " was false\n";
        ++failures;
    }
}

void testM87PresetMatchesEhtReference() {
    const BlackHolePreset& preset = m87Preset();
    expectTrue(std::string(preset.name) == "M87*", "M87 preset name");
    expectNear(preset.massSolar, 6.5e9, 1.0e6, "M87 mass");
    expectNear(preset.distanceMpc, 16.8, 0.05, "M87 distance");
    expectNear(preset.observedCrescentMicroArcsec, 42.0, 0.01, "M87 crescent diameter");
}

void testM87SchwarzschildRadiusIsSolarSystemScale() {
    const double radiusAu = schwarzschildRadiusAu(m87Preset().massSolar);
    expectNear(radiusAu, 128.2, 0.8, "M87 Schwarzschild radius AU");
    expectTrue(radiusAu > 120.0, "M87 event horizon is larger than Pluto orbit scale");
}

void testSchwarzschildShadowPredictionIsCloseToObservedM87Crescent() {
    const BlackHolePreset& preset = m87Preset();
    const double predicted = apparentSchwarzschildShadowDiameterMicroArcsec(
        preset.massSolar,
        preset.distanceMpc);
    expectNear(predicted, preset.observedCrescentMicroArcsec, 3.0, "M87 shadow diameter");
}

void testControlAdjustmentsClampToUsableRanges() {
    SimulationControls controls = defaultSimulationControls();
    controls.exposure = 1.0;
    controls.starDensity = 1.0;
    controls.diskTiltDeg = 17.0;
    controls.quality = 2;

    adjustExposure(controls, -100);
    adjustStarDensity(controls, 100);
    adjustDiskTilt(controls, 1000);
    adjustQuality(controls, 100);

    expectNear(controls.exposure, 0.15, 0.001, "minimum exposure clamp");
    expectNear(controls.starDensity, 4.0, 0.001, "maximum star density clamp");
    expectNear(controls.diskTiltDeg, 82.0, 0.001, "maximum disk tilt clamp");
    expectTrue(controls.quality == 4, "maximum quality clamp");
}

void testStarFieldIsDeterministicAndDirectionSpace() {
    const Vec3 forward = norm({0.0, 0.0, -1.0});
    const Vec3 sideways = norm({1.0, 0.0, 0.0});
    const Color a = sampleStarField(forward, 12.5, 1.0);
    const Color b = sampleStarField(forward, 12.5, 1.0);
    const Color c = sampleStarField(sideways, 12.5, 1.0);

    expectNear(a.r, b.r, 1e-12, "star field deterministic red");
    expectNear(a.g, b.g, 1e-12, "star field deterministic green");
    expectNear(a.b, b.b, 1e-12, "star field deterministic blue");
    expectTrue(std::abs(a.r - c.r) + std::abs(a.g - c.g) + std::abs(a.b - c.b) > 1e-6,
               "star field depends on sky direction");
}

void testStableOrbitCameraCannotEnterUnstableOrbit() {
    const double m = 10.0;
    expectNear(eventHorizonRadius(m), 20.0, 1e-12, "event horizon radius");
    expectNear(iscoRadius(m), 60.0, 1e-12, "ISCO radius");
    expectNear(clampStableObserverRadius(1.0, m), 60.0, 1e-12, "observer radius clamps to ISCO");
    expectTrue(clampStableObserverRadius(1.0, m) > eventHorizonRadius(m),
               "stable observer radius stays outside event horizon");
}

void testPlungeCameraCanCrossEventHorizonPhysically() {
    PhysicalCameraState camera = defaultPhysicalCameraState(10.0);
    beginRadialPlunge(camera, 10.0);
    camera.radius = eventHorizonRadius(10.0) * 1.02;

    advancePhysicalCamera(camera, 10.0, 1.0);

    expectTrue(camera.trajectory == CameraTrajectoryMode::RadialPlunge,
               "camera remains in radial plunge mode");
    expectTrue(camera.radius < eventHorizonRadius(10.0),
               "plunge camera crosses event horizon");
    expectTrue(camera.radius > singularityGuardRadius(10.0),
               "plunge camera stops before singularity guard");
}

void testCircularOrbitRateFollowsSchwarzschildCoordinateRate() {
    const double m = 10.0;
    const double r = 60.0;
    expectNear(circularOrbitAngularRate(m, r), std::sqrt(m / (r * r * r)), 1e-12,
               "circular orbit angular rate");
    expectNear(localCircularOrbitSpeedFractionC(m, r), 0.5, 1e-12,
               "ISCO local circular speed is half light speed");
}

void testPhysicalCameraStateProducesStablePositionAndLooksAtBlackHole() {
    PhysicalCameraState camera{};
    camera.radius = 1.0;
    camera.inclinationDeg = 72.0;
    camera.azimuthRad = 0.25;
    camera.manualLookYaw = 0.0;
    camera.manualLookPitch = 0.0;

    PhysicalCameraFrame frame = makePhysicalCameraFrame(camera, 10.0);

    expectNear(len(frame.position), iscoRadius(10.0), 1e-9, "camera frame radius");
    expectTrue(dot(norm(mul(frame.position, -1.0)), frame.forward) > 0.999,
               "default physical camera looks at the black hole");
}

void testMountedCameraCanLookOutwardDuringPlunge() {
    PhysicalCameraState camera = defaultPhysicalCameraState(10.0);
    beginRadialPlunge(camera, 10.0);
    camera.radius = eventHorizonRadius(10.0) * 0.8;
    camera.manualLookYaw = 3.14159265358979323846;
    camera.manualLookPitch = 0.0;

    PhysicalCameraFrame frame = makePhysicalCameraFrame(camera, 10.0);

    expectTrue(dot(norm(frame.position), frame.forward) > 0.999,
               "180-degree mounted-camera yaw looks outward at stars");
}

void testDiskBasisIsStableAndOrthonormal() {
    const Vec3 normal = diskNormalFromAngles(17.0, -28.0);
    DiskBasis basis = makeDiskBasis(normal);

    expectNear(dot(basis.u, basis.v), 0.0, 1e-12, "disk basis axes orthogonal");
    expectNear(dot(basis.u, normal), 0.0, 1e-12, "disk basis u lies in disk plane");
    expectNear(dot(basis.v, normal), 0.0, 1e-12, "disk basis v lies in disk plane");
    expectNear(len(basis.u), 1.0, 1e-12, "disk basis u normalized");
    expectNear(len(basis.v), 1.0, 1e-12, "disk basis v normalized");
}

void testPhysicalCameraVelocityIsTangentialAndSubluminal() {
    PhysicalCameraState camera = defaultPhysicalCameraState(10.0);
    camera.orbitRateScale = 1.0;
    PhysicalCameraFrame frame = makePhysicalCameraFrame(camera, 10.0);

    expectNear(dot(norm(frame.position), frame.velocity), 0.0, 1e-12,
               "physical camera velocity is tangential");
    expectTrue(len(frame.velocity) > 0.0, "physical camera has orbital velocity");
    expectTrue(len(frame.velocity) < 1.0, "physical camera velocity is subluminal");
}

void testPlungeCameraVelocityPointsInward() {
    PhysicalCameraState camera = defaultPhysicalCameraState(10.0);
    beginRadialPlunge(camera, 10.0);
    camera.radius = eventHorizonRadius(10.0) * 0.75;
    PhysicalCameraFrame frame = makePhysicalCameraFrame(camera, 10.0);

    expectTrue(dot(norm(frame.position), frame.velocity) < 0.0,
               "plunge camera velocity points inward");
    expectTrue(len(frame.velocity) < 1.0, "plunge camera velocity remains numerically subluminal");
}

void testAberrationLeavesStaticCameraUnchangedAndPullsSideRayForward() {
    const Vec3 sideRay = norm({0.0, 0.0, -1.0});
    const Vec3 velocity = {0.2, 0.0, 0.0};
    const Vec3 staticRay = aberrateDirectionToStaticFrame(sideRay, {0.0, 0.0, 0.0});
    const Vec3 movingRay = aberrateDirectionToStaticFrame(sideRay, velocity);

    expectNear(dot(staticRay, sideRay), 1.0, 1e-12, "static camera ray unchanged");
    expectTrue(dot(movingRay, norm(velocity)) > 0.0, "moving camera ray aberrates toward velocity");
    expectNear(len(movingRay), 1.0, 1e-12, "aberrated ray normalized");
}

void testDiskImageWeightsKeepSecondaryImagesVisibleButDimmer() {
    const double direct = diskImageWeight(0);
    const double secondary = diskImageWeight(1);
    const double tertiary = diskImageWeight(2);

    expectNear(direct, 1.0, 1e-12, "direct disk image weight");
    expectTrue(secondary > 0.0 && secondary < direct, "secondary disk image dimmer");
    expectTrue(tertiary > 0.0 && tertiary < secondary, "tertiary disk image dimmer");
    expectNear(diskImageWeight(3), 0.0, 1e-12, "fourth disk image ignored");
}

void testRayPlaneBasisRemainsFiniteForCameraAlignedRays() {
    const Vec3 cameraPos{0.0, 0.0, 60.0};
    const Vec3 inward = norm({0.0, 0.0, -1.0});
    const Vec3 outward = norm({0.0, 0.0, 1.0});
    const Vec3 fallbackForward{0.0, 0.0, -1.0};
    const Vec3 fallbackRight{1.0, 0.0, 0.0};

    const RayPlaneBasis inwardBasis = makeRayPlaneBasis(cameraPos, inward, fallbackForward, fallbackRight);
    const RayPlaneBasis outwardBasis = makeRayPlaneBasis(cameraPos, outward, fallbackForward, fallbackRight);

    expectTrue(inwardBasis.valid, "inward radial ray basis remains valid");
    expectTrue(outwardBasis.valid, "outward radial ray basis remains valid");
    expectNear(len(inwardBasis.normal), 1.0, 1e-12, "inward basis normal normalized");
    expectNear(len(inwardBasis.e1), 1.0, 1e-12, "inward basis e1 normalized");
    expectNear(len(inwardBasis.e2), 1.0, 1e-12, "inward basis e2 normalized");
    expectNear(dot(inwardBasis.e1, inwardBasis.e2), 0.0, 1e-12, "inward ray basis orthogonal");
    expectNear(len(outwardBasis.normal), 1.0, 1e-12, "outward basis normal normalized");
    expectNear(len(outwardBasis.e1), 1.0, 1e-12, "outward basis e1 normalized");
    expectNear(len(outwardBasis.e2), 1.0, 1e-12, "outward basis e2 normalized");
}

void testNearRadialAngularStepStaysContinuousAndBounded() {
    const double tinyPositive = rayAngularStep(1.0e-7, 0.0018);
    const double tinyNegative = rayAngularStep(-1.0e-7, 0.0018);
    const double normal = rayAngularStep(0.5, 0.0018);

    expectTrue(tinyPositive > 0.0, "positive near-radial ray still advances");
    expectTrue(tinyNegative < 0.0, "negative near-radial ray still advances");
    expectNear(tinyPositive / 1.0e-7, 0.08, 1e-12, "near-radial positive step is bounded");
    expectNear(tinyNegative / -1.0e-7, 0.08, 1e-12, "near-radial negative step is bounded");
    expectNear(normal, 0.0018, 1e-12, "ordinary angular ray uses base step");
    expectNear(rayAngularStep(0.0, 0.0018), 0.0, 1e-12, "exact radial ray remains explicit special case");
}

void testRelativisticColorShiftAddsBlueAndRemovesFlatGrey() {
    const Color warmDisk{0.75, 0.24, 0.04};
    const Color emptySpace{0.0, 0.0, 0.0};
    const Color mildBlueShifted = applyRelativisticColorShift(warmDisk, 1.25);
    const Color blueShifted = applyRelativisticColorShift(warmDisk, 2.2);
    const Color redShifted = applyRelativisticColorShift(warmDisk, 0.55);
    const Color shiftedEmpty = applyRelativisticColorShift(emptySpace, 3.5);

    expectTrue(mildBlueShifted.b > warmDisk.b + 0.25, "moderate blue shift is visible on the disk");
    expectTrue(blueShifted.b > warmDisk.b, "blue shift increases blue channel");
    expectTrue(blueShifted.b > warmDisk.b + 0.12, "blue shift is visually strong enough to read");
    expectTrue(blueShifted.b > blueShifted.g, "strong blue shift moves the color peak toward blue");
    expectTrue(blueShifted.r >= blueShifted.g, "blue-shifted disk remains warm-white, not grey");
    expectTrue(redShifted.r > redShifted.b, "red shift stays warm");
    expectTrue(std::abs(blueShifted.r - blueShifted.g) > 0.015 ||
               std::abs(blueShifted.g - blueShifted.b) > 0.015,
               "shifted color is not flat grey");
    expectNear(shiftedEmpty.r + shiftedEmpty.g + shiftedEmpty.b, 0.0, 1e-12,
               "blue shift never turns empty space into grey haze");
}

} // namespace

int main() {
    testM87PresetMatchesEhtReference();
    testM87SchwarzschildRadiusIsSolarSystemScale();
    testSchwarzschildShadowPredictionIsCloseToObservedM87Crescent();
    testControlAdjustmentsClampToUsableRanges();
    testStarFieldIsDeterministicAndDirectionSpace();
    testStableOrbitCameraCannotEnterUnstableOrbit();
    testPlungeCameraCanCrossEventHorizonPhysically();
    testCircularOrbitRateFollowsSchwarzschildCoordinateRate();
    testPhysicalCameraStateProducesStablePositionAndLooksAtBlackHole();
    testMountedCameraCanLookOutwardDuringPlunge();
    testDiskBasisIsStableAndOrthonormal();
    testPhysicalCameraVelocityIsTangentialAndSubluminal();
    testPlungeCameraVelocityPointsInward();
    testAberrationLeavesStaticCameraUnchangedAndPullsSideRayForward();
    testDiskImageWeightsKeepSecondaryImagesVisibleButDimmer();
    testRayPlaneBasisRemainsFiniteForCameraAlignedRays();
    testNearRadialAngularStepStaysContinuousAndBounded();
    testRelativisticColorShiftAddsBlueAndRemovesFlatGrey();

    if (failures != 0) {
        std::cerr << failures << " physics/control test failure(s)\n";
        return 1;
    }
    return 0;
}
