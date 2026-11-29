
//  HANDS-ON 4 TRANSFORMACIONES 3D con raylib (C++)

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>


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

    o.rad = Clamp(o.rad, 5.0f, 45.0f);
    o.alt = Clamp(o.alt, 1.0f, 30.0f);
    cam.position = { cosf(o.ang) * o.rad, o.alt, sinf(o.ang) * o.rad };
}

enum Figura { CUBO, ESFERA, CILINDRO, CONO, PRISMA, BARRA };


static void DibujarFigura(Figura f, Vector3 pos, Color relleno, Color borde, bool soloAlambre)
{
    Vector3 base = { pos.x, pos.y - 1.0f, pos.z };   // cilindro y cono se dibujan desde la base
    switch (f)
    {
    case CUBO:
        if (!soloAlambre) DrawCube(pos, 2.0f, 2.0f, 2.0f, relleno);
        DrawCubeWires(pos, 2.0f, 2.0f, 2.0f, borde);
        break;
    case ESFERA:
        if (!soloAlambre) DrawSphere(pos, 1.0f, relleno);
        DrawSphereWires(pos, 1.0f, 12, 12, borde);
        break;
    case CILINDRO:
        if (!soloAlambre) DrawCylinder(base, 0.9f, 0.9f, 2.0f, 20, relleno);
        DrawCylinderWires(base, 0.9f, 0.9f, 2.0f, 20, borde);
        break;
    case CONO:
        if (!soloAlambre) DrawCylinder(base, 0.0f, 1.0f, 2.0f, 24, relleno);
        DrawCylinderWires(base, 0.0f, 1.0f, 2.0f, 24, borde);
        break;
    case PRISMA:   // alargado en Y
        if (!soloAlambre) DrawCube(pos, 1.0f, 2.4f, 1.0f, relleno);
        DrawCubeWires(pos, 1.0f, 2.4f, 1.0f, borde);
        break;
    case BARRA:    // alargado en X
        if (!soloAlambre) DrawCube(pos, 2.6f, 1.0f, 1.0f, relleno);
        DrawCubeWires(pos, 2.6f, 1.0f, 1.0f, borde);
        break;
    }
}

static void DibujarFantasma(Figura f, Vector3 pos)
{
    DibujarFigura(f, pos, BLANK, Fade(GRAY, 0.8f), true);
}

static void DibujarEscenarioBase(void)
{
    DrawGrid(24, 1.0f);
    DrawLine3D({ 0, 0.02f, 0 }, { 3, 0.02f, 0 }, RED);     // eje X
    DrawLine3D({ 0, 0.02f, 0 }, { 0, 3, 0 }, GREEN);       // eje Y
    DrawLine3D({ 0, 0.02f, 0 }, { 0, 0.02f, 3 }, BLUE);    // eje Z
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

// Dibuja una matriz 4x4 con notación matemática (raylib la guarda por columnas).
static void Matriz4(Matrix m, int x, int y, Color c)
{
    float f[4][4] = { { m.m0, m.m4, m.m8,  m.m12 },
                      { m.m1, m.m5, m.m9,  m.m13 },
                      { m.m2, m.m6, m.m10, m.m14 },
                      { m.m3, m.m7, m.m11, m.m15 } };
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            DrawText(TextFormat("%6.2f", f[i][j]), x + 8 + j * 56, y + i * 20, 16, c);
    DrawRectangle(x, y - 2, 3, 82, DARKGRAY);       // corchete [
    DrawRectangle(x + 232, y - 2, 3, 82, DARKGRAY); // corchete ]
}


//  ESCENA 1 · TRASLACIÓN         P' = P + T

static const Vector3 TR_P[4] = { { -6.0f, 1.0f, -4.0f }, { 1.0f, 1.0f, -4.0f },
                                 { 6.0f, 1.0f, -1.0f }, { -4.0f, 1.0f, 4.0f } };

// Traslada la figura 'f' (ubicada en P) un vector T.
static void Trasladar(Figura f, Vector3 P, Vector3 T, Color relleno, Color borde)
{
    Vector3 Pp = Vector3Add(P, T);                    // P' = P + T
    DibujarFantasma(f, P);                            // posición original
    DrawLine3D(P, Pp, borde);                         // el vector T (de P a P')
    rlPushMatrix();                                   // aísla la transformación
    rlTranslatef(T.x, T.y, T.z);                      // la GPU suma T a cada vértice
    DibujarFigura(f, P, relleno, borde, false);
    rlPopMatrix();                                    // restaura la matriz
}

static void Traslacion3D(float t)
{
    float d = 2.0f * (1.0f - cosf(1.2f * t));         // desplazamiento suave: 0 .. 4
    Vector3 T = { d, 0.0f, 0.0f };                    // vector de traslación
    Trasladar(CUBO,     TR_P[0], T, RED, MAROON);
    Trasladar(ESFERA,   TR_P[1], { 0.0f, d, 0.0f }, GREEN, DARKGREEN);
    Trasladar(CILINDRO, TR_P[2], { 0.0f, 0.0f, d }, BLUE, DARKBLUE);
    Trasladar(CONO,     TR_P[3], { d, 0.5f * d, -0.75f * d }, ORANGE, BROWN);   // T general
}

static void HudTraslacion(float t, const Camera3D &cam)
{
    float d = 2.0f * (1.0f - cosf(1.2f * t));
    Vector3 P = TR_P[0];
    Vector3 T = { d, 0.0f, 0.0f };
    Vector3 Pp = Vector3Add(P, T);
    Matrix M = MatrixTranslate(T.x, T.y, T.z);        // matriz 4x4 de traslación
    Vector3 Pm = Vector3Transform(P, M);              // P' = M * P  (igual que P + T)

    Etiqueta3D("T = (d,0,0)", { -4.0f, 2.2f, -4.0f }, cam, MAROON);
    Etiqueta3D("T = (0,d,0)", { 1.0f, 3.0f, -4.0f }, cam, DARKGREEN);
    Etiqueta3D("T = (0,0,d)", { 6.0f, 2.2f, -1.0f }, cam, DARKBLUE);
    Etiqueta3D("T general", { -4.0f, 2.2f, 4.0f }, cam, BROWN);

    PanelHud(10, 10, 470, 290);
    DrawText("1. TRASLACION  :  P' = P + T", 20, 18, 22, DARKBLUE);
    DrawText("Mover = sumar un vector T a cada vertice. No cambia", 20, 48, 16, DARKGRAY);
    DrawText("tamano ni orientacion. Figuras fantasma = posicion original.", 20, 66, 16, DARKGRAY);
    DrawText(TextFormat("Cubo rojo:  P = (%.2f, %.2f, %.2f)", P.x, P.y, P.z), 20, 96, 18, BLACK);
    DrawText(TextFormat("            T = (%.2f, %.2f, %.2f)", T.x, T.y, T.z), 20, 118, 18, BLACK);
    DrawText(TextFormat("   P' = P + T = (%.2f, %.2f, %.2f)", Pp.x, Pp.y, Pp.z), 20, 140, 18, MAROON);
    DrawText("Forma matricial (coordenadas homogeneas):  P' = M * P", 20, 172, 16, DARKGRAY);
    Matriz4(M, 30, 198, DARKBLUE);
    DrawText(TextFormat("M*P = (%.2f, %.2f, %.2f)", Pm.x, Pm.y, Pm.z), 290, 232, 18, MAROON);
    DrawText("Ultima columna de M = vector T", 20, 282 - 4, 14, GRAY);
}


//  ESCENA 2 · ROTACIÓN          P' = R(θ) · P

static void Rotacion3D(float t)
{
    float ang = fmodf(t * 60.0f, 360.0f);             // grados: 60 grados/s, da la vuelta

    
    DrawLine3D({ -8, 1.5f, -4 }, { -2, 1.5f, -4 }, Fade(RED, 0.6f));      // eje X
    rlPushMatrix();
    rlTranslatef(-5.0f, 1.5f, -4.0f);                 // lo coloca en el mundo
    rlRotatef(ang, 1.0f, 0.0f, 0.0f);                 // gira sobre el eje X (1,0,0)
    DibujarFigura(PRISMA, { 0, 0, 0 }, RED, MAROON, false);
    rlPopMatrix();

    DrawLine3D({ 0, -1.0f, -4 }, { 0, 4.0f, -4 }, Fade(GREEN, 0.6f));     // eje Y
    rlPushMatrix();
    rlTranslatef(0.0f, 1.5f, -4.0f);
    rlRotatef(ang, 0.0f, 1.0f, 0.0f);                 // gira sobre el eje Y (0,1,0)
    DibujarFigura(BARRA, { 0, 0, 0 }, GREEN, DARKGREEN, false);
    rlPopMatrix();

    DrawLine3D({ 5, 1.5f, -7 }, { 5, 1.5f, -1 }, Fade(BLUE, 0.6f));       // eje Z
    rlPushMatrix();
    rlTranslatef(5.0f, 1.5f, -4.0f);
    rlRotatef(ang, 0.0f, 0.0f, 1.0f);                 // gira sobre el eje Z (0,0,1)
    DibujarFigura(PRISMA, { 0, 0, 0 }, BLUE, DARKBLUE, false);
    rlPopMatrix();

    
    Vector3 cIzq = { -5.0f, 1.0f, 5.0f };
    Vector3 cDer = { 5.0f, 1.0f, 5.0f };
    DrawCircle3D(cIzq, 2.0f, { 1, 0, 0 }, 90.0f, Fade(GRAY, 0.7f));
    DrawCircle3D(cDer, 2.0f, { 1, 0, 0 }, 90.0f, Fade(GRAY, 0.7f));

    rlPushMatrix();
    rlTranslatef(cIzq.x, cIzq.y, cIzq.z);             // centro del escenario izquierdo
    rlTranslatef(2.0f, 0.0f, 0.0f);                   // 1) traslación ...
    rlRotatef(ang, 0.0f, 1.0f, 0.0f);                 // 2) ... luego rotación: gira sobre si mismo
    DibujarFigura(CUBO, { 0, 0, 0 }, ORANGE, BROWN, false);
    rlPopMatrix();

    rlPushMatrix();
    rlTranslatef(cDer.x, cDer.y, cDer.z);             // centro del escenario derecho
    rlRotatef(ang, 0.0f, 1.0f, 0.0f);                 // 1) rotación ...
    rlTranslatef(2.0f, 0.0f, 0.0f);                   // 2) ... luego traslación: ORBITA el centro
    DibujarFigura(CUBO, { 0, 0, 0 }, SKYBLUE, DARKBLUE, false);
    rlPopMatrix();
}

static void HudRotacion(float t, int eje, const Camera3D &cam)
{
    float ang = fmodf(t * 60.0f, 360.0f);
    const char *nombre = (eje == 0) ? "Rx" : (eje == 2) ? "Rz" : "Ry";
    Matrix R = MatrixRotateY(ang * DEG2RAD);          // matriz de rotación sobre Y
    if (eje == 0) R = MatrixRotateX(ang * DEG2RAD);   // ... o sobre X
    if (eje == 2) R = MatrixRotateZ(ang * DEG2RAD);   // ... o sobre Z
    Vector3 P = { 1.0f, 1.0f, 1.0f };
    Vector3 Pp = Vector3Transform(P, R);              // P' = R * P

    Etiqueta3D("eje X (1,0,0)", { -5.0f, 3.2f, -4.0f }, cam, MAROON);
    Etiqueta3D("eje Y (0,1,0)", { 0.0f, 3.2f, -4.0f }, cam, DARKGREEN);
    Etiqueta3D("eje Z (0,0,1)", { 5.0f, 3.2f, -4.0f }, cam, DARKBLUE);
    Etiqueta3D("T luego R: gira sobre si mismo", { -5.0f, 2.4f, 5.0f }, cam, BROWN);
    Etiqueta3D("R luego T: orbita el centro", { 5.0f, 2.4f, 5.0f }, cam, DARKBLUE);

    PanelHud(10, 10, 470, 320);
    DrawText("2. ROTACION  :  P' = R(theta) * P", 20, 18, 22, DARKBLUE);
    DrawText("Gira cada vertice alrededor de un eje que pasa por el", 20, 48, 16, DARKGRAY);
    DrawText("origen local. Conserva forma y tamano. Angulo en grados.", 20, 66, 16, DARKGRAY);
    DrawText(TextFormat("theta = %.1f grados = %.3f rad", ang, ang * DEG2RAD), 20, 96, 18, BLACK);
    DrawText(TextFormat("Matriz %s(theta)   (teclas X / Y / Z)", nombre), 20, 124, 16, DARKGRAY);
    Matriz4(R, 30, 150, DARKBLUE);
    DrawText(TextFormat("P  = (%.2f, %.2f, %.2f)", P.x, P.y, P.z), 20, 240, 18, BLACK);
    DrawText(TextFormat("P' = (%.2f, %.2f, %.2f)", Pp.x, Pp.y, Pp.z), 20, 262, 18, MAROON);
    DrawText("Orden: las llamadas se componen M = T*R, y al vertice", 20, 290, 14, GRAY);
    DrawText("se le aplica primero la ULTIMA llamada hecha.", 20, 306, 14, GRAY);
}


//  ESCENA 3 · ESCALAMIENTO       P' = S · P

static void Escalamiento3D(float t)
{
    float s  = 1.0f + 0.5f * sinf(t * 1.5f);          // factor que oscila: 0.5 .. 1.5
    float sx = s, sy = 1.0f / s, sz = 1.0f;           // no uniforme (estira y aplasta)

    DibujarFantasma(CUBO, { -6.0f, 2.2f, -4.0f });
    rlPushMatrix();
    rlTranslatef(-6.0f, 2.2f, -4.0f);                 // lo coloca en el mundo
    rlScalef(s, s, s);                                // UNIFORME: mismo factor en X, Y, Z
    DibujarFigura(CUBO, { 0, 0, 0 }, RED, MAROON, false);
    rlPopMatrix();

    DibujarFantasma(CUBO, { 0.0f, 2.2f, -4.0f });
    rlPushMatrix();
    rlTranslatef(0.0f, 2.2f, -4.0f);
    rlScalef(sx, sy, sz);                             // NO UNIFORME: factor distinto por eje
    DibujarFigura(CUBO, { 0, 0, 0 }, GREEN, DARKGREEN, false);
    rlPopMatrix();

    DibujarFantasma(CILINDRO, { 6.0f, 2.2f, -4.0f });
    rlPushMatrix();
    rlTranslatef(6.0f, 2.2f, -4.0f);
    rlScalef(1.0f, s, 1.0f);                          // solo la altura (eje Y)
    DibujarFigura(CILINDRO, { 0, 0, 0 }, BLUE, DARKBLUE, false);
    rlPopMatrix();

    // --- El ORDEN importa: escalar respecto del centro del objeto o del origen del mundo
    DibujarFantasma(ESFERA, { -5.0f, 2.2f, 5.0f });
    DibujarFantasma(ESFERA, { 5.0f, 2.2f, 5.0f });
    DrawSphere({ 0.0f, 0.0f, 0.0f }, 0.2f, BLACK);    // origen del mundo

    rlPushMatrix();
    rlTranslatef(-5.0f, 2.2f, 5.0f);                  // 1) colocar ...
    rlScalef(s, s, s);                                // 2) ... y escalar: crece en su lugar
    DibujarFigura(ESFERA, { 0, 0, 0 }, ORANGE, BROWN, false);
    rlPopMatrix();

    rlPushMatrix();
    rlScalef(s, s, s);                                // 1) escalar ...
    rlTranslatef(5.0f, 2.2f, 5.0f);                   // 2) ... y colocar: se aleja del origen
    DibujarFigura(ESFERA, { 0, 0, 0 }, SKYBLUE, DARKBLUE, false);
    rlPopMatrix();
}

static void HudEscalamiento(float t, const Camera3D &cam)
{
    float s  = 1.0f + 0.5f * sinf(t * 1.5f);
    float sx = s, sy = 1.0f / s, sz = 1.0f;
    Matrix S = MatrixScale(sx, sy, sz);               // matriz diagonal de escala
    Vector3 P = { 1.0f, 1.0f, 1.0f };
    Vector3 Pp = Vector3Transform(P, S);              // P' = S * P  =  (sx*x, sy*y, sz*z)

    Etiqueta3D("uniforme (s,s,s)", { -6.0f, 4.6f, -4.0f }, cam, MAROON);
    Etiqueta3D("no uniforme (s,1/s,1)", { 0.0f, 4.9f, -4.0f }, cam, DARKGREEN);
    Etiqueta3D("solo altura (1,s,1)", { 6.0f, 4.6f, -4.0f }, cam, DARKBLUE);
    Etiqueta3D("T luego S: crece en su lugar", { -5.0f, 4.6f, 5.0f }, cam, BROWN);
    Etiqueta3D("S luego T: se aleja del origen", { 5.0f, 4.6f, 5.0f }, cam, DARKBLUE);

    PanelHud(10, 10, 470, 320);
    DrawText("3. ESCALAMIENTO  :  P' = S * P", 20, 18, 22, DARKBLUE);
    DrawText("Multiplica cada coordenada por un factor. s > 1 agranda,", 20, 48, 16, DARKGRAY);
    DrawText("0 < s < 1 reduce, s < 0 refleja. Escala respecto al ORIGEN.", 20, 66, 16, DARKGRAY);
    DrawText(TextFormat("s = %.2f     (sx, sy, sz) = (%.2f, %.2f, %.2f)", s, sx, sy, sz), 20, 96, 18, BLACK);
    DrawText("Matriz S (diagonal):", 20, 124, 16, DARKGRAY);
    Matriz4(S, 30, 150, DARKBLUE);
    DrawText(TextFormat("P  = (%.2f, %.2f, %.2f)", P.x, P.y, P.z), 20, 240, 18, BLACK);
    DrawText(TextFormat("P' = (%.2f, %.2f, %.2f)", Pp.x, Pp.y, Pp.z), 20, 262, 18, MAROON);
    DrawText("Esfera naranja: T luego S. Esfera azul: S luego T (el", 20, 290, 14, GRAY);
    DrawText("centro tambien se escala). Punto negro = origen del mundo.", 20, 306, 14, GRAY);
}

// ===========================================================================
int main(void)
{
    InitWindow(1100, 720, "Hands-on 4 - Tutorial 1: Transformaciones 3D (raylib)");
    SetTargetFPS(60);

    Camera3D cam = { 0 };
    cam.position = { 10.0f, 10.0f, 16.0f };
    cam.target = { 0.0f, 1.0f, 0.0f };
    cam.up = { 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    CamaraOrbital orbita = { 1.07f, 19.0f, 11.0f };
    int escena = 1;
    int eje = 1;            // 0 = X, 1 = Y, 2 = Z (matriz de rotación mostrada)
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
        if (IsKeyPressed(KEY_X))      eje = 0;
        if (IsKeyPressed(KEY_Y))      eje = 1;
        if (IsKeyPressed(KEY_Z))      eje = 2;

        if (!pausa) t += dt * velocidad;
        ActualizarCamara(cam, orbita, dt);

        BeginDrawing();
        ClearBackground(RAYWHITE);

        BeginMode3D(cam);
        DibujarEscenarioBase();
        if (escena == 1) Traslacion3D(t);
        if (escena == 2) Rotacion3D(t);
        if (escena == 3) Escalamiento3D(t);
        EndMode3D();

        if (escena == 1) HudTraslacion(t, cam);
        if (escena == 2) HudRotacion(t, eje, cam);
        if (escena == 3) HudEscalamiento(t, cam);

        DrawText("[1] Traslacion  [2] Rotacion  [3] Escalamiento   |   [ESPACIO] pausa  [R] reinicia  [,][.] velocidad",
                 10, 690, 16, DARKGRAY);
        DrawText(TextFormat("t = %.2f s   x%.2f%s", t, velocidad, pausa ? "   PAUSA" : ""), 900, 10, 18, DARKGRAY);
        DrawText("Camara: flechas, W/S, raton", 900, 34, 14, GRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}

