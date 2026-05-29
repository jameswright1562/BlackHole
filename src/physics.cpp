#include "physics.hpp"

#include <algorithm>
#include <cmath>

namespace {

constexpr double kPi = 3.1415926535897932384626433832795;
constexpr double kG = 6.67430e-11;
constexpr double kC = 299792458.0;
constexpr double kSolarMassKg = 1.98847e30;
constexpr double kAuMeters = 149597870700.0;
constexpr double kParsecMeters = 3.0856775814913673e16;
constexpr double kRadToMicroArcsec = (180.0 / kPi) * 3600.0 * 1.0e6;

double clamp(double value, double lo, double hi) {
    return std::max(lo, std::min(hi, value));
}

double mix(double a, double b, double t) {
    return a + (b - a) * t;
}

Color mix(Color a, Color b, double t) {
    return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t)};
}

double smoothstep(double edge0, double edge1, double x) {
    double t = clamp((x - edge0) / (edge1 - edge0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

double hash2(double x, double y) {
    double s = std::sin(x * 127.1 + y * 311.7) * 43758.5453123;
    return s - std::floor(s);
}

Color addColor(Color a, Color b) {
    return {a.r + b.r, a.g + b.g, a.b + b.b};
}

Color mulColor(Color c, double s) {
    return {c.r * s, c.g * s, c.b * s};
}

} // namespace

const BlackHolePreset& m87Preset() {
    static const BlackHolePreset preset{
        "M87*",
        6.5e9,
        16.8,
        42.0,
        10.0,
        17.0,
        -28.0,
        0.55
    };
    return preset;
}

const BlackHolePreset& sgrAPreset() {
    static const BlackHolePreset preset{
        "Sgr A*",
        4.0e6,
        0.0082,
        51.8,
        7.0,
        50.0,
        12.0,
        1.25
    };
    return preset;
}

const BlackHolePreset& presetByIndex(int index) {
    return index == 1 ? sgrAPreset() : m87Preset();
}

SimulationControls defaultSimulationControls() {
    SimulationControls controls{};
    applyPreset(controls, m87Preset());
    controls.exposure = 1.35;
    controls.starDensity = 1.5;
    controls.quality = 2;
    controls.showStars = true;
    controls.paused = false;
    controls.showHud = true;
    controls.presetIndex = 0;
    return controls;
}

void applyPreset(SimulationControls& controls, const BlackHolePreset& preset) {
    controls.diskTiltDeg = preset.diskTiltDeg;
    controls.diskTwistDeg = preset.diskTwistDeg;
    controls.diskSpin = preset.diskSpin;
    controls.presetIndex = (&preset == &sgrAPreset()) ? 1 : 0;
}

void adjustExposure(SimulationControls& controls, int steps) {
    controls.exposure = clamp(controls.exposure * std::pow(1.12, steps), 0.15, 8.0);
}

void adjustStarDensity(SimulationControls& controls, int steps) {
    controls.starDensity = clamp(controls.starDensity * std::pow(1.12, steps), 0.0, 4.0);
}

void adjustDiskTilt(SimulationControls& controls, int steps) {
    controls.diskTiltDeg = clamp(controls.diskTiltDeg + double(steps), 0.0, 82.0);
}

void adjustDiskTwist(SimulationControls& controls, int steps) {
    controls.diskTwistDeg += double(steps) * 2.0;
    while (controls.diskTwistDeg > 180.0) controls.diskTwistDeg -= 360.0;
    while (controls.diskTwistDeg < -180.0) controls.diskTwistDeg += 360.0;
}

void adjustDiskSpin(SimulationControls& controls, int steps) {
    controls.diskSpin = clamp(controls.diskSpin + double(steps) * 0.08, -3.0, 3.0);
}

void adjustQuality(SimulationControls& controls, int steps) {
    controls.quality = std::max(0, std::min(4, controls.quality + steps));
}

double gravitationalRadiusKm(double massSolar) {
    return (kG * massSolar * kSolarMassKg / (kC * kC)) / 1000.0;
}

double schwarzschildRadiusAu(double massSolar) {
    return (2.0 * gravitationalRadiusKm(massSolar) * 1000.0) / kAuMeters;
}

double apparentSchwarzschildShadowDiameterMicroArcsec(double massSolar, double distanceMpc) {
    const double rgMeters = gravitationalRadiusKm(massSolar) * 1000.0;
    const double distanceMeters = distanceMpc * 1.0e6 * kParsecMeters;
    const double shadowDiameterRadians = 2.0 * std::sqrt(27.0) * rgMeters / distanceMeters;
    return shadowDiameterRadians * kRadToMicroArcsec;
}

Vec3 diskNormalFromAngles(double tiltDeg, double twistDeg) {
    const double tilt = tiltDeg * kPi / 180.0;
    const double twist = twistDeg * kPi / 180.0;
    return norm({std::sin(tilt) * std::sin(twist), std::cos(tilt), std::sin(tilt) * std::cos(twist)});
}

DiskBasis makeDiskBasis(const Vec3& diskNormal) {
    Vec3 n = norm(diskNormal);
    Vec3 ref{0.0, 0.0, 1.0};
    if (std::abs(dot(n, ref)) > 0.92) ref = {1.0, 0.0, 0.0};
    DiskBasis basis{};
    basis.u = norm(cross(ref, n));
    basis.v = norm(cross(n, basis.u));
    return basis;
}

RayPlaneBasis makeRayPlaneBasis(const Vec3& cameraPosition,
                                const Vec3& rayDirection,
                                const Vec3& fallbackForward,
                                const Vec3& fallbackRight) {
    const Vec3 ray = norm(rayDirection);
    Vec3 normal = cross(cameraPosition, ray);
    if (len(normal) < 1e-10) normal = cross(fallbackForward, fallbackRight);
    if (len(normal) < 1e-10) normal = cross(ray, {0.0, 1.0, 0.0});
    if (len(normal) < 1e-10) normal = cross(ray, {1.0, 0.0, 0.0});
    normal = norm(normal);

    Vec3 e1 = cross(normal, {0.0, 1.0, 0.0});
    if (len(e1) < 1e-10) e1 = cross(normal, {1.0, 0.0, 0.0});
    if (len(e1) < 1e-10) e1 = fallbackRight;
    e1 = norm(e1);

    Vec3 e2 = norm(cross(normal, e1));
    const bool valid = len(normal) > 0.999 && len(e1) > 0.999 && len(e2) > 0.999;
    return {normal, e1, e2, valid};
}

double rayAngularStep(double tangentialComponent, double baseStep) {
    const double vphi = tangentialComponent;
    const double absVphi = std::abs(vphi);
    if (absVphi < 1e-12) return 0.0;
    const double maxStep = std::abs(baseStep);
    const double continuousStep = absVphi * 0.08;
    const double step = std::min(maxStep, continuousStep);
    return vphi >= 0.0 ? step : -step;
}

double diskRadiusInPlane(const Vec3& point, const Vec3& diskNormal) {
    Vec3 n = norm(diskNormal);
    Vec3 planar = sub(point, mul(n, dot(point, n)));
    return len(planar);
}

double diskImageWeight(int imageIndex) {
    if (imageIndex < 0 || imageIndex > 2) return 0.0;
    static const double weights[] = {1.0, 0.34, 0.13};
    return weights[imageIndex];
}

Color radioIntensityPalette(double intensity) {
    const double x = clamp(intensity, 0.0, 1.0);
    const Color deep{0.020, 0.004, 0.000};
    const Color red{0.420, 0.050, 0.010};
    const Color orange{0.960, 0.310, 0.045};
    const Color gold{1.000, 0.720, 0.260};
    const Color white{1.000, 0.930, 0.760};
    if (x < 0.32) return mix(deep, red, x / 0.32);
    if (x < 0.64) return mix(red, orange, (x - 0.32) / 0.32);
    if (x < 0.88) return mix(orange, gold, (x - 0.64) / 0.24);
    return mix(gold, white, (x - 0.88) / 0.12);
}

Color applyRelativisticColorShift(Color color, double dopplerFactor) {
    const double d = clamp(dopplerFactor, 0.20, 4.0);
    if (d >= 1.0) {
        const double t = clamp((d - 1.0) / 0.65, 0.0, 1.0);
        const double sourceMax = std::max(color.r, std::max(color.g, color.b));
        Color shifted = color;
        shifted.b = shifted.b * (1.0 + 1.80 * t) + sourceMax * 1.60 * t;
        shifted.g = shifted.g * (1.0 + 0.20 * t) + sourceMax * 0.16 * t;
        shifted.r *= 1.0 - 0.14 * t;
        return shifted;
    }
    const double t = clamp((1.0 - d) / 0.75, 0.0, 1.0);
    Color shifted = color;
    shifted.b *= 1.0 - 0.82 * t;
    shifted.g *= 1.0 - 0.46 * t;
    shifted.r *= 1.0 + 0.10 * t;
    return shifted;
}

Color sampleStarField(const Vec3& direction, double timeSec, double density) {
    const Vec3 d = norm(direction);
    const double starDensity = clamp(density, 0.0, 4.0);
    const double lon = std::atan2(d.z, d.x) / (2.0 * kPi) + 0.5;
    const double lat = std::asin(clamp(d.y, -1.0, 1.0)) / kPi + 0.5;
    const double bandCenter = 0.07 * std::sin(5.0 * lon + 0.35) + 0.03 * std::sin(17.0 * lon);
    const double band = std::exp(-std::pow((lat - 0.5 - bandCenter) / 0.090, 2.0));
    Color color{0.00012, 0.00014, 0.00022};
    color = addColor(color, mulColor({0.0045, 0.0032, 0.0020}, band * starDensity));

    const double gridX = std::floor(lon * 620.0);
    const double gridY = std::floor(lat * 310.0);
    const double localX = lon * 620.0 - gridX;
    const double localY = lat * 310.0 - gridY;
    const double rnd = hash2(gridX, gridY);
    const double threshold = 1.0 - 0.0055 * starDensity;
    if (rnd > threshold) {
        const double sx = hash2(gridX + 19.0, gridY + 3.0);
        const double sy = hash2(gridX + 7.0, gridY + 23.0);
        const double dx = localX - sx;
        const double dy = localY - sy;
        const double dist = std::sqrt(dx * dx + dy * dy);
        const double size = mix(0.018, 0.060, hash2(gridX + 31.0, gridY + 47.0));
        const double glow = smoothstep(size, 0.0, dist);
        const double twinkle = 0.88 + 0.12 * std::sin(timeSec * 1.4 + rnd * 80.0);
        const Color warm{1.0, 0.82, 0.58};
        const Color cool{0.68, 0.78, 1.0};
        Color star = mix(cool, warm, hash2(gridX + 5.0, gridY + 11.0));
        color = addColor(color, mulColor(star, glow * twinkle * 2.4));
    }
    return color;
}

Color toneMap(Color color, double exposure) {
    color = mulColor(color, exposure);
    auto map = [](double v) {
        v = std::max(0.0, v);
        v = v / (1.0 + v);
        return std::pow(clamp(v, 0.0, 1.0), 1.0 / 2.2);
    };
    return {map(color.r), map(color.g), map(color.b)};
}

double eventHorizonRadius(double renderMass) {
    return 2.0 * std::max(1.0, renderMass);
}

double photonSphereRadius(double renderMass) {
    return 3.0 * std::max(1.0, renderMass);
}

double iscoRadius(double renderMass) {
    return 6.0 * std::max(1.0, renderMass);
}

double singularityGuardRadius(double renderMass) {
    return 0.35 * std::max(1.0, renderMass);
}

double clampStableObserverRadius(double radius, double renderMass) {
    return std::max(radius, iscoRadius(renderMass));
}

double circularOrbitAngularRate(double renderMass, double radius) {
    const double m = std::max(1.0, renderMass);
    const double r = clampStableObserverRadius(radius, m);
    return std::sqrt(m / (r * r * r));
}

double localCircularOrbitSpeedFractionC(double renderMass, double radius) {
    const double m = std::max(1.0, renderMass);
    const double r = clampStableObserverRadius(radius, m);
    return std::sqrt(m / std::max(1e-9, r - 2.0 * m));
}

double radialFreefallSpeedFractionC(double renderMass, double radius) {
    const double m = std::max(1.0, renderMass);
    const double r = std::max(singularityGuardRadius(m), radius);
    return std::min(0.995, std::sqrt(2.0 * m / r));
}

PhysicalCameraState defaultPhysicalCameraState(double renderMass) {
    PhysicalCameraState camera{};
    camera.trajectory = CameraTrajectoryMode::StableOrbit;
    camera.radius = 60.0 * std::max(1.0, renderMass);
    camera.inclinationDeg = 78.0;
    camera.azimuthRad = 0.0;
    camera.orbitRateScale = 1.0;
    camera.plungeRateScale = 1.0;
    camera.manualLookYaw = 0.0;
    camera.manualLookPitch = 0.0;
    return camera;
}

void beginRadialPlunge(PhysicalCameraState& camera, double renderMass) {
    camera.trajectory = CameraTrajectoryMode::RadialPlunge;
    camera.plungeRateScale = std::max(camera.plungeRateScale, 6.0);
    camera.radius = std::max(camera.radius, singularityGuardRadius(renderMass) * 1.05);
}

void restoreStableOrbit(PhysicalCameraState& camera, double renderMass) {
    camera.trajectory = CameraTrajectoryMode::StableOrbit;
    camera.radius = clampStableObserverRadius(camera.radius, renderMass);
}

void advancePhysicalCamera(PhysicalCameraState& camera, double renderMass, double dt) {
    if (dt <= 0.0) return;
    if (camera.trajectory == CameraTrajectoryMode::RadialPlunge) {
        const double m = std::max(1.0, renderMass);
        const double speed = radialFreefallSpeedFractionC(m, camera.radius);
        camera.radius = std::max(singularityGuardRadius(m) * 1.01,
                                 camera.radius - speed * camera.plungeRateScale * m * 2.5 * dt);
        camera.azimuthRad += circularOrbitAngularRate(m, std::max(camera.radius, iscoRadius(m))) *
                              camera.orbitRateScale * 0.35 * dt;
    } else {
        camera.radius = clampStableObserverRadius(camera.radius, renderMass);
        camera.azimuthRad += circularOrbitAngularRate(renderMass, camera.radius) *
                              camera.orbitRateScale * dt;
    }
}

PhysicalCameraFrame makePhysicalCameraFrame(const PhysicalCameraState& camera, double renderMass) {
    PhysicalCameraFrame frame{};
    const double radius = camera.trajectory == CameraTrajectoryMode::RadialPlunge
        ? std::max(camera.radius, singularityGuardRadius(renderMass))
        : clampStableObserverRadius(camera.radius, renderMass);
    const double inc = clamp(camera.inclinationDeg, 1.0, 179.0) * kPi / 180.0;
    const double az = camera.azimuthRad;

    frame.position = {
        radius * std::sin(inc) * std::sin(az),
        radius * std::cos(inc),
        radius * std::sin(inc) * std::cos(az)
    };

    Vec3 radialOut = norm(frame.position);
    Vec3 orbitalForward = norm({std::cos(az), 0.0, -std::sin(az)});
    Vec3 baseForward = mul(radialOut, -1.0);
    Vec3 baseRight = norm(cross(baseForward, {0.0, 1.0, 0.0}));
    if (len(baseRight) < 1e-9) baseRight = orbitalForward;
    Vec3 baseUp = norm(cross(baseRight, baseForward));

    const double yaw = camera.manualLookYaw;
    const double pitch = camera.manualLookPitch;
    Vec3 yawForward = norm(add(mul(baseForward, std::cos(yaw)), mul(baseRight, std::sin(yaw))));
    Vec3 yawRight = norm(cross(yawForward, baseUp));
    if (len(yawRight) < 1e-9) yawRight = baseRight;
    Vec3 yawUp = norm(cross(yawRight, yawForward));
    Vec3 forward = norm(add(mul(yawForward, std::cos(pitch)), mul(yawUp, std::sin(pitch))));
    Vec3 right = norm(cross(forward, {0.0, 1.0, 0.0}));
    if (len(right) < 1e-9) right = baseRight;
    Vec3 up = norm(cross(right, forward));

    frame.forward = forward;
    frame.right = right;
    frame.up = up;
    frame.radius = radius;
    frame.angularRate = circularOrbitAngularRate(renderMass, std::max(radius, iscoRadius(renderMass)));
    if (camera.trajectory == CameraTrajectoryMode::RadialPlunge) {
        const double radialSpeed = radialFreefallSpeedFractionC(renderMass, radius);
        const double tangential = std::min(0.25, localCircularOrbitSpeedFractionC(renderMass, iscoRadius(renderMass)) *
                                                 std::abs(camera.orbitRateScale) * 0.35);
        const double directionSign = camera.orbitRateScale >= 0.0 ? 1.0 : -1.0;
        frame.velocity = add(mul(radialOut, -radialSpeed), mul(orbitalForward, tangential * directionSign));
        const double speed = len(frame.velocity);
        if (speed > 0.995) frame.velocity = mul(frame.velocity, 0.995 / speed);
        frame.localSpeedFractionC = len(frame.velocity);
    } else {
        frame.localSpeedFractionC = std::min(0.95, localCircularOrbitSpeedFractionC(renderMass, radius) *
                                                   std::abs(camera.orbitRateScale));
        const double directionSign = camera.orbitRateScale >= 0.0 ? 1.0 : -1.0;
        frame.velocity = mul(orbitalForward, frame.localSpeedFractionC * directionSign);
    }
    return frame;
}

Vec3 aberrateDirectionToStaticFrame(const Vec3& localDirection, const Vec3& observerVelocity) {
    const Vec3 n = norm(localDirection);
    const double beta2 = dot(observerVelocity, observerVelocity);
    if (beta2 < 1e-12) return n;
    const double beta = std::sqrt(beta2);
    const Vec3 b = mul(observerVelocity, 1.0 / beta);
    const double gamma = 1.0 / std::sqrt(std::max(1e-9, 1.0 - beta2));
    const double parallel = dot(n, b);
    const Vec3 nParallel = mul(b, parallel);
    const Vec3 nPerp = sub(n, nParallel);
    const double denom = 1.0 + beta * parallel;
    Vec3 transformed = add(mul(b, (parallel + beta) / denom), mul(nPerp, 1.0 / (gamma * denom)));
    return norm(transformed);
}
