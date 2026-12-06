/*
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

typedef struct {
    Model model;
    Vector3 autoOffset;
    float autoScale;
    Vector3 pos;
    float yaw;
    float scale;
} Escenario3D;

static BoundingBox CalcularBoxTotal(Model model) {
    BoundingBox total = { 0 };
    if (model.meshCount <= 0 || model.meshes == NULL) return total;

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

static void PrepararColoresSinTextura(Model model, Color fallbackSinTextura) {

    if (model.materialCount <= 0 || model.materials == NULL) {
        return;
    }

    for (int i = 0; i < model.materialCount; i++) {

        MaterialMap *albedo =
            &model.materials[i].maps[MATERIAL_MAP_ALBEDO];

        Texture2D tex = albedo->texture;

        // Si no existe textura, revisamos el color importado.
        if (tex.id == 0) {

            // Solo asignamos el color alternativo cuando
            // el material no tiene un color definido.
            if (albedo->color.r == 255 &&
                albedo->color.g == 255 &&
                albedo->color.b == 255 &&
                albedo->color.a == 255) {

                albedo->color = fallbackSinTextura;
            }
        }

        // Si existe textura, conservamos el material original.
    }
}
static void NormalizarPersonaje(Personaje3D *p, float alturaObjetivo) {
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

static void NormalizarEscenario(Escenario3D *e, float anchoObjetivo) {
    e->autoOffset = (Vector3){ 0.0f, 0.0f, 0.0f };
    e->autoScale = 1.0f;
    if (e->model.meshCount <= 0) return;

    BoundingBox box = CalcularBoxTotal(e->model);
    float anchoX = box.max.x - box.min.x;
    float anchoZ = box.max.z - box.min.z;
    float mayorHorizontal = (anchoX > anchoZ) ? anchoX : anchoZ;

    if (mayorHorizontal > 0.0001f) {
        e->autoScale = anchoObjetivo / mayorHorizontal;
    }

    Vector3 centro = {
        (box.min.x + box.max.x) * 0.5f,
        box.min.y,
        (box.min.z + box.max.z) * 0.5f
    };
    e->autoOffset = (Vector3){ -centro.x, -centro.y, -centro.z };

    printf("[ESCENARIO] Meshes: %d | Mats: %d | Box min:(%.2f, %.2f, %.2f) max:(%.2f, %.2f, %.2f) | autoScale: %.4f\n",
           e->model.meshCount, e->model.materialCount,
           box.min.x, box.min.y, box.min.z,
           box.max.x, box.max.y, box.max.z, e->autoScale);
}

static void ActualizarTransformEscenario(Escenario3D *e) {
    if (e->model.meshCount <= 0) return;
    float totalScale = e->autoScale * e->scale;
    Vector3 offsetEscalado = Vector3Scale(e->autoOffset, totalScale);

    Matrix mOffset = MatrixTranslate(offsetEscalado.x, offsetEscalado.y, offsetEscalado.z);
    Matrix mScale  = MatrixScale(totalScale, totalScale, totalScale);
    Matrix mRotY   = MatrixRotateY(e->yaw * DEG2RAD);
    Matrix mTrans  = MatrixTranslate(e->pos.x, e->pos.y, e->pos.z);

    e->model.transform = MatrixMultiply(
        MatrixMultiply(MatrixMultiply(mOffset, mScale), mRotY),
        mTrans
    );
}

static void ActualizarTransformPersonaje(Personaje3D *p) {
    if (p->model.meshCount <= 0) return;
    float totalScale = p->autoScale * p->scale;

    float bobY = 0.0f;
    float rollZ = 0.0f;
    float pitchX = 0.0f;
    float estocadaX = 0.0f;
    float estocadaZ = 0.0f;

    float radYaw = p->yaw * DEG2RAD;
    float fwdX = sinf(radYaw);
    float fwdZ = cosf(radYaw);

    if (p->estado == ESTADO_CAMINAR) {
        bobY = fabsf(sinf(p->tiempoPaso * 10.0f)) * 0.015f;
        rollZ = sinf(p->tiempoPaso * 10.0f) * 2.5f * DEG2RAD;
        pitchX = 5.0f * DEG2RAD;
    } else if (p->estado == ESTADO_GOLPEAR) {
        float t = p->tiempoGolpe / p->duracionGolpe;
        float curva = sinf(t * PI);
        estocadaX = fwdX * curva * 0.35f;
        estocadaZ = fwdZ * curva * 0.35f;
        pitchX = curva * 14.0f * DEG2RAD;
    }

    Vector3 offsetEscalado = Vector3Scale(p->autoOffset, totalScale);

    Matrix mOffset = MatrixTranslate(offsetEscalado.x, offsetEscalado.y, offsetEscalado.z);
    Matrix mScale  = MatrixScale(totalScale, totalScale, totalScale);
    Matrix mAnim   = MatrixMultiply(MatrixRotateX(pitchX), MatrixRotateZ(rollZ));
    Matrix mRotY   = MatrixRotateY(radYaw);
    Matrix mTrans  = MatrixTranslate(p->pos.x + estocadaX + p->retrocesoX,
                                     p->pos.y + bobY,
                                     p->pos.z + estocadaZ);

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
    float radYaw = p->yaw * DEG2RAD;
    float fwdX = sinf(radYaw);
    float fwdZ = cosf(radYaw);
    float alcance = 0.9f * p->scale;
    float distCentro = (0.5f + alcance * 0.5f) * p->scale;

    float cx = p->pos.x + p->retrocesoX + fwdX * distCentro;
    float cz = p->pos.z + fwdZ * distCentro;

    return (BoundingBox){
        (Vector3){ cx - alcance * 0.5f, p->pos.y + 0.5f * p->scale, cz - 0.4f },
        (Vector3){ cx + alcance * 0.5f, p->pos.y + 1.6f * p->scale, cz + 0.4f }
    };
}

static void AplicarTintado(Personaje3D *p) {
    if (p->model.materialCount <= 0 || p->model.materials == NULL) return;

    if (p->flashHit > 0.0f) {
        Color hitColor = (Color){ 255, 110, 110, 255 };
        for (int i = 0; i < p->model.materialCount; i++) {
            p->model.materials[i].maps[MATERIAL_MAP_ALBEDO].color = hitColor;
        }
    } else {
        PrepararColoresSinTextura(p->model, (Color){ 180, 180, 180, 255 });
    }
}

int main(void) {
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "Gotham by Night - Batman vs Ladron");
    SetTargetFPS(60);

// 1. Cargar Escenario Gotham
Escenario3D gotham = {
    .model = LoadModel("assets/Escenario/gotham_by_night.glb"),
    .pos = { 0.0f, 0.0f, -2.0f },
    .yaw = 0.0f,
    .scale = 1.0f
};

// Comprobar que el modelo se haya cargado.
if (gotham.model.meshCount <= 0 ||
    gotham.model.materialCount <= 0 ||
    gotham.model.materials == NULL) {

    printf("[ERROR] No se pudo cargar correctamente Gotham.\n");

} else {

    printf("\n========== MATERIALES GOTHAM ==========\n");

    printf("Meshes: %d\n", gotham.model.meshCount);
    printf("Materiales: %d\n", gotham.model.materialCount);

    for (int i = 0; i < gotham.model.materialCount; i++) {

        MaterialMap albedo =
            gotham.model.materials[i].maps[MATERIAL_MAP_ALBEDO];

        printf(
            "Material %d | Textura ID: %u | "
            "Color: R:%d G:%d B:%d A:%d | "
            "Dimensiones: %dx%d\n",

            i,
            albedo.texture.id,

            albedo.color.r,
            albedo.color.g,
            albedo.color.b,
            albedo.color.a,

            albedo.texture.width,
            albedo.texture.height
        );
    }

    printf("=======================================\n\n");
}

NormalizarEscenario(&gotham, 28.0f);

    // 2. Cargar Batman
    const char *batmanObj =
        "assets/personajes/batman/source/Xbox 360 - Batman_ Arkham Asylum - Heroes - Batman (Armored)/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured.obj";

    Personaje3D batman = {
        .nombre = "BATMAN",
        .model = LoadModel(batmanObj),
        .pos = { -1.8f, 0.0f, 0.5f },
        .yaw = 90.0f,
        .scale = 1.0f,
        .estado = ESTADO_IDLE,
        .duracionGolpe = 0.28f
    };
    PrepararColoresSinTextura(batman.model, (Color){ 170, 170, 170, 255 });
    NormalizarPersonaje(&batman, 2.0f);

    // 3. Cargar Ladron
    Personaje3D ladron = {
        .nombre = "LADRON",
        .model = LoadModel("assets/personajes/villano_generico/tower_tenant.glb"),
        .pos = { 1.8f, 0.0f, 0.5f },
        .yaw = -90.0f,
        .scale = 3.0f,
        .estado = ESTADO_IDLE,
        .duracionGolpe = 0.30f
    };
    PrepararColoresSinTextura(ladron.model, (Color){ 170, 170, 170, 255 });
    NormalizarPersonaje(&ladron, 2.0f);

    printf("[RESUMEN] Gotham meshes: %d | Batman meshes: %d | Ladron meshes: %d\n",
           gotham.model.meshCount, batman.model.meshCount, ladron.model.meshCount);

    Camera3D camera = {
        .position = { 0.0f, 2.2f, 7.5f },
        .target = { 0.0f, 1.2f, 0.0f },
        .up = { 0.0f, 1.0f, 0.0f },
        .fovy = 45.0f,
        .projection = CAMERA_PERSPECTIVE
    };

    int seleccionado = 0; // 0 = Batman, 1 = Ladron
    bool mostrarGrid = false;
    bool mostrarBoxes = false;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (IsKeyPressed(KEY_TAB)) seleccionado = (seleccionado == 0) ? 1 : 0;
        if (IsKeyPressed(KEY_G)) mostrarGrid = !mostrarGrid;
        if (IsKeyPressed(KEY_H)) mostrarBoxes = !mostrarBoxes;

        Personaje3D *activo = (seleccionado == 0) ? &batman : &ladron;

        // Ajustar altura (Y), escala y rotacion del escenario Gotham en vivo
        if (IsKeyDown(KEY_I)) gotham.pos.y += 2.0f * dt;
        if (IsKeyDown(KEY_K)) gotham.pos.y -= 2.0f * dt;
        if (IsKeyDown(KEY_O)) gotham.scale += 0.4f * dt;
        if (IsKeyDown(KEY_L)) {
            gotham.scale -= 0.4f * dt;
            if (gotham.scale < 0.05f) gotham.scale = 0.05f;
        }
        if (IsKeyDown(KEY_U)) gotham.yaw -= 45.0f * dt;
        if (IsKeyDown(KEY_P)) gotham.yaw += 45.0f * dt;

        // Escala y rotacion del personaje activo
        if (IsKeyDown(KEY_Q)) activo->yaw -= 120.0f * dt;
        if (IsKeyDown(KEY_E)) activo->yaw += 120.0f * dt;

        if (IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD)) activo->scale += 0.8f * dt;
        if (IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT)) {
            activo->scale -= 0.8f * dt;
            if (activo->scale < 0.1f) activo->scale = 0.1f;
        }

        // Golpear con J o SPACE
        if ((IsKeyPressed(KEY_J) || IsKeyPressed(KEY_SPACE)) && activo->estado != ESTADO_GOLPEAR) {
            activo->estado = ESTADO_GOLPEAR;
            activo->tiempoGolpe = 0.0f;
        }

        // Caminar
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

            if (activo->pos.x < -10.0f) activo->pos.x = -10.0f;
            if (activo->pos.x >  10.0f) activo->pos.x =  10.0f;
            if (activo->pos.z <  -3.5f) activo->pos.z =  -3.5f;
            if (activo->pos.z >   3.5f) activo->pos.z =   3.5f;

            if (seMovio) {
                activo->estado = ESTADO_CAMINAR;
                activo->tiempoPaso += dt;
            } else {
                activo->estado = ESTADO_IDLE;
                activo->tiempoPaso = 0.0f;
            }
        }

        // Logica de combate
        Personaje3D *personajes[2] = { &batman, &ladron };
        for (int i = 0; i < 2; i++) {
            Personaje3D *atacante = personajes[i];
            Personaje3D *defensor = personajes[1 - i];

            if (atacante->flashHit > 0.0f) {
                atacante->flashHit -= dt;
                if (atacante->flashHit < 0.0f) atacante->flashHit = 0.0f;
            }

            atacante->retrocesoX = Lerp(atacante->retrocesoX, 0.0f, 10.0f * dt);

            if (atacante->estado == ESTADO_GOLPEAR) {
                float prevT = atacante->tiempoGolpe / atacante->duracionGolpe;
                atacante->tiempoGolpe += dt;
                float currT = atacante->tiempoGolpe / atacante->duracionGolpe;

                if (prevT < 0.55f && currT >= 0.55f) {
                    if (CheckCollisionBoxes(ObtenerHitboxGolpe(atacante), ObtenerHurtbox(defensor))) {
                        float dirX = sinf(atacante->yaw * DEG2RAD);
                        defensor->retrocesoX += dirX * 0.45f;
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

        // Camara sigue suavemente al personaje activo en X
        camera.target.x = Lerp(camera.target.x, activo->pos.x, 5.0f * dt);
        camera.position.x = camera.target.x;

        if (IsKeyPressed(KEY_R)) {
            gotham.pos = (Vector3){ 0.0f, 0.0f, -2.0f };
            gotham.yaw = 0.0f;
            gotham.scale = 1.0f;

            batman.pos = (Vector3){ -1.8f, 0.0f, 0.5f };
            batman.yaw = 90.0f;
            batman.scale = 1.0f;
            batman.retrocesoX = 0.0f;

            ladron.pos = (Vector3){ 1.8f, 0.0f, 0.5f };
            ladron.yaw = -90.0f;
            ladron.scale = 3.0f;
            ladron.retrocesoX = 0.0f;
        }

        AplicarTintado(&batman);
        AplicarTintado(&ladron);
        ActualizarTransformEscenario(&gotham);
        ActualizarTransformPersonaje(&batman);
        ActualizarTransformPersonaje(&ladron);

        BeginDrawing();
            ClearBackground((Color){ 10, 12, 20, 255 });

            BeginMode3D(camera);
                if (gotham.model.meshCount > 0) {
                    DrawModel(gotham.model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }
                if (mostrarGrid) DrawGrid(24, 1.0f);

                if (batman.model.meshCount > 0) {
                    DrawModel(batman.model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }
                if (ladron.model.meshCount > 0) {
                    DrawModel(ladron.model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }

                if (mostrarBoxes) {
                    DrawBoundingBox(ObtenerHurtbox(&batman), SKYBLUE);
                    DrawBoundingBox(ObtenerHurtbox(&ladron), ORANGE);
                    if (activo->estado == ESTADO_GOLPEAR) {
                        DrawBoundingBox(ObtenerHitboxGolpe(activo), RED);
                    }
                }
            EndMode3D();

            DrawText("TAB: Personaje | WASD: Caminar | J/Espacio: Golpear | Q/E: Rotar | +/-: Escala PJ | G: Grid | H: Hitbox",
                     16, 16, 17, RAYWHITE);
            DrawText(TextFormat("Escenario Gotham -> I/K: Altura Y (%.2f) | O/L: Escala (%.2f) | U/P: Rotar (%.0f)",
                                gotham.pos.y, gotham.scale, gotham.yaw),
                     16, 40, 17, SKYBLUE);
            DrawText(TextFormat("Activo: %s (Escala: %.2f) | Golpes Batman: %d | Golpes Ladron: %d",
                                activo->nombre, activo->scale, batman.golpesDados, ladron.golpesDados),
                     16, 64, 17, GOLD);
        EndDrawing();
    }

    if (gotham.model.meshCount > 0) UnloadModel(gotham.model);
    if (batman.model.meshCount > 0) UnloadModel(batman.model);
    if (ladron.model.meshCount > 0) UnloadModel(ladron.model);
    CloseWindow();
    return 0;
}    
*/



#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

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
    Color *coloresOrig;   // Colores originales de cada material (para restaurar tras el flash)
    int numColores;
} Personaje3D;

typedef struct {
    Model model;
    Vector3 autoOffset;
    float autoScale;
    Vector3 pos;
    float yaw;
    float scale;
} Escenario3D;

static BoundingBox CalcularBoxTotal(Model model) {
    BoundingBox total = { 0 };
    if (model.meshCount <= 0 || model.meshes == NULL) return total;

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

static void PrepararColoresSinTextura(Model model, Color fallbackSinTextura) {
    if (model.materialCount <= 0 || model.materials == NULL) return;

    for (int i = 0; i < model.materialCount; i++) {
        MaterialMap *albedo = &model.materials[i].maps[MATERIAL_MAP_ALBEDO];

        // Si no hay textura y el color es blanco puro, asignamos el color alternativo.
        if (albedo->texture.id == 0) {
            if (albedo->color.r == 255 &&
                albedo->color.g == 255 &&
                albedo->color.b == 255 &&
                albedo->color.a == 255) {
                albedo->color = fallbackSinTextura;
            }
        }
    }
}

// Guarda los colores originales de los materiales (llamar DESPUES de PrepararColoresSinTextura).
static void GuardarColoresOriginales(Personaje3D *p) {
    p->coloresOrig = NULL;
    p->numColores = 0;
    if (p->model.materialCount <= 0 || p->model.materials == NULL) return;

    p->numColores = p->model.materialCount;
    p->coloresOrig = (Color *)malloc(sizeof(Color) * p->numColores);
    for (int i = 0; i < p->numColores; i++) {
        p->coloresOrig[i] = p->model.materials[i].maps[MATERIAL_MAP_ALBEDO].color;
    }
}

static void NormalizarPersonaje(Personaje3D *p, float alturaObjetivo) {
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

static void NormalizarEscenario(Escenario3D *e, float anchoObjetivo) {
    e->autoOffset = (Vector3){ 0.0f, 0.0f, 0.0f };
    e->autoScale = 1.0f;
    if (e->model.meshCount <= 0) return;

    BoundingBox box = CalcularBoxTotal(e->model);
    float anchoX = box.max.x - box.min.x;
    float anchoZ = box.max.z - box.min.z;
    float mayorHorizontal = (anchoX > anchoZ) ? anchoX : anchoZ;

    if (mayorHorizontal > 0.0001f) {
        e->autoScale = anchoObjetivo / mayorHorizontal;
    }

    Vector3 centro = {
        (box.min.x + box.max.x) * 0.5f,
        box.min.y,
        (box.min.z + box.max.z) * 0.5f
    };
    e->autoOffset = (Vector3){ -centro.x, -centro.y, -centro.z };

    printf("[ESCENARIO] Meshes: %d | Mats: %d | Box min:(%.2f, %.2f, %.2f) max:(%.2f, %.2f, %.2f) | autoScale: %.4f\n",
           e->model.meshCount, e->model.materialCount,
           box.min.x, box.min.y, box.min.z,
           box.max.x, box.max.y, box.max.z, e->autoScale);
}

static void ActualizarTransformEscenario(Escenario3D *e) {
    if (e->model.meshCount <= 0) return;
    float totalScale = e->autoScale * e->scale;

    // CORRECCION: el offset va en coordenadas originales del modelo (sin pre-escalar),
    // porque la matriz de escala ya lo escala una vez.
    Matrix mOffset = MatrixTranslate(e->autoOffset.x, e->autoOffset.y, e->autoOffset.z);
    Matrix mScale  = MatrixScale(totalScale, totalScale, totalScale);
    Matrix mRotY   = MatrixRotateY(e->yaw * DEG2RAD);
    Matrix mTrans  = MatrixTranslate(e->pos.x, e->pos.y, e->pos.z);

    e->model.transform = MatrixMultiply(
        MatrixMultiply(MatrixMultiply(mOffset, mScale), mRotY),
        mTrans
    );
}

static void ActualizarTransformPersonaje(Personaje3D *p) {
    if (p->model.meshCount <= 0) return;
    float totalScale = p->autoScale * p->scale;

    float bobY = 0.0f;
    float rollZ = 0.0f;
    float pitchX = 0.0f;
    float estocadaX = 0.0f;
    float estocadaZ = 0.0f;

    float radYaw = p->yaw * DEG2RAD;
    float fwdX = sinf(radYaw);
    float fwdZ = cosf(radYaw);

    if (p->estado == ESTADO_CAMINAR) {
        bobY = fabsf(sinf(p->tiempoPaso * 10.0f)) * 0.015f;
        rollZ = sinf(p->tiempoPaso * 10.0f) * 2.5f * DEG2RAD;
        pitchX = 5.0f * DEG2RAD;
    } else if (p->estado == ESTADO_GOLPEAR) {
        float t = p->tiempoGolpe / p->duracionGolpe;
        float curva = sinf(t * PI);
        estocadaX = fwdX * curva * 0.35f;
        estocadaZ = fwdZ * curva * 0.35f;
        pitchX = curva * 14.0f * DEG2RAD;
    }

    // CORRECCION: offset sin pre-escalar (ver comentario en el escenario).
    Matrix mOffset = MatrixTranslate(p->autoOffset.x, p->autoOffset.y, p->autoOffset.z);
    Matrix mScale  = MatrixScale(totalScale, totalScale, totalScale);
    Matrix mAnim   = MatrixMultiply(MatrixRotateX(pitchX), MatrixRotateZ(rollZ));
    Matrix mRotY   = MatrixRotateY(radYaw);
    Matrix mTrans  = MatrixTranslate(p->pos.x + estocadaX + p->retrocesoX,
                                     p->pos.y + bobY,
                                     p->pos.z + estocadaZ);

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
    float radYaw = p->yaw * DEG2RAD;
    float fwdX = sinf(radYaw);
    float fwdZ = cosf(radYaw);
    float alcance = 0.9f * p->scale;
    float distCentro = (0.5f + alcance * 0.5f) * p->scale;

    float cx = p->pos.x + p->retrocesoX + fwdX * distCentro;
    float cz = p->pos.z + fwdZ * distCentro;

    return (BoundingBox){
        (Vector3){ cx - alcance * 0.5f, p->pos.y + 0.5f * p->scale, cz - 0.4f },
        (Vector3){ cx + alcance * 0.5f, p->pos.y + 1.6f * p->scale, cz + 0.4f }
    };
}

// CORRECCION: ahora restaura los colores originales cuando termina el flash
// (antes el personaje se quedaba rojizo para siempre).
static void AplicarTintado(Personaje3D *p) {
    if (p->model.materialCount <= 0 || p->model.materials == NULL) return;
    if (p->coloresOrig == NULL) return;

    if (p->flashHit > 0.0f) {
        Color hitColor = (Color){ 255, 110, 110, 255 };
        for (int i = 0; i < p->model.materialCount; i++) {
            p->model.materials[i].maps[MATERIAL_MAP_ALBEDO].color = hitColor;
        }
    } else {
        for (int i = 0; i < p->model.materialCount && i < p->numColores; i++) {
            p->model.materials[i].maps[MATERIAL_MAP_ALBEDO].color = p->coloresOrig[i];
        }
    }
}

// Dibuja el escenario malla por malla. Las mallas marcadas en 'oculta' no se dibujan.
// En modo debug, la malla seleccionada se pinta de rojo (y se ve aunque este oculta).
static void DibujarEscenario(Escenario3D *e, const bool *oculta, int sel, bool debug) {
    Model m = e->model;
    if (m.meshes == NULL || m.materials == NULL || m.meshMaterial == NULL) return;

    for (int i = 0; i < m.meshCount; i++) {
        bool esSel = debug && (i == sel);
        if (oculta[i] && !esSel) continue;

        int mi = m.meshMaterial[i];
        if (mi < 0 || mi >= m.materialCount) continue;

        Material mat = m.materials[mi];
        // 'maps' es un puntero compartido: guardamos y restauramos el color.
        Color original = mat.maps[MATERIAL_MAP_ALBEDO].color;
        if (esSel) mat.maps[MATERIAL_MAP_ALBEDO].color = RED;

        DrawMesh(m.meshes[i], mat, m.transform);

        mat.maps[MATERIAL_MAP_ALBEDO].color = original;
    }
}

int main(void) {
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "Gotham by Night - Batman vs Ladron");
    SetTargetFPS(60);

    // 1. Cargar Escenario Gotham
    Escenario3D gotham = {
        .model = LoadModel("assets/Escenario/gotham_by_night.glb"),
        //.pos = { 0.0f, 0.0f, -2.0f },
        .pos = { 0.0f, -0.85f, -2.0f },   // en la declaración de gotham
        .yaw = 0.0f,
        .scale = 1.0f
    };

    if (gotham.model.meshCount <= 0 ||
        gotham.model.materialCount <= 0 ||
        gotham.model.materials == NULL) {

        printf("[ERROR] No se pudo cargar correctamente Gotham.\n");

    } else {
        printf("\n========== MATERIALES GOTHAM ==========\n");
        printf("Meshes: %d\n", gotham.model.meshCount);
        printf("Materiales: %d\n", gotham.model.materialCount);

        for (int i = 0; i < gotham.model.materialCount; i++) {
            MaterialMap albedo = gotham.model.materials[i].maps[MATERIAL_MAP_ALBEDO];
            printf("Material %d | Textura ID: %u | Color: R:%d G:%d B:%d A:%d | Dimensiones: %dx%d\n",
                   i, albedo.texture.id,
                   albedo.color.r, albedo.color.g, albedo.color.b, albedo.color.a,
                   albedo.texture.width, albedo.texture.height);
        }
        printf("=======================================\n\n");
    }

    NormalizarEscenario(&gotham, 28.0f);

    // Sistema para identificar y ocultar mallas (farolas, etc.)
    int totalMallas = (gotham.model.meshCount > 0) ? gotham.model.meshCount : 1;
    bool *meshOculta = (bool *)calloc(totalMallas, sizeof(bool));
    int meshSel = 0;
    bool debugMallas = false;

    // Cuando ya conozcas los indices de las farolas, ponlos aqui y se ocultan solos:
    static const int farolasFijas[] = { /* 12, 34, 56 */ -1 };
    for (int i = 0; i < (int)(sizeof(farolasFijas) / sizeof(farolasFijas[0])); i++) {
        int idx = farolasFijas[i];
        if (idx >= 0 && idx < gotham.model.meshCount) meshOculta[idx] = true;
    }

    // 2. Cargar Batman
    const char *batmanObj =
        "assets/personajes/batman/source/Xbox 360 - Batman_ Arkham Asylum - Heroes - Batman (Armored)/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured.obj";

    Personaje3D batman = {
        .nombre = "BATMAN",
        .model = LoadModel(batmanObj),
        //.pos = { -1.8f, 0.0f, 0.5f },
        .pos = { -1.8f, 0.3f, 0.5f },
        .yaw = 90.0f,
        .scale = 1.0f,
        .estado = ESTADO_IDLE,
        .duracionGolpe = 0.28f
    };
    PrepararColoresSinTextura(batman.model, (Color){ 170, 170, 170, 255 });
    GuardarColoresOriginales(&batman);
    NormalizarPersonaje(&batman, 2.0f);

    // 3. Cargar Ladron
    Personaje3D ladron = {
        .nombre = "LADRON",
        .model = LoadModel("assets/personajes/villano_generico/tower_tenant.glb"),
        .pos = { 1.8f, 0.0f, 0.5f },
        .yaw = -90.0f,
        .scale = 3.0f,
        .estado = ESTADO_IDLE,
        .duracionGolpe = 0.30f
    };
    PrepararColoresSinTextura(ladron.model, (Color){ 170, 170, 170, 255 });
    GuardarColoresOriginales(&ladron);
    NormalizarPersonaje(&ladron, 2.0f);

    printf("[RESUMEN] Gotham meshes: %d | Batman meshes: %d | Ladron meshes: %d\n",
           gotham.model.meshCount, batman.model.meshCount, ladron.model.meshCount);

    Camera3D camera = {
        .position = { 0.0f, 2.2f, 7.5f },
        .target = { 0.0f, 1.2f, 0.0f },
        .up = { 0.0f, 1.0f, 0.0f },
        .fovy = 45.0f,
        .projection = CAMERA_PERSPECTIVE
    };

    int seleccionado = 0; // 0 = Batman, 1 = Ladron
    bool mostrarGrid = false;
    bool mostrarBoxes = false;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (IsKeyPressed(KEY_TAB)) seleccionado = (seleccionado == 0) ? 1 : 0;
        if (IsKeyPressed(KEY_G)) mostrarGrid = !mostrarGrid;
        if (IsKeyPressed(KEY_H)) mostrarBoxes = !mostrarBoxes;

        Personaje3D *activo = (seleccionado == 0) ? &batman : &ladron;

        // --- Modo debug de mallas del escenario ---
        if (IsKeyPressed(KEY_F1)) debugMallas = !debugMallas;

        if (debugMallas && gotham.model.meshCount > 0) {
            int n = gotham.model.meshCount;
            if (IsKeyPressed(KEY_RIGHT_BRACKET)) meshSel = (meshSel + 1) % n;       // ]
            if (IsKeyPressed(KEY_LEFT_BRACKET))  meshSel = (meshSel - 1 + n) % n;   // [
            if (IsKeyPressed(KEY_X)) meshOculta[meshSel] = !meshOculta[meshSel];    // ocultar/mostrar

            if (IsKeyPressed(KEY_F2)) {                                             // imprimir lista final
                printf("\nMallas ocultas: ");
                for (int i = 0; i < n; i++) if (meshOculta[i]) printf("%d, ", i);
                printf("\n");
            }
        }

        // Ajustar altura (Y), escala y rotacion del escenario Gotham en vivo
        if (IsKeyDown(KEY_I)) gotham.pos.y += 2.0f * dt;
        if (IsKeyDown(KEY_K)) gotham.pos.y -= 2.0f * dt;
        if (IsKeyDown(KEY_O)) gotham.scale += 0.4f * dt;
        if (IsKeyDown(KEY_L)) {
            gotham.scale -= 0.4f * dt;
            if (gotham.scale < 0.05f) gotham.scale = 0.05f;
        }
        if (IsKeyDown(KEY_U)) gotham.yaw -= 45.0f * dt;
        if (IsKeyDown(KEY_P)) gotham.yaw += 45.0f * dt;

        // Escala y rotacion del personaje activo
        if (IsKeyDown(KEY_Q)) activo->yaw -= 120.0f * dt;
        if (IsKeyDown(KEY_E)) activo->yaw += 120.0f * dt;

        if (IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD)) activo->scale += 0.8f * dt;
        if (IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT)) {
            activo->scale -= 0.8f * dt;
            if (activo->scale < 0.1f) activo->scale = 0.1f;
        }

        // Golpear con J o SPACE
        if ((IsKeyPressed(KEY_J) || IsKeyPressed(KEY_SPACE)) && activo->estado != ESTADO_GOLPEAR) {
            activo->estado = ESTADO_GOLPEAR;
            activo->tiempoGolpe = 0.0f;
        }

        // Caminar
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

            if (activo->pos.x < -10.0f) activo->pos.x = -10.0f;
            if (activo->pos.x >  10.0f) activo->pos.x =  10.0f;
            if (activo->pos.z <  -3.5f) activo->pos.z =  -3.5f;
            if (activo->pos.z >   3.5f) activo->pos.z =   3.5f;

            if (seMovio) {
                activo->estado = ESTADO_CAMINAR;
                activo->tiempoPaso += dt;
            } else {
                activo->estado = ESTADO_IDLE;
                activo->tiempoPaso = 0.0f;
            }
        }

        // Logica de combate
        Personaje3D *personajes[2] = { &batman, &ladron };
        for (int i = 0; i < 2; i++) {
            Personaje3D *atacante = personajes[i];
            Personaje3D *defensor = personajes[1 - i];

            if (atacante->flashHit > 0.0f) {
                atacante->flashHit -= dt;
                if (atacante->flashHit < 0.0f) atacante->flashHit = 0.0f;
            }

            atacante->retrocesoX = Lerp(atacante->retrocesoX, 0.0f, 10.0f * dt);

            if (atacante->estado == ESTADO_GOLPEAR) {
                float prevT = atacante->tiempoGolpe / atacante->duracionGolpe;
                atacante->tiempoGolpe += dt;
                float currT = atacante->tiempoGolpe / atacante->duracionGolpe;

                if (prevT < 0.55f && currT >= 0.55f) {
                    if (CheckCollisionBoxes(ObtenerHitboxGolpe(atacante), ObtenerHurtbox(defensor))) {
                        float dirX = sinf(atacante->yaw * DEG2RAD);
                        defensor->retrocesoX += dirX * 0.45f;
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

        // Camara sigue suavemente al personaje activo en X
        camera.target.x = Lerp(camera.target.x, activo->pos.x, 5.0f * dt);
        camera.position.x = camera.target.x;

        if (IsKeyPressed(KEY_R)) {
            //gotham.pos = (Vector3){ 0.0f, 0.0f, -2.0f };
            //gotham.pos = (Vector3){ 0.0f, -0.85f, -2.0f };
            gotham.pos = (Vector3){ 0.0f, -1.0f, -2.0f }; 
            gotham.yaw = 0.0f;
            gotham.scale = 1.0f;

            batman.pos = (Vector3){ -1.8f, 0.0f, 0.5f };
            batman.yaw = 90.0f;
            batman.scale = 1.0f;
            batman.retrocesoX = 0.0f;

            ladron.pos = (Vector3){ 1.8f, 0.0f, 0.5f };
            ladron.yaw = -90.0f;
            ladron.scale = 3.0f;
            ladron.retrocesoX = 0.0f;
        }

        AplicarTintado(&batman);
        AplicarTintado(&ladron);
        ActualizarTransformEscenario(&gotham);
        ActualizarTransformPersonaje(&batman);
        ActualizarTransformPersonaje(&ladron);

        BeginDrawing();
            ClearBackground((Color){ 10, 12, 20, 255 });

            BeginMode3D(camera);
                if (gotham.model.meshCount > 0) {
                    DibujarEscenario(&gotham, meshOculta, meshSel, debugMallas);
                }
                if (mostrarGrid) DrawGrid(24, 1.0f);

                if (batman.model.meshCount > 0) {
                    DrawModel(batman.model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }
                if (ladron.model.meshCount > 0) {
                    DrawModel(ladron.model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }

                if (mostrarBoxes) {
                    DrawBoundingBox(ObtenerHurtbox(&batman), SKYBLUE);
                    DrawBoundingBox(ObtenerHurtbox(&ladron), ORANGE);
                    if (activo->estado == ESTADO_GOLPEAR) {
                        DrawBoundingBox(ObtenerHitboxGolpe(activo), RED);
                    }
                }
            EndMode3D();

            DrawText("TAB: Personaje | WASD: Caminar | J/Espacio: Golpear | Q/E: Rotar | +/-: Escala PJ | G: Grid | H: Hitbox | F1: Debug mallas",
                     16, 16, 17, RAYWHITE);
            DrawText(TextFormat("Escenario Gotham -> I/K: Altura Y (%.2f) | O/L: Escala (%.2f) | U/P: Rotar (%.0f)",
                                gotham.pos.y, gotham.scale, gotham.yaw),
                     16, 40, 17, SKYBLUE);
            DrawText(TextFormat("Activo: %s (Escala: %.2f) | Golpes Batman: %d | Golpes Ladron: %d",
                                activo->nombre, activo->scale, batman.golpesDados, ladron.golpesDados),
                     16, 64, 17, GOLD);

            if (debugMallas && gotham.model.meshCount > 0) {
                BoundingBox b = GetMeshBoundingBox(gotham.model.meshes[meshSel]);
                DrawText(TextFormat("DEBUG malla %d/%d | tam: %.1f x %.1f x %.1f | oculta: %s | [ ] cambiar | X ocultar | F2 imprimir",
                                    meshSel, gotham.model.meshCount,
                                    b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z,
                                    meshOculta[meshSel] ? "SI" : "NO"),
                         16, 88, 17, RED);
            }
        EndDrawing();
    }

    free(meshOculta);
    free(batman.coloresOrig);
    free(ladron.coloresOrig);
    if (gotham.model.meshCount > 0) UnloadModel(gotham.model);
    if (batman.model.meshCount > 0) UnloadModel(batman.model);
    if (ladron.model.meshCount > 0) UnloadModel(ladron.model);
    CloseWindow();
    return 0;
}
