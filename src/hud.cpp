#include "app.hpp"

#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace {

GLuint gHudFontBase = 0;
HFONT gHudFont = nullptr;

std::string fixed(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

void drawPanel(float x, float y, float w, float h) {
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, 0.58f);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
    glColor4f(1.0f, 0.55f, 0.12f, 0.36f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawText(float x, float y, const std::string& text, float r, float g, float b) {
    if (!gHudFontBase || text.empty()) return;
    glDisable(GL_TEXTURE_2D);
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    glListBase(gHudFontBase);
    glCallLists((GLsizei)text.size(), GL_UNSIGNED_BYTE, text.c_str());
}

} // namespace

bool initHudFont() {
    if (gHudFontBase) return true;
    gHudFontBase = glGenLists(256);
    if (!gHudFontBase) return false;
    gHudFont = CreateFontW(
        -14, 0, 0, 0, FW_MEDIUM, FALSE, FALSE, FALSE, ANSI_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
        FIXED_PITCH | FF_MODERN, L"Consolas");
    HFONT oldFont = nullptr;
    if (gHudFont) oldFont = (HFONT)SelectObject(gDC, gHudFont);
    const BOOL ok = wglUseFontBitmapsW(gDC, 0, 256, gHudFontBase);
    if (oldFont) SelectObject(gDC, oldFont);
    return ok == TRUE;
}

void drawHud(double fps) {
    if (!gControls.showHud || !gHudFontBase || gWidth <= 0 || gHeight <= 0) return;

    if (p_glUseProgram) p_glUseProgram(0);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, (double)gWidth, (double)gHeight, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    const BlackHolePreset& preset = *gActivePreset;
    const double rsAu = schwarzschildRadiusAu(preset.massSolar);
    const double predictedShadow = apparentSchwarzschildShadowDiameterMicroArcsec(
        preset.massSolar, preset.distanceMpc);
    const bool plunging = gPhysicalCamera.trajectory == CameraTrajectoryMode::RadialPlunge;
    const double radiusRs = gPhysicalFrame.radius / eventHorizonRadius(gMass);

    std::vector<std::string> lines;
    lines.push_back(std::string("Black Hole Simulator  ") + preset.name +
                    "  GPU:" + (gGPU ? "on" : "off") + "  FPS:" + fixed(fps, 0));
    lines.push_back("M87 reference: 6.5e9 solar masses, 16.8 Mpc, EHT crescent 42 uas");
    lines.push_back("Physical scale: Rs " + fixed(rsAu, 1) + " AU, GR shadow " +
                    fixed(predictedShadow, 1) + " uas");
    lines.push_back("Render: M " + fixed(gMass, 1) + "  FOV " + fixed(gFov * 57.2958, 0) +
                    " deg  exposure " + fixed(gControls.exposure, 2) +
                    "  quality " + std::to_string(gControls.quality));
    lines.push_back("Camera: " + std::string(plunging ? "PLUNGE" : "ORBIT") +
                    "  r " + fixed(radiusRs, 2) +
                    " Rs  horizon 1.00 Rs  ISCO " + fixed(iscoRadius(gMass) / eventHorizonRadius(gMass), 1) +
                    " Rs  v " + fixed(gPhysicalFrame.localSpeedFractionC, 2) + "c");
    if(plunging){
        lines.push_back("Plunge: falling inward physically  rate " + fixed(gPhysicalCamera.plungeRateScale, 2) +
                        "x  W/S rate  R reset to external stable orbit");
    } else {
        lines.push_back("Orbit: O/L orbit rate " + fixed(gPhysicalCamera.orbitRateScale, 2) +
                        "x  F start physical plunge through horizon");
    }
    lines.push_back("Disk: tilt " + fixed(gControls.diskTiltDeg, 0) + " deg  twist " +
                    fixed(gControls.diskTwistDeg, 0) + " deg  spin " +
                    fixed(gControls.diskSpin, 2));
    lines.push_back("Stars: " + std::string(gControls.showStars ? "on" : "off") +
                    "  density " + fixed(gControls.starDensity, 2) +
                    "  time " + (gControls.paused ? "paused" : "running"));
    lines.push_back("Orbit W/S radius, A/D azimuth, Q/E inclination, wheel radius, Shift fast");
    lines.push_back("RMB/arrow full 360 mounted-camera look, Esc quit");
    lines.push_back("1 M87*  2 Sgr A*  [] mass  Z/X FOV  ,/. exposure  Y quality");
    lines.push_back("B/N stars  U/I disk tilt  J/K disk twist  C/V disk spin");
    lines.push_back("O/L orbit rate  F plunge  T stars  P pause orbit/time  R reset  H HUD");

    const float panelW = 790.0f;
    const float panelH = 22.0f + float(lines.size()) * 18.0f;
    drawPanel(14.0f, 14.0f, panelW, panelH);
    for (size_t i = 0; i < lines.size(); ++i) {
        const float brightness = i == 0 ? 1.0f : 0.82f;
        const float amber = i <= 2 ? 0.72f : 0.58f;
        drawText(28.0f, 40.0f + float(i) * 18.0f, lines[i], brightness, amber, 0.38f);
    }

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
}

void destroyHudFont() {
    if (gHudFontBase) {
        glDeleteLists(gHudFontBase, 256);
        gHudFontBase = 0;
    }
    if (gHudFont) {
        DeleteObject(gHudFont);
        gHudFont = nullptr;
    }
}
