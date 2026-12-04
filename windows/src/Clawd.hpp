// Fork: die Claude-Krabbe (Clawd) als Figur anstelle der Katze.
// Sie nutzt dieselbe Physik wie die Katze: Pfotenziele, Kopfdrehung, Blinzeln, Jagdmodus, Schlaf.
// Raster wie beim Maskottchen: Koerper 16 x 12, Aermchen 4 x 4, vier Beinchen 2 x 4.
#pragma once
#include <algorithm>
#include <cmath>
#include "CatPhysics.hpp"

namespace clawd {

inline bool g_active = false; // beim letzten Zeichnen war die Krabbe an
constexpr float U = 7.0f;     // ein Rasterpixel in Canvas-Einheiten

struct Frame { float cx, top; };

inline Frame frame(const CatPhysics& physics) {
    const float breath = std::sin(physics.time * 2.1f) * 1.6f;
    const float lie = std::clamp(physics.lieIntensity.value, 0.0f, 1.0f);
    return { CatPhysics::SeatAnchor.x + physics.bodyShiftX.value + physics.headYaw.value * 3.0f,
             238.0f - 16.0f * U + physics.headOffsetY.value * 0.6f + physics.headPitch.value * 3.0f + breath + lie * 22.0f };
}

inline Pt mouth(const CatPhysics& physics) {
    const Frame f = frame(physics);
    return { f.cx, f.top + 6.5f * U };
}

inline void draw(Gdiplus::Graphics& g, const CatPhysics& physics, bool whiteOutline) {
    using namespace Gdiplus;
    const Color bodyColor(255, 0xDA, 0x77, 0x58), shadeColor(255, 0xB9, 0x60, 0x3F), eyeColor(255, 0x1A, 0x19, 0x18);
    SolidBrush body(bodyColor), shade(shadeColor), eye(eyeColor), white(Color(255, 255, 255, 255)),
               blush(Color(255, 0xF4, 0xA3, 0x9A));
    const Frame f = frame(physics);
    const float cx = f.cx, top = f.top, bottom = top + 12 * U;
    const bool leftBusy = physics.leftPawTyping || physics.leftPawOnMouse;
    const bool rightBusy = physics.rightPawTyping;

    // Alle Teile erst als weisser Sticker-Rand, dann gefuellt (wie bei der Katze)
    GraphicsPath shape(FillModeWinding);
    shape.AddRectangle(RectF(cx - 8 * U, top, 16 * U, 12 * U));
    for (float col : { -8.0f, -4.0f, 2.0f, 6.0f })
        shape.AddRectangle(RectF(cx + col * U, bottom - 1, 2 * U, std::max(U, 238.0f - bottom + 1)));
    if (!leftBusy) shape.AddRectangle(RectF(cx - 12 * U, top + 4 * U, 4 * U + 1, 4 * U));
    if (!rightBusy) shape.AddRectangle(RectF(cx + 8 * U - 1, top + 4 * U, 4 * U + 1, 4 * U));
    if (whiteOutline) {
        Pen rim(Color(255, 255, 255, 255), 6.0f);
        rim.SetLineJoin(LineJoinRound);
        g.DrawPath(&rim, &shape);
    }
    g.FillPath(&body, &shape);
    g.FillRectangle(&shade, RectF(cx - 8 * U, bottom - U * 0.6f, 16 * U, U * 0.6f));

    // Augen: folgen dem Mauszeiger, blinzeln, werden bei der Jagd gross, im Schlaf zu Strichen
    const float lookX = std::clamp(physics.headYaw.value, -1.0f, 1.0f) * U * 0.9f;
    const float lookY = std::clamp(physics.headPitch.value, -1.0f, 1.0f) * U * 0.6f;
    const float hunt = std::clamp(physics.huntIntensity.value, 0.0f, 1.0f);
    const bool asleep = physics.sleepiness > 0.5f;
    const float blink = std::sin(std::clamp(physics.blinkProgress(), 0.0f, 1.0f) * 3.14159f);
    for (float side : { -5.0f, 5.0f }) {
        const float ex = cx + side * U + lookX, ey = top + 3 * U + lookY;
        if (asleep) {
            g.FillRectangle(&eye, RectF(ex - 1.5f * U, ey, 3 * U, U * 0.6f));
            continue;
        }
        const float w = 2 * U * (1 + 0.35f * hunt), h = std::max(U * 0.4f, w * (1 - 0.9f * blink));
        g.FillRectangle(&eye, RectF(ex - w / 2, ey - h / 2, w, h));
        if (hunt > 0.5f && blink < 0.3f) g.FillRectangle(&white, RectF(ex + w * 0.08f, ey - h * 0.38f, w * 0.25f, h * 0.25f));
    }
    if (asleep || hunt > 0.5f)
        for (float side : { -6.5f, 5.0f }) g.FillRectangle(&blush, RectF(cx + side * U + lookX * 0.5f, top + 5 * U, 1.5f * U, U * 0.8f));

    // Arme: schlichtes L. Das Seitenaermchen bleibt am Koerper, am Ende knickt es gerade nach unten
    // zur Taste bzw. Maus. Es kreuzt nie den Koerper.
    auto reach = [&](float side, float px, float py) {
        const float inner = cx + side * 8.0f * U;                       // Koerperflanke
        const float x = side < 0 ? std::min(px, cx - 10.5f * U) : std::max(px, cx + 10.5f * U);
        const float handY = std::max(py - 8.0f, top + 10 * U), half = 1.6f * U;
        const float armTop = top + 4 * U;
        GraphicsPath arm(FillModeWinding);
        const float x0 = std::min(inner, x - side * half), x1 = std::max(inner, x + side * half);
        arm.AddRectangle(RectF(std::min(x0, x1), armTop, std::fabs(x1 - x0), 3.2f * U));                 // Oberarm
        arm.AddRectangle(RectF(x - half, armTop, 2 * half, handY - armTop + half));                      // Unterarm
        if (whiteOutline) {
            Pen rim(Color(255, 255, 255, 255), 6.0f);
            g.DrawPath(&rim, &arm);
        }
        g.FillPath(&body, &arm);
        g.FillRectangle(&shade, RectF(x - half, handY + half - U * 0.6f, 2 * half, U * 0.6f));
    };
    if (leftBusy) reach(-1.0f, physics.leftPaw.x.value, physics.leftPaw.y.value);
    if (rightBusy) reach(1.0f, physics.rightPaw.x.value, physics.rightPaw.y.value);
}

} // namespace clawd
