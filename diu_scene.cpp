/*
 * =============================================================
 *  Project  : Daffodil International University Campus Scene
 *  Enhanced : More accurate DIU-inspired facade + day/night cycle
 *  Added    : UFO + Aliens Easter Egg Animation
 *
 *  Features :
 *    - DDA line utility
 *    - Midpoint circle outline utility
 *    - Animated day/night shift
 *    - Sun, moon, stars, clouds
 *    - Improved DIU-style building proportions
 *    - Better animated people
 *    - Window lighting at night
 *    - UFO scripted sequence (press U)
 *    - 5 aliens + animated banner
 *
 *  Controls :
 *    - A : Auto day/night cycle
 *    - D : Force day
 *    - N : Force night
 *    - U : Trigger UFO sequence
 *    - Q / ESC : Quit
 *
 *  Build (Windows MinGW):
 *    g++ diu_scene.cpp -o diuscene -lfreeglut -lopengl32 -lglu32
 *
 *  Build (Linux):
 *    g++ diu_scene.cpp -o diuscene -lGL -lGLU -lglut
 * =============================================================
 */

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glut.h>
#include <cmath>
#include <cstdlib>

const int   WIN_W = 1280;
const int   WIN_H = 720;
const float PI    = 3.1415926535f;
const int   NP    = 10;
const int   STAR_COUNT = 42;
const int   MID_SCALE  = 900;
const int   ALIEN_COUNT = 5;

struct Color {
    float r, g, b, a;
};

struct Star {
    float x, y, s, phase;
};

struct Person {
    float x, y;
    float speed;
    float phase;
    float scale;
    bool  right;
    bool  backpack;
    Color shirt;
};

enum AnimationState {
    UFO_IDLE,
    FLYING_IN,
    LANDING,
    OPENING_HATCH,
    ALIENS_EMERGING,
    DISPLAYING_BANNER
};

struct UFO {
    float x, y;
    float scale;
    float beamIntensity;
    float hatchOpenFactor;
    float rimPulse;
    float stateTimer;
    AnimationState state;
    bool active;
};

struct Alien {
    float x, y;
    float armAngle;
    float targetX, targetY;
    bool visible;
};

float cloudShift = 0.0f;
float flagPhase  = 0.0f;
float dayPhase   = 0.0f;

bool  autoCycle      = true;
float manualDaylight = 1.0f;

Star   stars[STAR_COUNT];
Person people[NP];
UFO    ufo;
Alien  aliens[ALIEN_COUNT];

float bannerScale = 0.0f;
float bannerWave  = 0.0f;

/* ------------------------------------------------------------- */
/* Utility                                                       */
/* ------------------------------------------------------------- */
Color C(float r, float g, float b, float a = 1.0f) {
    Color c = { r, g, b, a };
    return c;
}

float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

float smoothstep(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

Color mixColor(Color a, Color b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    return C(
        lerpf(a.r, b.r, t),
        lerpf(a.g, b.g, t),
        lerpf(a.b, b.b, t),
        lerpf(a.a, b.a, t)
    );
}

void setColor(Color c) {
    glColor4f(c.r, c.g, c.b, c.a);
}

float getDaylight() {
    if (!autoCycle) return manualDaylight;
    return 0.5f * (sinf(dayPhase) + 1.0f);
}

/* ------------------------------------------------------------- */
/* Primitive Drawing                                             */
/* ------------------------------------------------------------- */
void rect(float x, float y, float w, float h, Color c) {
    setColor(c);
    glBegin(GL_QUADS);
    glVertex2f(x,     y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x,     y + h);
    glEnd();
}

void quad(float x1, float y1, float x2, float y2,
          float x3, float y3, float x4, float y4, Color c) {
    setColor(c);
    glBegin(GL_QUADS);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glVertex2f(x3, y3);
    glVertex2f(x4, y4);
    glEnd();
}

void filledCircle(float cx, float cy, float r, Color c) {
    setColor(c);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 360; ++i) {
        float a = i * PI / 180.0f;
        glVertex2f(cx + r * cosf(a), cy + r * sinf(a));
    }
    glEnd();
}

void filledEllipse(float cx, float cy, float rx, float ry, Color c) {
    setColor(c);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 360; ++i) {
        float a = i * PI / 180.0f;
        glVertex2f(cx + rx * cosf(a), cy + ry * sinf(a));
    }
    glEnd();
}

/* DDA Line */
void ddaLine(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1, dy = y2 - y1;
    int steps = (int)((fabs(dx) > fabs(dy) ? fabs(dx) : fabs(dy)) * 700.0f);
    if (steps <= 0) return;

    float xi = dx / steps;
    float yi = dy / steps;

    glBegin(GL_POINTS);
    for (int i = 0; i <= steps; ++i) {
        glVertex2f(x1, y1);
        x1 += xi;
        y1 += yi;
    }
    glEnd();
}

/* Midpoint Circle Outline */
void plotCircle8(float cx, float cy, int x, int y) {
    float fx = (float)x / MID_SCALE;
    float fy = (float)y / MID_SCALE;

    glVertex2f(cx + fx, cy + fy);
    glVertex2f(cx - fx, cy + fy);
    glVertex2f(cx + fx, cy - fy);
    glVertex2f(cx - fx, cy - fy);

    glVertex2f(cx + fy, cy + fx);
    glVertex2f(cx - fy, cy + fx);
    glVertex2f(cx + fy, cy - fx);
    glVertex2f(cx - fy, cy - fx);
}

void midpointCircleOutline(float cx, float cy, float r, Color c) {
    int R = (int)(r * MID_SCALE);
    int x = 0;
    int y = R;
    int d = 1 - R;

    setColor(c);
    glBegin(GL_POINTS);
    while (x <= y) {
        plotCircle8(cx, cy, x, y);
        if (d < 0) d += 2 * x + 3;
        else {
            d += 2 * (x - y) + 5;
            --y;
        }
        ++x;
    }
    glEnd();
}

void drawBitmapText(float x, float y, void* font, const char* txt, Color c) {
    setColor(c);
    glRasterPos2f(x, y);
    for (const char* p = txt; *p; ++p)
        glutBitmapCharacter(font, *p);
}

/* ------------------------------------------------------------- */
/* Sky / Atmosphere                                              */
/* ------------------------------------------------------------- */
void drawSky(float daylight) {
    float twilight = 1.0f - fabsf(daylight - 0.5f) * 2.0f;
    twilight = clampf(twilight, 0.0f, 1.0f);

    Color topDay = C(0.36f, 0.72f, 0.96f);
    Color midDay = C(0.64f, 0.88f, 1.00f);
    Color botDay = C(0.90f, 0.96f, 1.00f);

    Color topNight = C(0.02f, 0.04f, 0.10f);
    Color midNight = C(0.04f, 0.08f, 0.16f);
    Color botNight = C(0.09f, 0.12f, 0.22f);

    Color top = mixColor(topNight, topDay, daylight);
    Color mid = mixColor(midNight, midDay, daylight);
    Color bot = mixColor(botNight, botDay, daylight);

    glBegin(GL_QUADS);
    setColor(bot); glVertex2f(-2.2f, -1.1f); glVertex2f( 2.2f, -1.1f);
    setColor(mid); glVertex2f( 2.2f,  0.10f); glVertex2f(-2.2f,  0.10f);
    glEnd();

    glBegin(GL_QUADS);
    setColor(mid); glVertex2f(-2.2f, 0.10f); glVertex2f( 2.2f, 0.10f);
    setColor(top); glVertex2f( 2.2f, 1.10f); glVertex2f(-2.2f, 1.10f);
    glEnd();

    Color warm = C(1.00f, 0.58f, 0.22f, 0.20f * twilight);
    glBegin(GL_QUADS);
    setColor(warm); glVertex2f(-2.2f, -0.15f); glVertex2f( 2.2f, -0.15f);
    setColor(C(warm.r, warm.g, warm.b, 0.0f));
    glVertex2f( 2.2f,  0.55f); glVertex2f(-2.2f,  0.55f);
    glEnd();
}

void drawStars(float daylight) {
    float alpha = powf(1.0f - daylight, 1.8f);
    if (alpha < 0.01f) return;

    for (int i = 0; i < STAR_COUNT; ++i) {
        float tw = 0.55f + 0.45f * sinf(dayPhase * 2.2f + stars[i].phase);
        Color sc = C(1.0f, 1.0f, 0.96f, alpha * tw);
        filledCircle(stars[i].x, stars[i].y, stars[i].s, sc);
    }
}

void drawSunMoon(float daylight) {
    float t = fmodf(dayPhase / (2.0f * PI), 1.0f);
    if (t < 0.0f) t += 1.0f;

    float sunA  = PI * (1.15f - 1.30f * t);
    float moonA = sunA + PI;

    float sunX  = 1.45f * cosf(sunA);
    float sunY  = -0.08f + 0.92f * sinf(sunA);
    float moonX = 1.45f * cosf(moonA);
    float moonY = -0.08f + 0.92f * sinf(moonA);

    float sunAlpha  = smoothstep(0.20f, 0.65f, daylight);
    float moonAlpha = smoothstep(0.20f, 0.80f, 1.0f - daylight);

    if (sunAlpha > 0.01f) {
        filledCircle(sunX, sunY, 0.09f, C(1.0f, 0.93f, 0.28f, 0.95f * sunAlpha));
        filledCircle(sunX, sunY, 0.14f, C(1.0f, 0.88f, 0.20f, 0.12f * sunAlpha));
        setColor(C(1.0f, 0.92f, 0.25f, 0.9f * sunAlpha));
        glLineWidth(1.5f);
        for (int i = 0; i < 12; ++i) {
            float a = i * 30.0f * PI / 180.0f;
            glBegin(GL_LINES);
            glVertex2f(sunX + 0.11f * cosf(a), sunY + 0.11f * sinf(a));
            glVertex2f(sunX + 0.18f * cosf(a), sunY + 0.18f * sinf(a));
            glEnd();
        }
    }

    if (moonAlpha > 0.01f) {
        filledCircle(moonX, moonY, 0.075f, C(0.92f, 0.94f, 1.0f, 0.92f * moonAlpha));
        filledCircle(moonX + 0.025f, moonY + 0.005f, 0.065f,
                     C(0.08f, 0.10f, 0.18f, 0.78f * moonAlpha));
        midpointCircleOutline(moonX, moonY, 0.075f, C(0.95f, 0.97f, 1.0f, 0.55f * moonAlpha));
    }
}

void drawCloud(float cx, float cy, float s, float daylight) {
    Color dayC   = C(1.0f, 1.0f, 1.0f, 0.96f);
    Color nightC = C(0.42f, 0.46f, 0.56f, 0.50f);
    Color cc = mixColor(nightC, dayC, daylight);

    filledEllipse(cx - 0.12f * s, cy,             0.12f * s, 0.07f * s, cc);
    filledEllipse(cx,              cy + 0.02f*s,  0.16f * s, 0.09f * s, cc);
    filledEllipse(cx + 0.15f * s,  cy,            0.13f * s, 0.075f*s, cc);
    filledEllipse(cx + 0.03f * s,  cy - 0.03f*s,  0.18f * s, 0.08f * s, cc);
}

void drawCloudLayer(float daylight) {
    glPushMatrix();
    glTranslatef(cloudShift, 0.0f, 0.0f);
    drawCloud(-1.45f, 0.72f, 1.1f, daylight);
    drawCloud(-0.45f, 0.80f, 1.0f, daylight);
    drawCloud( 0.65f, 0.74f, 1.2f, daylight);
    drawCloud( 1.55f, 0.84f, 0.9f, daylight);
    glPopMatrix();
}

/* ------------------------------------------------------------- */
/* Ground                                                        */
/* ------------------------------------------------------------- */
void drawGround(float daylight) {
    Color grassNearDay   = C(0.48f, 0.78f, 0.26f);
    Color grassFarDay    = C(0.38f, 0.68f, 0.22f);
    Color grassNearNight = C(0.10f, 0.24f, 0.10f);
    Color grassFarNight  = C(0.08f, 0.18f, 0.08f);

    Color nearG = mixColor(grassNearNight, grassNearDay, daylight);
    Color farG  = mixColor(grassFarNight,  grassFarDay,  daylight);

    glBegin(GL_QUADS);
    setColor(nearG); glVertex2f(-2.2f, -1.10f); glVertex2f(2.2f, -1.10f);
    setColor(farG);  glVertex2f( 2.2f, -0.34f); glVertex2f(-2.2f,-0.34f);
    glEnd();

    rect(-2.2f, -0.42f, 4.4f, 0.05f, mixColor(C(0.05f,0.10f,0.05f,0.9f),
                                              C(0.30f,0.58f,0.18f,0.7f), daylight));

    Color path1 = mixColor(C(0.18f,0.18f,0.20f), C(0.79f,0.77f,0.72f), daylight);
    Color path2 = mixColor(C(0.14f,0.14f,0.16f), C(0.68f,0.66f,0.61f), daylight);

    quad(-0.19f, -1.05f,  0.19f, -1.05f,  0.10f, -0.35f, -0.10f, -0.35f, path1);

    setColor(path2);
    for (int i = 0; i < 7; ++i) {
        float y = -0.99f + i * 0.095f;
        glBegin(GL_LINES);
        glVertex2f(-0.17f + i*0.011f, y);
        glVertex2f( 0.17f - i*0.011f, y);
        glEnd();
    }

    filledEllipse(0.02f, -0.39f, 1.28f, 0.065f, C(0,0,0, 0.10f + 0.15f*(1.0f-daylight)));
}

/* ------------------------------------------------------------- */
/* Building elements                                             */
/* ------------------------------------------------------------- */
void drawWindow(float x, float y, float w, float h, float daylight,
                int row, int col, int seed, bool balcony) {
    bool lit = ((row * 11 + col * 7 + seed) % 9) < 3;

    Color glassDay   = C(0.42f, 0.66f, 0.86f);
    Color glassNight = C(0.05f, 0.10f, 0.18f);
    Color frameDay   = C(0.92f, 0.94f, 0.96f);
    Color frameNight = C(0.20f, 0.22f, 0.28f);
    Color warmLit    = C(1.00f, 0.84f, 0.52f);

    Color win = mixColor(glassNight, glassDay, daylight);
    if (lit) win = mixColor(win, warmLit, (1.0f - daylight) * 0.92f);

    rect(x, y, w, h, win);

    setColor(C(1,1,1,0.18f * daylight));
    ddaLine(x + 0.08f*w, y + 0.15f*h, x + 0.84f*w, y + 0.88f*h);

    setColor(mixColor(frameNight, frameDay, daylight));
    glBegin(GL_LINE_LOOP);
    glVertex2f(x,   y);
    glVertex2f(x+w, y);
    glVertex2f(x+w, y+h);
    glVertex2f(x,   y+h);
    glEnd();

    if (balcony) {
        Color rail = mixColor(C(0.16f,0.18f,0.22f), C(0.62f,0.64f,0.68f), daylight);
        setColor(rail);
        ddaLine(x - 0.01f*w, y - 0.008f, x + 1.01f*w, y - 0.008f);
        ddaLine(x - 0.01f*w, y - 0.014f, x + 1.01f*w, y - 0.014f);
        for (int i = 0; i <= 3; ++i) {
            float px = x + w * i / 3.0f;
            ddaLine(px, y - 0.016f, px, y - 0.002f);
        }
    }
}

void drawWingBlock(float x, float y, float w, float h,
                   int rows, int cols, float daylight,
                   bool balconies, int seed) {
    Color wallDay   = C(0.95f, 0.96f, 0.97f);
    Color wallNight = C(0.20f, 0.22f, 0.27f);
    Color bandDay   = C(0.77f, 0.79f, 0.82f);
    Color bandNight = C(0.12f, 0.14f, 0.18f);
    Color trimDay   = C(0.99f, 0.99f, 1.00f);
    Color trimNight = C(0.22f, 0.24f, 0.30f);

    Color wall = mixColor(wallNight, wallDay, daylight);
    Color band = mixColor(bandNight, bandDay, daylight);
    Color trim = mixColor(trimNight, trimDay, daylight);

    rect(x, y, w, h, wall);

    rect(x,            y, 0.035f*w, h, trim);
    rect(x + w*0.965f, y, 0.035f*w, h, trim);

    for (int i = 1; i < rows; ++i) {
        rect(x, y + i * (h / rows), w, 0.0075f, band);
    }

    rect(x - 0.01f*w, y + h, w + 0.02f*w, 0.025f, trim);

    for (int i = 1; i < cols; ++i) {
        rect(x + i * (w / cols) - 0.005f, y, 0.010f, h, C(trim.r, trim.g, trim.b, 0.65f));
    }

    float padX = 0.065f * w;
    float padY = 0.045f * h;
    float gapX = 0.028f * w;
    float gapY = 0.040f * h;

    float ww = (w - 2*padX - (cols-1)*gapX) / cols;
    float hh = (h - 2*padY - (rows-1)*gapY) / rows;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            float wx = x + padX + c * (ww + gapX);
            float wy = y + padY + r * (hh + gapY);
            drawWindow(wx, wy, ww, hh, daylight, r, c, seed, balconies);
        }
    }
}

void drawGlassTower(float x, float y, float w, float h, float daylight) {
    Color body = mixColor(C(0.13f,0.16f,0.22f), C(0.86f,0.88f,0.92f), daylight);
    Color side = mixColor(C(0.10f,0.12f,0.18f), C(0.75f,0.77f,0.81f), daylight);

    rect(x, y, w, h, body);
    rect(x - 0.01f, y, 0.01f, h, side);
    rect(x + w,     y, 0.01f, h, side);

    for (int i = 0; i < 8; ++i) {
        float yy = y + (i + 1) * (h / 9.0f);
        rect(x, yy, w, 0.006f, side);
    }

    int strips = 5;
    for (int i = 0; i < strips; ++i) {
        float t1 = (float)i / strips;
        float t2 = (float)(i + 1) / strips;
        float sx = x + t1 * w;
        float sw = (t2 - t1) * w;
        float bright = 0.25f + 0.55f * (1.0f - fabsf((t1+t2)*0.5f - 0.5f) * 2.0f);

        Color glass = mixColor(C(0.05f,0.10f,0.18f), C(0.42f,0.70f,0.92f), daylight);
        glass.r += 0.06f * bright;
        glass.g += 0.05f * bright;
        glass.b += 0.03f * bright;
        rect(sx, y, sw, h, glass);
    }

    filledEllipse(x + w*0.5f, y + h + 0.012f, w*0.52f, 0.016f,
                  mixColor(C(0.16f,0.18f,0.24f), C(0.86f,0.88f,0.92f), daylight));
}

void drawRotunda(float cx, float y, float w, float h, float daylight) {
    Color wall = mixColor(C(0.18f,0.20f,0.26f), C(0.84f,0.86f,0.90f), daylight);
    Color trim = mixColor(C(0.10f,0.12f,0.18f), C(0.74f,0.76f,0.80f), daylight);
    Color glassBase = mixColor(C(0.05f,0.10f,0.18f), C(0.50f,0.73f,0.91f), daylight);

    rect(cx - w*0.5f, y, w, h, wall);

    int strips = 16;
    for (int i = 0; i < strips; ++i) {
        float t1 = (float)i / strips;
        float t2 = (float)(i + 1) / strips;
        float x1 = cx - w*0.5f + t1*w;
        float x2 = cx - w*0.5f + t2*w;
        float mid = ((x1+x2)*0.5f - cx) / (w*0.5f);
        float curve = 1.0f - fabsf(mid);
        Color g = glassBase;
        g.r += 0.10f * curve;
        g.g += 0.07f * curve;
        g.b += 0.02f * curve;

        if (((i * 5) % 7) < 2)
            g = mixColor(g, C(1.0f,0.83f,0.52f), (1.0f-daylight)*0.75f);

        rect(x1, y, x2-x1, h, g);
    }

    rect(cx - w*0.52f, y, 0.012f, h, trim);
    rect(cx + w*0.508f, y, 0.012f, h, trim);

    for (int f = 1; f < 5; ++f) {
        rect(cx - w*0.5f, y + f*(h/5.0f), w, 0.008f, trim);
    }

    filledEllipse(cx, y + h + 0.020f, w*0.62f, 0.055f,
                  mixColor(C(0.18f,0.12f,0.08f), C(0.42f,0.29f,0.17f), daylight));
    filledEllipse(cx, y + h + 0.035f, w*0.54f, 0.028f,
                  mixColor(C(0.22f,0.14f,0.10f), C(0.52f,0.36f,0.22f), daylight));

    Color canopy = mixColor(C(0.16f,0.12f,0.08f), C(0.54f,0.35f,0.18f), daylight);
    quad(cx - 0.22f, y + 0.02f, cx + 0.22f, y + 0.02f,
         cx + 0.16f, y + 0.07f, cx - 0.16f, y + 0.07f, canopy);

    setColor(mixColor(C(0.10f,0.08f,0.06f), C(0.44f,0.28f,0.14f), daylight));
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(cx - 0.13f, y + 0.02f); glVertex2f(cx - 0.11f, y - 0.02f);
    glVertex2f(cx + 0.13f, y + 0.02f); glVertex2f(cx + 0.11f, y - 0.02f);
    glEnd();

    Color door = mixColor(C(0.03f,0.05f,0.08f), C(0.22f,0.30f,0.38f), daylight);
    rect(cx - 0.09f, y - 0.01f, 0.18f, 0.12f, door);
    rect(cx - 0.028f, y - 0.01f, 0.004f, 0.12f, C(0.85f,0.87f,0.90f,0.8f));
    rect(cx + 0.024f, y - 0.01f, 0.004f, 0.12f, C(0.85f,0.87f,0.90f,0.8f));

    for (int i = 0; i < 5; ++i) {
        float sw = 0.26f + i * 0.05f;
        float sy = y - (i + 1) * 0.018f;
        rect(cx - sw*0.5f, sy, sw, 0.018f,
             mixColor(C(0.16f,0.16f,0.18f), C(0.77f,0.79f,0.82f), daylight));
    }
}

void drawFrontColumns(float daylight) {
    Color col = mixColor(C(0.20f,0.22f,0.28f), C(0.94f,0.95f,0.97f), daylight);
    for (int i = -2; i <= 2; ++i) {
        float x = i * 0.085f;
        rect(x - 0.012f, -0.35f, 0.024f, 0.30f, col);
    }
}

void drawBuilding(float daylight) {
    float baseY = -0.35f;

    drawWingBlock(-0.37f, baseY, 0.72f, 0.70f, 6, 5, daylight, false, 5);
    drawWingBlock(-1.18f, baseY, 0.74f, 1.00f, 8, 5, daylight, true, 11);
    drawWingBlock( 0.26f, baseY, 0.98f, 1.05f, 9, 6, daylight, true, 23);
    drawGlassTower(-0.50f, baseY, 0.09f, 1.05f, daylight);
    drawRotunda(0.00f, baseY, 0.64f, 0.56f, daylight);
    drawFrontColumns(daylight);

    rect(-1.22f, 0.68f, 0.80f, 0.02f, mixColor(C(0.16f,0.18f,0.24f), C(0.92f,0.94f,0.98f), daylight));
    rect( 0.24f, 0.73f, 1.03f, 0.02f, mixColor(C(0.16f,0.18f,0.24f), C(0.92f,0.94f,0.98f), daylight));

    rect(-0.14f, 0.52f, 0.10f, 0.06f, mixColor(C(0.18f,0.20f,0.26f), C(0.76f,0.78f,0.82f), daylight));
    rect( 0.58f, 0.76f, 0.08f, 0.05f, mixColor(C(0.18f,0.20f,0.26f), C(0.76f,0.78f,0.82f), daylight));
    rect( 0.85f, 0.76f, 0.08f, 0.05f, mixColor(C(0.18f,0.20f,0.26f), C(0.76f,0.78f,0.82f), daylight));

    drawBitmapText(0.58f, 0.78f, GLUT_BITMAP_HELVETICA_18,
                   "Daffodil International University",
                   mixColor(C(0.82f,0.84f,0.90f), C(0.22f,0.24f,0.28f), daylight));

    filledEllipse(-0.97f, -0.36f, 0.13f, 0.05f, mixColor(C(0.04f,0.14f,0.04f), C(0.14f,0.46f,0.13f), daylight));
    filledEllipse(-0.79f, -0.36f, 0.10f, 0.04f, mixColor(C(0.04f,0.14f,0.04f), C(0.15f,0.50f,0.14f), daylight));
    filledEllipse( 0.82f, -0.36f, 0.10f, 0.04f, mixColor(C(0.04f,0.14f,0.04f), C(0.15f,0.50f,0.14f), daylight));
    filledEllipse( 1.05f, -0.36f, 0.13f, 0.05f, mixColor(C(0.04f,0.14f,0.04f), C(0.14f,0.46f,0.13f), daylight));
}

/* ------------------------------------------------------------- */
/* Trees / Flag / Bench                                          */
/* ------------------------------------------------------------- */
void drawTree(float x, float y, float s, float daylight) {
    Color trunk = mixColor(C(0.10f,0.07f,0.05f), C(0.40f,0.26f,0.12f), daylight);
    Color leaf1 = mixColor(C(0.03f,0.10f,0.04f), C(0.12f,0.34f,0.12f), daylight);
    Color leaf2 = mixColor(C(0.04f,0.12f,0.05f), C(0.16f,0.42f,0.15f), daylight);

    rect(x - 0.018f*s, y, 0.036f*s, 0.18f*s, trunk);
    filledEllipse(x - 0.06f*s, y + 0.18f*s, 0.09f*s, 0.08f*s, leaf1);
    filledEllipse(x + 0.05f*s, y + 0.20f*s, 0.10f*s, 0.09f*s, leaf2);
    filledEllipse(x,           y + 0.26f*s, 0.13f*s, 0.10f*s, leaf1);
    filledEllipse(x + 0.01f*s, y + 0.14f*s, 0.14f*s, 0.08f*s, leaf2);
}

void drawTreeLine(float daylight) {
    drawTree(-1.78f, -0.43f, 1.25f, daylight);
    drawTree(-1.57f, -0.43f, 1.18f, daylight);
    drawTree(-1.34f, -0.43f, 1.05f, daylight);
    drawTree(-1.10f, -0.43f, 0.98f, daylight);
    drawTree( 1.48f, -0.43f, 0.95f, daylight);
    drawTree( 1.70f, -0.43f, 1.06f, daylight);
}

void drawFlag(float daylight) {
    Color pole = mixColor(C(0.18f,0.18f,0.22f), C(0.72f,0.72f,0.75f), daylight);
    setColor(pole);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex2f(-1.56f, -0.35f);
    glVertex2f(-1.56f,  0.30f);
    glEnd();

    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= 30; ++i) {
        float t = i / 30.0f;
        float x = -1.56f + t * 0.24f;
        float wave = 0.018f * sinf(flagPhase + t * 7.0f);
        setColor(C(0.00f, 0.42f, 0.18f));
        glVertex2f(x, 0.28f + wave);
        glVertex2f(x, 0.18f + wave);
    }
    glEnd();

    filledCircle(-1.46f, 0.23f, 0.026f, C(0.88f, 0.08f, 0.08f));
}

void drawBench(float x, float y, float s, float daylight) {
    Color wood = mixColor(C(0.14f,0.10f,0.08f), C(0.52f,0.34f,0.18f), daylight);
    Color metal = mixColor(C(0.18f,0.20f,0.24f), C(0.70f,0.72f,0.75f), daylight);

    rect(x, y, 0.10f*s, 0.012f*s, wood);
    rect(x, y + 0.03f*s, 0.10f*s, 0.012f*s, wood);
    rect(x + 0.01f*s, y - 0.025f*s, 0.008f*s, 0.025f*s, metal);
    rect(x + 0.08f*s, y - 0.025f*s, 0.008f*s, 0.025f*s, metal);
}

/* ------------------------------------------------------------- */
/* People                                                        */
/* ------------------------------------------------------------- */
void drawPerson(const Person& p, float daylight) {
    float x = p.x, y = p.y, s = p.scale;
    float swing = 0.42f * sinf(p.phase);
    float bob   = 0.007f * fabsf(sinf(p.phase));
    float dir   = p.right ? 1.0f : -1.0f;

    filledEllipse(x, y - 0.035f*s, 0.035f*s, 0.010f*s,
                  C(0,0,0,0.18f + 0.08f*(1.0f-daylight)));

    Color skin = C(0.84f, 0.66f, 0.47f);
    Color pant = mixColor(C(0.08f,0.10f,0.18f), C(0.18f,0.28f,0.62f), daylight);
    Color shoe = C(0.10f, 0.08f, 0.08f);

    setColor(pant);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex2f(x, y + bob);
    glVertex2f(x - dir*0.024f*s + dir*swing*0.018f*s, y - 0.09f*s);
    glVertex2f(x, y + bob);
    glVertex2f(x + dir*0.024f*s - dir*swing*0.018f*s, y - 0.09f*s);
    glEnd();

    rect(x - 0.028f*s, y + bob, 0.056f*s, 0.090f*s, p.shirt);

    setColor(skin);
    glLineWidth(2.4f);
    glBegin(GL_LINES);
    glVertex2f(x - 0.028f*s, y + 0.075f*s + bob);
    glVertex2f(x - 0.050f*s - dir*swing*0.015f*s, y + 0.025f*s + bob);
    glVertex2f(x + 0.028f*s, y + 0.075f*s + bob);
    glVertex2f(x + 0.050f*s + dir*swing*0.015f*s, y + 0.025f*s + bob);
    glEnd();

    filledCircle(x, y + 0.135f*s + bob, 0.030f*s, skin);
    filledEllipse(x, y + 0.150f*s + bob, 0.032f*s, 0.018f*s, C(0.12f,0.08f,0.05f));

    if (p.backpack) {
        if (dir > 0.0f)
            rect(x - 0.040f*s, y + 0.020f*s, 0.020f*s, 0.060f*s, C(0.18f,0.18f,0.22f));
        else
            rect(x + 0.020f*s, y + 0.020f*s, 0.020f*s, 0.060f*s, C(0.18f,0.18f,0.22f));
    }

    rect(x - dir*0.030f*s, y - 0.095f*s, 0.020f*s, 0.010f*s, shoe);
    rect(x + dir*0.010f*s, y - 0.095f*s, 0.020f*s, 0.010f*s, shoe);
}

/* ------------------------------------------------------------- */
/* UFO / Aliens Easter Egg                                       */
/* ------------------------------------------------------------- */
void setUFOState(AnimationState s) {
    ufo.state = s;
    ufo.stateTimer = 0.0f;
}

int bitmapTextWidthPx(void* font, const char* txt) {
    int w = 0;
    for (const char* p = txt; *p; ++p)
        w += glutBitmapWidth(font, *p);
    return w;
}

void drawCenteredBitmapText(float cx, float y, void* font, const char* txt, Color c) {
    int vp[4];
    glGetIntegerv(GL_VIEWPORT, vp);

    float asp = (float)vp[2] / (float)vp[3];
    float worldW = (asp >= 1.0f) ? (2.0f * asp) : 2.0f;
    float worldPerPixel = worldW / (float)vp[2];
    float x = cx - 0.5f * bitmapTextWidthPx(font, txt) * worldPerPixel;

    drawBitmapText(x, y, font, txt, c);
}

void initUFOSystem() {
    ufo.x = -2.3f;
    ufo.y = 1.12f;
    ufo.scale = 1.0f;
    ufo.beamIntensity = 0.0f;
    ufo.hatchOpenFactor = 0.0f;
    ufo.rimPulse = 0.0f;
    ufo.stateTimer = 0.0f;
    ufo.active = false;
    ufo.state = UFO_IDLE;

    bannerScale = 0.0f;
    bannerWave = 0.0f;

    for (int i = 0; i < ALIEN_COUNT; ++i) {
        aliens[i].x = 0.0f;
        aliens[i].y = 0.0f;
        aliens[i].armAngle = 10.0f;
        aliens[i].targetX = -0.34f + i * 0.17f;
        aliens[i].targetY = -0.66f;
        aliens[i].visible = false;
    }
}

void triggerUFOSequence() {
    initUFOSystem();

    ufo.active = true;
    ufo.x = -2.3f;
    ufo.y = 1.12f;
    ufo.scale = 1.0f;

    for (int i = 0; i < ALIEN_COUNT; ++i) {
        aliens[i].x = ufo.x;
        aliens[i].y = ufo.y - 0.10f;
        aliens[i].visible = false;
    }

    setUFOState(FLYING_IN);
}

void drawAlien(const Alien& a, int idx, float daylight) {
    if (!a.visible) return;

    float s = 0.82f;

    Color skinDay   = C(0.38f, 0.95f, 0.42f);
    Color skinNight = C(0.08f, 0.28f, 0.12f);
    Color skin      = mixColor(skinNight, skinDay, 0.55f + 0.45f * daylight);

    Color torsoDay   = C(0.22f, 0.78f, 0.28f);
    Color torsoNight = C(0.06f, 0.20f, 0.10f);
    Color torso      = mixColor(torsoNight, torsoDay, 0.50f + 0.50f * daylight);

    Color glow = C(0.45f, 1.0f, 0.50f, 0.12f * (1.0f - daylight));
    Color eyeW = C(1.0f, 1.0f, 1.0f);
    Color eyeP = C(0.05f, 0.05f, 0.05f);

    filledEllipse(a.x, a.y - 0.035f*s, 0.050f*s, 0.012f*s,
                  C(0, 0, 0, 0.14f + 0.08f * (1.0f - daylight)));

    filledEllipse(a.x, a.y + 0.120f*s, 0.070f*s, 0.090f*s, glow);

    rect(a.x - 0.028f*s, a.y + 0.005f*s, 0.056f*s, 0.085f*s, torso);

    filledEllipse(a.x, a.y + 0.125f*s, 0.060f*s, 0.075f*s, skin);

    filledEllipse(a.x - 0.020f*s, a.y + 0.135f*s, 0.015f*s, 0.026f*s, eyeW);
    filledEllipse(a.x + 0.020f*s, a.y + 0.135f*s, 0.015f*s, 0.026f*s, eyeW);
    filledCircle (a.x - 0.020f*s, a.y + 0.130f*s, 0.006f*s, eyeP);
    filledCircle (a.x + 0.020f*s, a.y + 0.130f*s, 0.006f*s, eyeP);

    setColor(C(0.08f, 0.18f, 0.08f));
    glBegin(GL_LINES);
    glVertex2f(a.x - 0.012f*s, a.y + 0.105f*s);
    glVertex2f(a.x + 0.012f*s, a.y + 0.105f*s);
    glEnd();

    setColor(C(0.10f, 0.28f, 0.12f));
    glLineWidth(2.4f);

    float shY = a.y + 0.070f*s;
    float L   = 0.060f*s;
    float ang = a.armAngle * PI / 180.0f;

    glBegin(GL_LINES);

    if (idx == 0) {
        glVertex2f(a.x - 0.028f*s, shY);
        glVertex2f(a.x - 0.065f*s, shY - 0.030f*s);

        glVertex2f(a.x + 0.028f*s, shY);
        glVertex2f(a.x + 0.028f*s + L * cosf(ang),
                   shY           + L * sinf(ang));
    }
    else if (idx == ALIEN_COUNT - 1) {
        glVertex2f(a.x + 0.028f*s, shY);
        glVertex2f(a.x + 0.065f*s, shY - 0.030f*s);

        glVertex2f(a.x - 0.028f*s, shY);
        glVertex2f(a.x - 0.028f*s - L * cosf(ang),
                   shY           + L * sinf(ang));
    }
    else {
        float wob = 0.012f * sinf(bannerWave * 1.4f + idx);
        glVertex2f(a.x - 0.028f*s, shY);
        glVertex2f(a.x - 0.055f*s, shY - 0.010f*s + wob);

        glVertex2f(a.x + 0.028f*s, shY);
        glVertex2f(a.x + 0.055f*s, shY - 0.010f*s - wob);
    }

    glVertex2f(a.x - 0.012f*s, a.y + 0.005f*s);
    glVertex2f(a.x - 0.028f*s, a.y - 0.060f*s);

    glVertex2f(a.x + 0.012f*s, a.y + 0.005f*s);
    glVertex2f(a.x + 0.028f*s, a.y - 0.060f*s);

    glEnd();

    rect(a.x - 0.036f*s, a.y - 0.065f*s, 0.020f*s, 0.008f*s, C(0.08f,0.08f,0.08f));
    rect(a.x + 0.016f*s, a.y - 0.065f*s, 0.020f*s, 0.008f*s, C(0.08f,0.08f,0.08f));
}

void drawAlienBanner(float daylight) {
    if (bannerScale <= 0.01f) return;
    if (!aliens[0].visible || !aliens[ALIEN_COUNT - 1].visible) return;

    float leftHold  = aliens[0].x + 0.080f;
    float rightHold = aliens[ALIEN_COUNT - 1].x - 0.080f;
    float midX      = 0.5f * (leftHold + rightHold);

    float fullW = (rightHold - leftHold);
    float w     = fullW * bannerScale;
    float x1    = midX - w * 0.5f;
    float x2    = midX + w * 0.5f;

    float topBase    = -0.49f;
    float height     = 0.082f * bannerScale;
    int   segments   = 24;

    Color bannerDay   = C(0.97f, 0.92f, 0.78f);
    Color bannerNight = C(0.62f, 0.58f, 0.46f);
    Color banner      = mixColor(bannerNight, bannerDay, daylight);

    Color border = mixColor(C(0.18f,0.12f,0.08f), C(0.55f,0.32f,0.12f), daylight);

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; ++i) {
        float t = (float)i / (float)segments;
        float x = lerpf(x1, x2, t);
        float wave = 0.008f * bannerScale * sinf(bannerWave * 1.5f + t * 7.0f);
        setColor(banner);
        glVertex2f(x, topBase + wave);
        glVertex2f(x, topBase - height + wave);
    }
    glEnd();

    setColor(border);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i <= segments; ++i) {
        float t = (float)i / (float)segments;
        float x = lerpf(x1, x2, t);
        float wave = 0.008f * bannerScale * sinf(bannerWave * 1.5f + t * 7.0f);
        glVertex2f(x, topBase + wave);
    }
    for (int i = segments; i >= 0; --i) {
        float t = (float)i / (float)segments;
        float x = lerpf(x1, x2, t);
        float wave = 0.008f * bannerScale * sinf(bannerWave * 1.5f + t * 7.0f);
        glVertex2f(x, topBase - height + wave);
    }
    glEnd();

    setColor(border);
    glLineWidth(1.6f);
    glBegin(GL_LINES);
    glVertex2f(aliens[0].x + 0.050f, aliens[0].y + 0.115f);
    glVertex2f(x1, topBase);

    glVertex2f(aliens[ALIEN_COUNT - 1].x - 0.050f, aliens[ALIEN_COUNT - 1].y + 0.115f);
    glVertex2f(x2, topBase);
    glEnd();

    if (bannerScale > 0.55f) {
        drawCenteredBitmapText(
            midX,
            topBase - 0.052f * bannerScale,
            GLUT_BITMAP_HELVETICA_18,
            "Please mam mark den",
            mixColor(C(0.20f,0.10f,0.08f), C(0.35f,0.12f,0.08f), daylight)
        );
    }
}

void drawUFO(float daylight) {
    if (!ufo.active) return;

    float s  = ufo.scale;
    float ux = ufo.x;
    float uy = ufo.y + 0.010f * sinf(bannerWave * 0.7f);

    if (ufo.beamIntensity > 0.01f) {
        Color beam = C(0.50f, 1.00f, 0.82f, ufo.beamIntensity * 0.35f);
        glBegin(GL_TRIANGLES);
        setColor(beam);
        glVertex2f(ux - 0.05f*s, uy - 0.02f*s);
        glVertex2f(ux + 0.05f*s, uy - 0.02f*s);
        glVertex2f(ux,          -0.68f);
        glEnd();
    }

    filledEllipse(ux, uy, 0.24f*s, 0.11f*s,
                  C(0.45f, 0.95f, 1.0f, 0.07f + 0.08f * (1.0f - daylight)));

    Color bodyDay   = C(0.74f, 0.78f, 0.84f);
    Color bodyNight = C(0.18f, 0.22f, 0.28f);
    Color body      = mixColor(bodyNight, bodyDay, daylight);

    Color rimDay    = C(0.86f, 0.88f, 0.92f);
    Color rimNight  = C(0.24f, 0.28f, 0.36f);
    Color rim       = mixColor(rimNight, rimDay, daylight);

    Color domeDay   = C(0.50f, 0.84f, 1.0f, 0.90f);
    Color domeNight = C(0.10f, 0.24f, 0.38f, 0.85f);
    Color dome      = mixColor(domeNight, domeDay, daylight);

    filledEllipse(ux, uy - 0.005f*s, 0.19f*s, 0.070f*s, body);
    filledEllipse(ux, uy + 0.050f*s, 0.085f*s, 0.055f*s, dome);

    filledEllipse(ux, uy - 0.005f*s, 0.19f*s, 0.010f*s, rim);

    for (int i = 0; i < 10; ++i) {
        float a = PI + (float)i / 9.0f * PI;
        float lx = ux + 0.16f*s * cosf(a);
        float ly = uy - 0.005f*s + 0.045f*s * sinf(a);

        float pulse = 0.55f + 0.45f * sinf(ufo.rimPulse + i * 0.9f);
        filledCircle(lx, ly, 0.010f*s,
                     C(1.0f, 0.88f, 0.35f, 0.45f + 0.40f * pulse));
        filledCircle(lx, ly, 0.018f*s,
                     C(1.0f, 0.88f, 0.35f, 0.10f * pulse));
    }

    filledEllipse(ux, uy + 0.050f*s, 0.050f*s, 0.030f*s,
                  C(1.0f, 1.0f, 1.0f, 0.16f * daylight));

    filledEllipse(ux, uy - 0.050f*s, 0.055f*s, 0.014f*s,
                  C(0.02f, 0.03f, 0.05f, 0.70f));

    float panelHalf = 0.042f*s;
    float slide     = 0.045f*s * ufo.hatchOpenFactor;
    Color hatchCol  = mixColor(C(0.10f,0.12f,0.16f), C(0.56f,0.60f,0.68f), daylight);

    rect(ux - panelHalf - slide, uy - 0.057f*s, panelHalf, 0.016f*s, hatchCol);
    rect(ux + slide,             uy - 0.057f*s, panelHalf, 0.016f*s, hatchCol);

    for (int i = 0; i < ALIEN_COUNT; ++i)
        drawAlien(aliens[i], i, daylight);

    drawAlienBanner(daylight);
}

void updateUFO() {
    if (!ufo.active) return;

    const float dt = 0.016f;
    ufo.stateTimer += dt;
    ufo.rimPulse   += 0.16f;
    bannerWave     += 0.12f;

    switch (ufo.state) {
        case UFO_IDLE:
            break;

        case FLYING_IN: {
            float p = clampf(ufo.stateTimer / 4.0f, 0.0f, 1.0f);
            ufo.x = lerpf(-2.30f, 0.00f, p);
            ufo.y = lerpf( 1.12f, 0.30f, p) + 0.05f * sinf(p * 10.0f * PI);
            ufo.beamIntensity = 0.0f;
            ufo.hatchOpenFactor = 0.0f;
            bannerScale = 0.0f;

            if (p >= 1.0f)
                setUFOState(LANDING);
            break;
        }

        case LANDING: {
            float p = smoothstep(0.0f, 1.0f, clampf(ufo.stateTimer / 1.5f, 0.0f, 1.0f));
            ufo.y = lerpf(0.30f, 0.05f, p);
            ufo.beamIntensity = (1.0f - p) * (0.55f + 0.25f * fabsf(sinf(ufo.stateTimer * 24.0f)));

            if (ufo.stateTimer >= 1.5f) {
                ufo.beamIntensity = 0.18f;
                setUFOState(OPENING_HATCH);
            }
            break;
        }

        case OPENING_HATCH: {
            ufo.y = 0.05f + 0.006f * sinf(ufo.stateTimer * 6.0f);
            ufo.hatchOpenFactor = clampf(ufo.stateTimer / 0.9f, 0.0f, 1.0f);
            ufo.beamIntensity = 0.18f;

            if (ufo.hatchOpenFactor >= 1.0f)
                setUFOState(ALIENS_EMERGING);
            break;
        }

        case ALIENS_EMERGING: {
            ufo.y = 0.05f + 0.008f * sinf(ufo.stateTimer * 4.0f);
            ufo.beamIntensity = 0.12f + 0.04f * fabsf(sinf(ufo.stateTimer * 10.0f));

            bool allReady = true;

            for (int i = 0; i < ALIEN_COUNT; ++i) {
                float t = (ufo.stateTimer - i * 0.45f) / 1.0f;

                if (t > 0.0f) {
                    float p = smoothstep(0.0f, 1.0f, clampf(t, 0.0f, 1.0f));
                    float sx = ufo.x + (i - 2) * 0.03f;
                    float sy = ufo.y - 0.10f;

                    aliens[i].visible = true;
                    aliens[i].x = lerpf(sx, aliens[i].targetX, p);
                    aliens[i].y = lerpf(sy, aliens[i].targetY, p);
                    aliens[i].armAngle = 10.0f + 7.0f * sinf(ufo.stateTimer * 5.0f + i);

                    if (p < 1.0f) allReady = false;
                } else {
                    allReady = false;
                }
            }

            if (allReady) {
                bannerScale = 0.0f;
                setUFOState(DISPLAYING_BANNER);
            }
            break;
        }

        case DISPLAYING_BANNER: {
            ufo.y = 0.05f + 0.010f * sinf(ufo.stateTimer * 2.0f);
            ufo.beamIntensity = 0.06f;
            bannerScale = clampf(ufo.stateTimer / 1.2f, 0.0f, 1.0f);

            for (int i = 0; i < ALIEN_COUNT; ++i) {
                if (i == 0 || i == ALIEN_COUNT - 1)
                    aliens[i].armAngle = lerpf(12.0f, 58.0f, bannerScale);
                else
                    aliens[i].armAngle = 10.0f + 5.0f * sinf(ufo.stateTimer * 3.0f + i);
            }
            break;
        }
    }
}

/* ------------------------------------------------------------- */
/* Init                                                          */
/* ------------------------------------------------------------- */
void initStars() {
    for (int i = 0; i < STAR_COUNT; ++i) {
        stars[i].x = -1.9f + (rand() % 380) / 100.0f;
        stars[i].y =  0.10f + (rand() % 85)  / 100.0f;
        stars[i].s =  0.0035f + (rand() % 8) / 4000.0f;
        stars[i].phase = (rand() % 628) / 100.0f;
    }
}

void initPeople() {
    Color shirts[NP] = {
        C(0.88f,0.18f,0.18f), C(0.16f,0.34f,0.86f), C(0.10f,0.62f,0.24f),
        C(0.94f,0.62f,0.12f), C(0.66f,0.16f,0.74f), C(0.20f,0.72f,0.82f),
        C(0.92f,0.28f,0.58f), C(0.88f,0.88f,0.16f), C(0.70f,0.42f,0.18f),
        C(0.24f,0.54f,0.26f)
    };

    float xs[NP] = {-1.60f,-1.28f,-0.95f,-0.68f,0.58f,0.85f,1.08f,1.34f,-1.82f,1.62f};
    float ys[NP] = {-0.70f,-0.64f,-0.68f,-0.75f,-0.69f,-0.74f,-0.63f,-0.72f,-0.79f,-0.76f};
    float sp[NP] = {0.0040f,0.0030f,0.0038f,0.0025f,0.0034f,0.0028f,0.0032f,0.0026f,0.0022f,0.0020f};
    float sc[NP] = {1.00f,0.95f,1.02f,0.90f,0.98f,0.92f,1.00f,0.94f,0.86f,0.88f};

    for (int i = 0; i < NP; ++i) {
        people[i].x = xs[i];
        people[i].y = ys[i];
        people[i].speed = sp[i];
        people[i].phase = i * 0.7f;
        people[i].scale = sc[i];
        people[i].right = (i < 4 || i == 8);
        people[i].backpack = (i % 2 == 0);
        people[i].shirt = shirts[i];
    }
}

/* ------------------------------------------------------------- */
/* Display / Update                                              */
/* ------------------------------------------------------------- */
void display() {
    float daylight = getDaylight();

    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    drawSky(daylight);
    drawStars(daylight);
    drawSunMoon(daylight);
    drawCloudLayer(daylight);
    drawGround(daylight);
    drawTreeLine(daylight);
    drawBuilding(daylight);
    drawFlag(daylight);

    drawBench(-1.84f, -0.48f, 0.9f, daylight);
    drawBench(-1.68f, -0.47f, 0.8f, daylight);

    for (int i = 0; i < NP; ++i)
        drawPerson(people[i], daylight);

    drawUFO(daylight);

    drawBitmapText(-1.98f, 0.93f, GLUT_BITMAP_HELVETICA_18,
                   autoCycle ? "Mode: Auto Day/Night (A/D/N) | UFO: U"
                             : "Mode: Manual (A/D/N) | UFO: U",
                   mixColor(C(0.88f,0.90f,0.96f), C(0.10f,0.12f,0.16f), daylight));

    glutSwapBuffers();
}

void timer(int) {
    cloudShift += 0.0008f;
    if (cloudShift > 2.6f) cloudShift = -2.6f;

    flagPhase += 0.08f;
    dayPhase  += 0.0028f;

    for (int i = 0; i < NP; ++i) {
        people[i].phase += 0.12f;
        if (people[i].right) {
            people[i].x += people[i].speed;
            if (people[i].x > 2.15f) people[i].x = -2.15f;
        } else {
            people[i].x -= people[i].speed;
            if (people[i].x < -2.15f) people[i].x = 2.15f;
        }
    }

    updateUFO();

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
        case 27:
        case 'q':
        case 'Q':
            std::exit(0);
            break;

        case 'a':
        case 'A':
            autoCycle = true;
            break;

        case 'd':
        case 'D':
            autoCycle = false;
            manualDaylight = 1.0f;
            break;

        case 'n':
        case 'N':
            autoCycle = false;
            manualDaylight = 0.0f;
            break;

        case 'u':
        case 'U':
            triggerUFOSequence();
            break;
    }
}

void reshape(int w, int h) {
    if (h == 0) h = 1;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    float asp = (float)w / (float)h;
    if (asp >= 1.0f)
        gluOrtho2D(-asp, asp, -1.0f, 1.0f);
    else
            gluOrtho2D(-1.0f, 1.0f, -1.0f/asp, 1.0f/asp);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* ------------------------------------------------------------- */
/* Main                                                          */
/* ------------------------------------------------------------- */
int main(int argc, char** argv) {
    srand(7);

    initStars();
    initPeople();
    initUFOSystem();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(WIN_W, WIN_H);
    glutInitWindowPosition(60, 40);
    glutCreateWindow("Daffodil International University Campus Scene - Enhanced");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glPointSize(1.5f);
    glClearColor(0.36f, 0.72f, 0.96f, 1.0f);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, timer, 0);

    glutMainLoop();
    return 0;
}
