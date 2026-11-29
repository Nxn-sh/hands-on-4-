//  HANDS-ON 4  CINEMÁTICA 
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// ---------------------------------------------------------------------------
//  Utilidades compartidas (cámara, figuras, HUD)
// ---------------------------------------------------------------------------
struct CamaraOrbital { float ang; float rad; float alt; };

static void ActualizarCamara(Camera3D &cam, CamaraOrbital &o, float dt)
{
    if (IsKeyDown(KEY_LEFT))  o.ang -= 1.5f * dt;
    if (IsKeyDown(KEY_RIGHT)) o.ang += 1.5f * dt;
    if (IsKeyDown(KEY_UP))    o.rad -= 12.0f * dt;
    if (IsKeyDown(KEY_DOWN))  o.rad += 12.0f * dt;
    if (IsKeyDown(KEY_W))     o.alt += 8.0f * dt;
    if (IsKeyDown(KEY_S))     o.alt -= 8.0f * dt;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        Vector2 d = GetMouseDelta();
        o.ang += d.x * 0.005f;
        o.alt += d.y * 0.05f;
    }
    o.rad -= GetMouseWheelMove();

    o.rad = Clamp(o.rad, 5.0f, 50.0f);
    o.alt = Clamp(o.alt, 1.0f, 35.0f);
    cam.position = { cosf(o.ang) * o.rad, o.alt, sinf(o.ang) * o.rad };
}

enum Figura { CUBO, ESFERA, CILINDRO, CONO };

static void DibujarFigura(Figura f, Vector3 pos, float k, Color relleno, Color borde)
{
    Vector3 base = { pos.x, pos.y - k, pos.z };       // cilindro y cono se dibujan desde la base
    switch (f)
    {
    case CUBO:
        DrawCube(pos, 2.0f * k, 2.0f * k, 2.0f * k, relleno);
        DrawCubeWires(pos, 2.0f * k, 2.0f * k, 2.0f * k, borde);
        break;
    case ESFERA:
        DrawSphere(pos, k, relleno);
        DrawSphereWires(pos, k, 10, 10, borde);
        break;
    case CILINDRO:
        DrawCylinder(base, 0.9f * k, 0.9f * k, 2.0f * k, 20, relleno);
        DrawCylinderWires(base, 0.9f * k, 0.9f * k, 2.0f * k, 20, borde);
        break;
    case CONO:
        DrawCylinder(base, 0.0f, k, 2.0f * k, 24, relleno);
        DrawCylinderWires(base, 0.0f, k, 2.0f * k, 24, borde);
        break;
    }
}

static void DibujarEscenarioBase(void)
{
    DrawGrid(30, 1.0f);
    DrawLine3D({ 0, 0.02f, 0 }, { 3, 0.02f, 0 }, RED);
    DrawLine3D({ 0, 0.02f, 0 }, { 0, 3, 0 }, GREEN);
    DrawLine3D({ 0, 0.02f, 0 }, { 0, 0.02f, 3 }, BLUE);
}

static void Etiqueta3D(const char *txt, Vector3 p, const Camera3D &cam, Color c)
{
    Vector2 s = GetWorldToScreen(p, cam);
    DrawText(txt, (int)s.x - MeasureText(txt, 16) / 2, (int)s.y, 16, c);
}

static void PanelHud(int x, int y, int w, int h)
{
    DrawRectangle(x, y, w, h, Fade(RAYWHITE, 0.88f));
    DrawRectangleLines(x, y, w, h, Fade(DARKGRAY, 0.6f));
}

//  ESCENA 1 · MOVIMIENTO LINEAL + EASING      x = x0 + (x1 - x0) * e(u)

static float EaseLineal(float u)     { return u; }                                     // velocidad constante
static float EaseInQuad(float u)     { return u * u; }                                 // arranca lento
static float EaseOutCubic(float u)   { float v = 1.0f - u; return 1.0f - v * v * v; }  // frena al llegar
static float EaseSmoothstep(float u) { return u * u * (3.0f - 2.0f * u); }             // acelera y frena

static const float X0 = -6.0f, X1 = 6.0f;         // inicio y fin de la trayectoria
static const float DURACION = 4.0f;               // segundos que dura el recorrido
static const float ESPERA = 1.0f;                 // pausa al llegar antes de reiniciar

static float ProgresoU(float t)
{
    float ciclo = fmodf(t, DURACION + ESPERA);    // fmodf: el tiempo "da la vuelta" cada 5 s
    return fminf(ciclo / DURACION, 1.0f);         // u normalizado: 0 .. 1
}

static void Lineal3D(float t)
{
    float u = ProgresoU(t);
    float e[4] = { EaseLineal(u), EaseInQuad(u), EaseOutCubic(u), EaseSmoothstep(u) };
    Figura fig[4] = { CUBO, ESFERA, CILINDRO, CONO };
    Color rel[4] = { RED, GREEN, SKYBLUE, ORANGE };
    Color bor[4] = { MAROON, DARKGREEN, DARKBLUE, BROWN };

    for (int i = 0; i < 4; i++)
    {
        float z = -4.5f + 3.0f * i;                       // un carril por figura
        float x = X0 + (X1 - X0) * e[i];                  // interpolación lineal (LERP) con e(u)
        DrawLine3D({ X0, 0.05f, z }, { X1, 0.05f, z }, GRAY);
        DrawCubeWires({ X0, 0.05f, z }, 0.3f, 0.1f, 0.3f, DARKGRAY);
        DrawCubeWires({ X1, 0.05f, z }, 0.3f, 0.1f, 0.3f, DARKGRAY);
        DibujarFigura(fig[i], { x, 1.0f, z }, 0.9f, rel[i], bor[i]);
    }
}

static void HudLineal(float t, const Camera3D &cam)
{
    float u = ProgresoU(t);
    float e[4] = { EaseLineal(u), EaseInQuad(u), EaseOutCubic(u), EaseSmoothstep(u) };
    const char *nombre[4] = { "Lineal  e = u", "InQuad  e = u*u", "OutCubic  e = 1-(1-u)^3", "Smoothstep  e = u*u*(3-2u)" };
    Color col[4] = { MAROON, DARKGREEN, DARKBLUE, BROWN };

    for (int i = 0; i < 4; i++)
        Etiqueta3D(nombre[i], { X0, 0.0f, -4.5f + 3.0f * i + 1.4f }, cam, col[i]);

    PanelHud(10, 10, 480, 190);
    DrawText("1. MOVIMIENTO LINEAL + EASING", 20, 18, 22, DARKBLUE);
    DrawText("u = fmodf(t, T) / duracion   ->   progreso normalizado 0..1", 20, 48, 16, DARKGRAY);
    DrawText("x = x0 + (x1 - x0) * e(u)    ->   e(u) cambia la ACELERACION", 20, 66, 16, DARKGRAY);
    DrawText(TextFormat("t = %.2f s     u = %.2f     v(lineal) = %.2f u/s", t, u, (X1 - X0) / DURACION), 20, 94, 18, BLACK);
    for (int i = 0; i < 4; i++)
        DrawText(TextFormat("e = %.2f", e[i]), 20 + i * 110, 124, 18, col[i]);
    DrawText("Misma duracion y misma meta: cambia SOLO la curva e(u).", 20, 158, 16, DARKGRAY);

    // --- Gráfica e(u) vs u
    int gx = 840, gy = 450, g = 230;
    PanelHud(gx - 30, gy - 40, g + 60, g + 75);
    DrawText("e(u)", gx - 24, gy - 34, 16, DARKGRAY);
    DrawText("u", gx + g + 10, gy + g + 2, 16, DARKGRAY);
    DrawLine(gx, gy + g, gx + g, gy + g, DARKGRAY);
    DrawLine(gx, gy, gx, gy + g, DARKGRAY);
    for (int i = 0; i < 4; i++)
    {
        for (int k = 0; k < 40; k++)
        {
            float a = k / 40.0f, b = (k + 1) / 40.0f;
            float ea = (i == 0) ? EaseLineal(a) : (i == 1) ? EaseInQuad(a) : (i == 2) ? EaseOutCubic(a) : EaseSmoothstep(a);
            float eb = (i == 0) ? EaseLineal(b) : (i == 1) ? EaseInQuad(b) : (i == 2) ? EaseOutCubic(b) : EaseSmoothstep(b);
            DrawLine(gx + (int)(a * g), gy + g - (int)(ea * g), gx + (int)(b * g), gy + g - (int)(eb * g), col[i]);
        }
        DrawCircle(gx + (int)(u * g), gy + g - (int)(e[i] * g), 5, col[i]);
    }
}


//  ESCENA 2 · MOVIMIENTO OSCILATORIO (M.A.S.)      x = A * sin(w t + fase)

static const float AMP = 4.0f;                    // amplitud
static const float FREC = 0.5f;                   // frecuencia en Hz (0.5 vueltas/s)

static void Oscilatorio3D(float t)
{
    float w = 2.0f * PI * FREC;                       // frecuencia angular  w = 2*pi*f
    float x = AMP * sinf(w * t);                      // posición  x(t) = A sin(w t)

    // 1) cubo: vaivén horizontal (X)
    DrawLine3D({ -AMP, 1.0f, -5.0f }, { AMP, 1.0f, -5.0f }, GRAY);
    DrawCubeWires({ -AMP, 1.0f, -5.0f }, 0.3f, 2.0f, 0.3f, DARKGRAY);
    DrawCubeWires({ AMP, 1.0f, -5.0f }, 0.3f, 2.0f, 0.3f, DARKGRAY);
    DibujarFigura(CUBO, { x, 1.0f, -5.0f }, 0.9f, RED, MAROON);

    // 2) tres esferas: vaivén vertical (Y) con distinta FASE
    float fase[3] = { 0.0f, PI / 2.0f, PI };          // desfases: 0, 90 y 180 grados
    Color rel[3] = { GREEN, LIME, DARKGREEN };
    for (int i = 0; i < 3; i++)
    {
        float xi = -4.0f + 4.0f * i;
        float y = 3.0f + 2.0f * sinf(w * t + fase[i]);   // y(t) = y0 + A sin(w t + fase)
        DrawLine3D({ xi, 1.0f, 0.0f }, { xi, 5.0f, 0.0f }, GRAY);
        DibujarFigura(ESFERA, { xi, y, 0.0f }, 0.7f, rel[i], DARKGREEN);
    }

    // 3) cilindro: oscilación AMORTIGUADA que reinicia con fmodf
    float tau = fmodf(t, 8.0f);                       // reinicia cada 8 s
    float xa = AMP * expf(-0.45f * tau) * sinf(w * tau);   // x(t) = A e^(-g t) sin(w t)
    DrawLine3D({ -AMP, 1.0f, 5.0f }, { AMP, 1.0f, 5.0f }, GRAY);
    DibujarFigura(CILINDRO, { xa, 0.9f, 5.0f }, 0.9f, SKYBLUE, DARKBLUE);
}

static void HudOscilatorio(float t, const Camera3D &cam)
{
    float w = 2.0f * PI * FREC;
    float x = AMP * sinf(w * t);
    float v = AMP * w * cosf(w * t);                  // velocidad  v = dx/dt = A w cos(w t)
    float a = -w * w * x;                             // aceleración a = -w^2 x

    Etiqueta3D("M.A.S.  x = A sin(wt)", { 0.0f, 0.0f, -5.0f + 1.6f }, cam, MAROON);
    Etiqueta3D("fase 0", { -4.0f, 0.0f, 0.0f }, cam, DARKGREEN);
    Etiqueta3D("fase 90 grados", { 0.0f, 0.0f, 0.0f }, cam, DARKGREEN);
    Etiqueta3D("fase 180 grados", { 4.0f, 0.0f, 0.0f }, cam, DARKGREEN);
    Etiqueta3D("amortiguado  A e^(-g t)", { 0.0f, 0.0f, 5.0f + 1.6f }, cam, DARKBLUE);

    PanelHud(10, 10, 480, 232);
    DrawText("2. MOVIMIENTO OSCILATORIO", 20, 18, 22, DARKBLUE);
    DrawText("Vaiven periodico alrededor de un punto de equilibrio.", 20, 48, 16, DARKGRAY);
    DrawText("x(t) = A sin(w t + fase)      w = 2 pi f      T = 1 / f", 20, 66, 16, DARKGRAY);
    DrawText(TextFormat("A = %.1f     f = %.2f Hz     w = %.2f rad/s     T = %.1f s", AMP, FREC, w, 1.0f / FREC), 20, 94, 16, BLACK);
    DrawText(TextFormat("x(t) = %6.2f", x), 20, 124, 18, MAROON);
    DrawText(TextFormat("v(t) = %6.2f    (maxima en x = 0)", v), 20, 148, 18, DARKGREEN);
    DrawText(TextFormat("a(t) = %6.2f    (maxima en los extremos)", a), 20, 172, 18, DARKBLUE);
    DrawText("a = -w^2 x : la aceleracion siempre apunta al centro.", 20, 202, 16, DARKGRAY);
}


//  ESCENA 3 · MOVIMIENTO ORBITAL      x = cx + r cos(th),  z = cz + r sin(th)

static const float R_PLANETA = 6.0f, W_PLANETA = 0.8f;    // órbita circular alrededor del sol
static const float R_LUNA = 1.8f,    W_LUNA = 3.0f;       // órbita alrededor del planeta
static const float RX_COMETA = 10.0f, RZ_COMETA = 6.0f, W_COMETA = 0.5f;   // elipse
static const float R_SAT = 3.0f,     W_SAT = 1.6f;        // órbita en el plano vertical XY

static void DibujarElipse(float rx, float rz, Color c)
{
    for (int k = 0; k < 72; k++)
    {
        float a = k * 2.0f * PI / 72.0f, b = (k + 1) * 2.0f * PI / 72.0f;
        DrawLine3D({ rx * cosf(a), 1.0f, rz * sinf(a) }, { rx * cosf(b), 1.0f, rz * sinf(b) }, c);
    }
}

static void Orbital3D(float t)
{
    // Planeta: círculo en el plano XZ
    float th = fmodf(W_PLANETA * t, 2.0f * PI);           // ángulo 0 .. 2pi (fmodf lo mantiene acotado)
    Vector3 planeta = { R_PLANETA * cosf(th), 1.0f, R_PLANETA * sinf(th) };   // x = r cos, z = r sin

    // Luna: mismo círculo, pero centrado en el PLANETA (movimiento relativo)
    float thL = fmodf(W_LUNA * t, 2.0f * PI);
    Vector3 luna = { planeta.x + R_LUNA * cosf(thL), 1.0f, planeta.z + R_LUNA * sinf(thL) };

    // Cometa: elipse (radios distintos en X y Z)
    float thC = fmodf(W_COMETA * t, 2.0f * PI);
    Vector3 cometa = { RX_COMETA * cosf(thC), 1.0f, RZ_COMETA * sinf(thC) };

    // Satélite: órbita en el plano vertical XY
    float thS = fmodf(W_SAT * t, 2.0f * PI);
    Vector3 sat = { R_SAT * cosf(thS), 1.0f + R_SAT * sinf(thS), 0.0f };

    // órbitas (guías)
    DrawCircle3D({ 0, 1, 0 }, R_PLANETA, { 1, 0, 0 }, 90.0f, Fade(DARKGRAY, 0.6f));
    DrawCircle3D(planeta, R_LUNA, { 1, 0, 0 }, 90.0f, Fade(DARKGRAY, 0.6f));
    DrawCircle3D({ 0, 1, 0 }, R_SAT, { 0, 0, 1 }, 0.0f, Fade(DARKGRAY, 0.6f));
    DibujarElipse(RX_COMETA, RZ_COMETA, Fade(PURPLE, 0.6f));

    DibujarFigura(ESFERA, { 0.0f, 1.0f, 0.0f }, 1.1f, GOLD, ORANGE);              // sol
    DibujarFigura(CUBO, planeta, 0.7f, SKYBLUE, DARKBLUE);                         // planeta
    DibujarFigura(ESFERA, luna, 0.35f, LIGHTGRAY, DARKGRAY);                       // luna
    DibujarFigura(CONO, cometa, 0.5f, PURPLE, DARKPURPLE);                         // cometa
    DibujarFigura(CILINDRO, sat, 0.35f, RED, MAROON);                              // satélite
}

static void HudOrbital(float t, const Camera3D &cam)
{
    float th = fmodf(W_PLANETA * t, 2.0f * PI);
    float v = W_PLANETA * R_PLANETA;                      // rapidez tangencial  v = w r
    float ac = W_PLANETA * W_PLANETA * R_PLANETA;         // aceleración centrípeta  a = w^2 r
    float T = 2.0f * PI / W_PLANETA;                      // periodo  T = 2 pi / w

    Etiqueta3D("sol", { 0.0f, 0.0f, 0.0f }, cam, ORANGE);
    Etiqueta3D("planeta: circulo (r, w)", { R_PLANETA, 0.0f, 0.0f }, cam, DARKBLUE);
    Etiqueta3D("cometa: elipse (rx, rz)", { RX_COMETA, 0.0f, 0.0f }, cam, DARKPURPLE);
    Etiqueta3D("satelite: plano XY", { 0.0f, 1.0f + R_SAT + 0.8f, 0.0f }, cam, MAROON);

    PanelHud(10, 10, 480, 232);
    DrawText("3. MOVIMIENTO ORBITAL", 20, 18, 22, DARKBLUE);
    DrawText("Un angulo que crece con el tiempo recorre un circulo:", 20, 48, 16, DARKGRAY);
    DrawText("x = cx + r cos(th)    z = cz + r sin(th)    th = w t", 20, 66, 16, DARKGRAY);
    DrawText(TextFormat("th = %.2f rad (%.0f grados)    w = %.2f rad/s    T = %.2f s", th, th * RAD2DEG, W_PLANETA, T), 20, 94, 16, BLACK);
    DrawText(TextFormat("r = %.1f    v = w r = %.2f u/s", R_PLANETA, v), 20, 122, 18, MAROON);
    DrawText(TextFormat("a centripeta = w^2 r = %.2f u/s^2", ac), 20, 146, 18, DARKBLUE);
    DrawText("Luna: centro = planeta (suma de movimientos). Cometa: rx != rz", 20, 178, 16, DARKGRAY);
    DrawText("Satelite: misma formula, pero en el plano XY en lugar de XZ.", 20, 198, 16, DARKGRAY);
}

// ===========================================================================
int main(void)
{
    InitWindow(1100, 720, "Hands-on 4 - Tutorial 2: Cinematica 3D (raylib)");
    SetTargetFPS(60);

    Camera3D cam = { 0 };
    cam.position = { 10.0f, 12.0f, 18.0f };
    cam.target = { 0.0f, 1.0f, 0.0f };
    cam.up = { 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    CamaraOrbital orbita = { 1.07f, 21.0f, 12.0f };
    int escena = 1;
    float t = 0.0f;
    float velocidad = 1.0f;
    bool pausa = false;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        if (IsKeyPressed(KEY_ONE))    { escena = 1; t = 0.0f; }
        if (IsKeyPressed(KEY_TWO))    { escena = 2; t = 0.0f; }
        if (IsKeyPressed(KEY_THREE))  { escena = 3; t = 0.0f; }
        if (IsKeyPressed(KEY_SPACE))  pausa = !pausa;
        if (IsKeyPressed(KEY_R))      t = 0.0f;
        if (IsKeyPressed(KEY_COMMA))  velocidad = Clamp(velocidad * 0.5f, 0.125f, 4.0f);
        if (IsKeyPressed(KEY_PERIOD)) velocidad = Clamp(velocidad * 2.0f, 0.125f, 4.0f);

        if (!pausa) t += dt * velocidad;
        ActualizarCamara(cam, orbita, dt);

        BeginDrawing();
        ClearBackground(RAYWHITE);

        BeginMode3D(cam);
        DibujarEscenarioBase();
        if (escena == 1) Lineal3D(t);
        if (escena == 2) Oscilatorio3D(t);
        if (escena == 3) Orbital3D(t);
        EndMode3D();

        if (escena == 1) HudLineal(t, cam);
        if (escena == 2) HudOscilatorio(t, cam);
        if (escena == 3) HudOrbital(t, cam);

        DrawText("[1] Lineal+easing  [2] Oscilatorio  [3] Orbital   |   [ESPACIO] pausa  [R] reinicia  [,][.] velocidad",
                 10, 690, 16, DARKGRAY);
        DrawText(TextFormat("t = %.2f s   x%.2f%s", t, velocidad, pausa ? "   PAUSA" : ""), 900, 10, 18, DARKGRAY);
        DrawText("Camara: flechas, W/S, raton", 900, 34, 14, GRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}

