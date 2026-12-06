#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>

typedef enum {
    ESTADO_IDLE = 0,
    ESTADO_CAMINAR,
    ESTADO_GOLPEAR
} EstadoCombate;

typedef struct {
    const char *nombre;
    Model model;
    Vector3 autoOffset;
    float autoScale;
    Vector3 pos;
    float yaw;
    float scale;
    EstadoCombate estado;
    float tiempoPaso;
    float tiempoGolpe;
    float duracionGolpe;
    float retrocesoX;
    float flashHit;
    int golpesDados;
} Personaje3D;


static void InspeccionarMallas(const char *etiqueta, Model m) {
    printf("=== %s | meshCount: %d | materialCount: %d ===\n",
           etiqueta, m.meshCount, m.materialCount);
    for (int i = 0; i < m.meshCount; i++) {
        BoundingBox b = GetMeshBoundingBox(m.meshes[i]);
        Vector3 centro = {
            (b.min.x + b.max.x) * 0.5f,
            (b.min.y + b.max.y) * 0.5f,
            (b.min.z + b.max.z) * 0.5f
        };
        Vector3 tam = {
            b.max.x - b.min.x,
            b.max.y - b.min.y,
            b.max.z - b.min.z
        };
        printf("  Mesh[%d]: verts=%d | mat=%d | centro=(%.2f, %.2f, %.2f) | tam=(%.2f, %.2f, %.2f)\n",
               i, m.meshes[i].vertexCount, m.meshMaterial[i],
               centro.x, centro.y, centro.z, tam.x, tam.y, tam.z);
    }
}

static BoundingBox CalcularBoxTotal(Model model) {
    BoundingBox total = { 0 };
    if (model.meshCount <= 0) return total;

    total = GetMeshBoundingBox(model.meshes[0]);
    for (int m = 1; m < model.meshCount; m++) {
        BoundingBox b = GetMeshBoundingBox(model.meshes[m]);
        if (b.min.x < total.min.x) total.min.x = b.min.x;
        if (b.min.y < total.min.y) total.min.y = b.min.y;
        if (b.min.z < total.min.z) total.min.z = b.min.z;
        if (b.max.x > total.max.x) total.max.x = b.max.x;
        if (b.max.y > total.max.y) total.max.y = b.max.y;
        if (b.max.z > total.max.z) total.max.z = b.max.z;
    }
    return total;
}

static void CalcularNormalizacion(Personaje3D *p, float alturaObjetivo) {
    p->autoOffset = (Vector3){ 0.0f, 0.0f, 0.0f };
    p->autoScale = 1.0f;

    if (p->model.meshCount <= 0) return;

    BoundingBox box = CalcularBoxTotal(p->model);
    float alto = box.max.y - box.min.y;
    if (alto > 0.0001f) {
        p->autoScale = alturaObjetivo / alto;
    }

    Vector3 centro = {
        (box.min.x + box.max.x) * 0.5f,
        box.min.y,
        (box.min.z + box.max.z) * 0.5f
    };
    p->autoOffset = (Vector3){ -centro.x, -centro.y, -centro.z };
}

static void ActualizarTransformacion(Personaje3D *p) {
    float totalScale = p->autoScale * p->scale;

    float bobY = 0.0f;
    float rollZ = 0.0f;
    float pitchX = 0.0f;
    float estocadaX = 0.0f;

    if (p->estado == ESTADO_CAMINAR) {
        bobY = fabsf(sinf(p->tiempoPaso * 12.0f)) * 0.07f;
        rollZ = sinf(p->tiempoPaso * 12.0f) * 4.0f * DEG2RAD;
    } else if (p->estado == ESTADO_GOLPEAR) {
        float t = p->tiempoGolpe / p->duracionGolpe; // 0.0 -> 1.0
        float curva = sinf(t * PI); // pico en el centro del golpe
        float dirMirada = (p->yaw >= 0.0f) ? 1.0f : -1.0f;
        estocadaX = dirMirada * curva * 0.35f;
        pitchX = dirMirada * curva * 14.0f * DEG2RAD;
    }

    Vector3 offsetEscalado = Vector3Scale(p->autoOffset, totalScale);

    Matrix mOffset = MatrixTranslate(offsetEscalado.x, offsetEscalado.y, offsetEscalado.z);
    Matrix mScale  = MatrixScale(totalScale, totalScale, totalScale);
    Matrix mAnim   = MatrixMultiply(MatrixRotateX(pitchX), MatrixRotateZ(rollZ));
    Matrix mRotY   = MatrixRotateY(p->yaw * DEG2RAD);
    Matrix mTrans  = MatrixTranslate(p->pos.x + estocadaX + p->retrocesoX,
                                     p->pos.y + bobY,
                                     p->pos.z);

    p->model.transform = MatrixMultiply(
        MatrixMultiply(MatrixMultiply(MatrixMultiply(mOffset, mScale), mAnim), mRotY),
        mTrans
    );
}

static BoundingBox ObtenerHurtbox(const Personaje3D *p) {
    float altura = 2.0f * p->scale;
    float ancho = 0.8f * p->scale;
    float prof = 0.8f * p->scale;
    float cx = p->pos.x + p->retrocesoX;

    return (BoundingBox){
        (Vector3){ cx - ancho * 0.5f, p->pos.y, p->pos.z - prof * 0.5f },
        (Vector3){ cx + ancho * 0.5f, p->pos.y + altura, p->pos.z + prof * 0.5f }
    };
}

static BoundingBox ObtenerHitboxGolpe(const Personaje3D *p) {
    float dir = (p->yaw >= 0.0f) ? 1.0f : -1.0f;
    float alcance = 0.9f * p->scale;
    float cx = p->pos.x + p->retrocesoX + dir * (0.5f * p->scale + alcance * 0.5f);

    return (BoundingBox){
        (Vector3){ cx - alcance * 0.5f, p->pos.y + 0.5f * p->scale, p->pos.z - 0.4f },
        (Vector3){ cx + alcance * 0.5f, p->pos.y + 1.6f * p->scale, p->pos.z + 0.4f }
    };
}

static void AplicarTintado(Personaje3D *p) {
    Color tint = WHITE;
    if (p->flashHit > 0.0f) {
        tint = (Color){ 255, 110, 110, 255 };
    }
    for (int i = 0; i < p->model.materialCount; i++) {
        p->model.materials[i].maps[MATERIAL_MAP_ALBEDO].color = tint;
    }
}

int main(void) {
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "Batman vs Ladron - Caminar y Golpear");
    SetTargetFPS(60);

    const char *batmanObj =
        "assets/personajes/batman/source/Xbox 360 - Batman_ Arkham Asylum - Heroes - Batman (Armored)/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured.obj";
    const char *ladronGlb = "assets/personajes/villano_generico/tower_tenant.glb";

    Personaje3D batman = {
        .nombre = "BATMAN",
        .model = LoadModel(batmanObj),
        .pos = { -1.8f, 0.0f, 0.0f },
        .yaw = 90.0f,
        .scale = 1.0f,
        .estado = ESTADO_IDLE,
        .duracionGolpe = 0.28f
    };
    CalcularNormalizacion(&batman, 2.0f);

    Personaje3D ladron = {
        .nombre = "LADRON",
        .model = LoadModel(ladronGlb),
        .pos = { 1.8f, 0.0f, 0.0f },
        .yaw = -90.0f,
        // Ajusta este multiplicador si tras normalizar sigue viendose mas bajo o alto que Batman
        .scale = 3.0f,
        .estado = ESTADO_IDLE,
        .duracionGolpe = 0.30f
    };
    CalcularNormalizacion(&ladron, 2.0f);

    Camera3D camera = {
        .position = { 0.0f, 2.0f, 7.0f },
        .target = { 0.0f, 1.1f, 0.0f },
        .up = { 0.0f, 1.0f, 0.0f },
        .fovy = 45.0f,
        .projection = CAMERA_PERSPECTIVE
    };

    int seleccionado = 0; // 0 = Batman, 1 = Ladron
    bool mostrarBoxes = false;

    InspeccionarMallas("BATMAN", batman.model);
    InspeccionarMallas("LADRON", ladron.model);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (IsKeyPressed(KEY_TAB)) {
            seleccionado = (seleccionado == 0) ? 1 : 0;
        }
        if (IsKeyPressed(KEY_H)) {
            mostrarBoxes = !mostrarBoxes;
        }

        Personaje3D *activo = (seleccionado == 0) ? &batman : &ladron;

        // Escala y rotacion manual
        if (IsKeyDown(KEY_Q)) activo->yaw -= 120.0f * dt;
        if (IsKeyDown(KEY_E)) activo->yaw += 120.0f * dt;

        if (IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD)) activo->scale += 0.8f * dt;
        if (IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT)) {
            activo->scale -= 0.8f * dt;
            if (activo->scale < 0.1f) activo->scale = 0.1f;
        }

        // Disparar golpe con J o SPACE
        if ((IsKeyPressed(KEY_J) || IsKeyPressed(KEY_SPACE)) && activo->estado != ESTADO_GOLPEAR) {
            activo->estado = ESTADO_GOLPEAR;
            activo->tiempoGolpe = 0.0f;
        }

        // Movimiento al caminar
        bool seMovio = false;
        if (activo->estado != ESTADO_GOLPEAR) {
            float vel = 3.2f;
            if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {
                activo->pos.x += vel * dt;
                activo->yaw = 90.0f;
                seMovio = true;
            }
            if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {
                activo->pos.x -= vel * dt;
                activo->yaw = -90.0f;
                seMovio = true;
            }
            if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) {
                activo->pos.z -= vel * dt;
                seMovio = true;
            }
            if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) {
                activo->pos.z += vel * dt;
                seMovio = true;
            }

            // Limites del escenario sidescroller 3D
            if (activo->pos.x < -8.0f) activo->pos.x = -8.0f;
            if (activo->pos.x >  8.0f) activo->pos.x =  8.0f;
            if (activo->pos.z < -3.0f) activo->pos.z = -3.0f;
            if (activo->pos.z >  3.0f) activo->pos.z =  3.0f;

            if (seMovio) {
                activo->estado = ESTADO_CAMINAR;
                activo->tiempoPaso += dt;
            } else {
                activo->estado = ESTADO_IDLE;
                activo->tiempoPaso = 0.0f;
            }
        }

        // Actualizar temporizador de golpe y colision con el otro personaje
        Personaje3D *personajes[2] = { &batman, &ladron };
        for (int i = 0; i < 2; i++) {
            Personaje3D *atacante = personajes[i];
            Personaje3D *defensor = personajes[1 - i];

            if (atacante->flashHit > 0.0f) {
                atacante->flashHit -= dt;
                if (atacante->flashHit < 0.0f) atacante->flashHit = 0.0f;
            }

            // Amortiguar retroceso
            atacante->retrocesoX = Lerp(atacante->retrocesoX, 0.0f, 10.0f * dt);

            if (atacante->estado == ESTADO_GOLPEAR) {
                float prevT = atacante->tiempoGolpe / atacante->duracionGolpe;
                atacante->tiempoGolpe += dt;
                float currT = atacante->tiempoGolpe / atacante->duracionGolpe;

                // Evaluar impacto en la ventana activa del golpe
                if (prevT < 0.55f && currT >= 0.55f) {
                    BoundingBox hb = ObtenerHitboxGolpe(atacante);
                    BoundingBox hurt = ObtenerHurtbox(defensor);
                    if (CheckCollisionBoxes(hb, hurt)) {
                        float dir = (atacante->yaw >= 0.0f) ? 1.0f : -1.0f;
                        defensor->retrocesoX += dir * 0.45f;
                        defensor->flashHit = 0.14f;
                        atacante->golpesDados++;
                    }
                }

                if (atacante->tiempoGolpe >= atacante->duracionGolpe) {
                    atacante->estado = ESTADO_IDLE;
                    atacante->tiempoGolpe = 0.0f;
                }
            }
        }

        if (IsKeyPressed(KEY_R)) {
            batman.pos = (Vector3){ -1.8f, 0.0f, 0.0f };
            batman.yaw = 90.0f;
            batman.scale = 1.0f;
            batman.retrocesoX = 0.0f;
            batman.golpesDados = 0;

            ladron.pos = (Vector3){ 1.8f, 0.0f, 0.0f };
            ladron.yaw = -90.0f;
            ladron.scale = 3.0f;
            ladron.retrocesoX = 0.0f;
            ladron.golpesDados = 0;
        }

        AplicarTintado(&batman);
        AplicarTintado(&ladron);
        ActualizarTransformacion(&batman);
        ActualizarTransformacion(&ladron);

        BeginDrawing();
            ClearBackground((Color){ 20, 22, 28, 255 });

            BeginMode3D(camera);
                DrawGrid(20, 1.0f);
                DrawModel(batman.model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                DrawModel(ladron.model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);

                if (mostrarBoxes) {
                    DrawBoundingBox(ObtenerHurtbox(&batman), SKYBLUE);
                    DrawBoundingBox(ObtenerHurtbox(&ladron), ORANGE);
                    if (activo->estado == ESTADO_GOLPEAR) {
                        DrawBoundingBox(ObtenerHitboxGolpe(activo), RED);
                    }
                }
            EndMode3D();

            DrawText("TAB: Cambiar | WASD/Flechas: Caminar | J/Espacio: Golpear | +/-: Escala | H: Hitboxes | R: Reset",
                     16, 16, 18, RAYWHITE);
            DrawText(TextFormat("Activo: %s | Escala: %.2f | Golpes Batman: %d | Golpes Ladron: %d",
                                activo->nombre, activo->scale, batman.golpesDados, ladron.golpesDados),
                     16, 42, 18, GOLD);
        EndDrawing();
    }

    UnloadModel(batman.model);
    UnloadModel(ladron.model);
    CloseWindow();
    return 0;
}