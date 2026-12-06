#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum {ESTADO_MENU = 0,ESTADO_JUEGO} EstadoJuego;

typedef enum {ESTADO_IDLE = 0,ESTADO_CAMINAR,ESTADO_GOLPEAR} EstadoCombate;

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
    Color *coloresOrig;
    int numColores;
}Personaje3D;

typedef struct {
    Model model;
    Vector3 autoOffset;
    float autoScale;
    Vector3 pos;
    float yaw;
    float scale;
}Escenario3D;

static BoundingBox CalcularBoxTotal(Model model) {
    BoundingBox total = {0};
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

static void GuardarColoresOriginales(Personaje3D *p) {
    p->coloresOrig = NULL;
    p->numColores = 0;
    if (p->model.materialCount <= 0 || p->model.materials == NULL) return;

    p->numColores = p->model.materialCount;
    p->coloresOrig = (Color *)malloc(sizeof(Color) * (size_t)p->numColores);
    if (p->coloresOrig == NULL) {
        p->numColores = 0;
        return;
    }
    for (int i = 0; i < p->numColores; i++) {
        p->coloresOrig[i] = p->model.materials[i].maps[MATERIAL_MAP_ALBEDO].color;
    }
}

static void LiberarColoresOriginales(Personaje3D *p) {
    if (p->coloresOrig != NULL) {
        free(p->coloresOrig);
        p->coloresOrig = NULL;
        p->numColores = 0;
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

static void AplicarTintado(Personaje3D *p) {
    if (p->model.materialCount <= 0 || p->model.materials == NULL || p->coloresOrig == NULL) return;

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

static void DibujarEscenario(Escenario3D *e, const bool *oculta, int sel, bool debug) {
    Model m = e->model;
    if (m.meshCount <= 0 || m.meshes == NULL || m.materials == NULL || m.meshMaterial == NULL) return;

    for (int i = 0; i < m.meshCount; i++) {
        bool esSel = debug && (i == sel);
        if (oculta != NULL && oculta[i] && !esSel) continue;

        int mi = m.meshMaterial[i];
        if (mi < 0 || mi >= m.materialCount) continue;

        Material mat = m.materials[mi];
        if (mat.maps == NULL) continue;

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
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    // Cargar imagen de fondo del menu
    /*
    const char *menuBgPath = "assets/Escenario/menu_background.jpeg";
    Texture2D menuBg = LoadTexture(menuBgPath);
    if (menuBg.id == 0) {
        printf("[WARN] No se pudo cargar '%s'. Usando fondo de respaldo.\n", menuBgPath);
    }
    */

// ==========================================
// CARGAR FONDO DEL MENU
// ==========================================

const char *menuBgPath =
    "/home/hp/Documentos/PlatformIO/Projects/BATMAN/raylib/assets/Escenario/menu_background.png";

Texture2D menuBg = { 0 };

printf("\n========== CARGA DEL MENU ==========\n");

printf("Directorio actual: %s\n", GetWorkingDirectory());

if (FileExists(menuBgPath)) {

    printf("[OK] Archivo encontrado.\n");

    menuBg = LoadTexture(menuBgPath);

    if (menuBg.id != 0) {

        printf("[OK] Textura cargada correctamente.\n");
        printf("ID: %u\n", menuBg.id);
        printf("Ancho: %d\n", menuBg.width);
        printf("Alto: %d\n", menuBg.height);

    } else {

        printf("[ERROR] Raylib encontro el archivo, pero no pudo crear la textura.\n");
    }

} else {

    printf("[ERROR] No se encontro el archivo:\n%s\n", menuBgPath);
}

printf("====================================\n\n");

    EstadoJuego estadoActual = ESTADO_MENU;
    int opcionSeleccionada = 0; // 0: Iniciar juego, 1: Salir
    bool salirJuego = false;

    // 1. Cargar Escenario Gotham (alineado en Y=0.0f con los personajes)
    Escenario3D gotham = {
        .model = LoadModel("assets/Escenario/gotham_by_night.glb"),
        //.pos = { 0.0f, 0.0f, -2.5f },
        .pos = { 0.0f, -0.85f, -2.0f },
        .yaw = 0.0f,
        .scale = 1.0f
    };

    if (gotham.model.meshCount <= 0 || gotham.model.materialCount <= 0 || gotham.model.materials == NULL) {
        printf("[ERROR] No se pudo cargar correctamente Gotham.\n");
    } else {
        PrepararColoresSinTextura(gotham.model, (Color){ 42, 48, 66, 255 });
        printf("\n========== MATERIALES GOTHAM ==========\n");
        printf("Meshes: %d | Materiales: %d\n", gotham.model.meshCount, gotham.model.materialCount);
        for (int i = 0; i < gotham.model.materialCount; i++) {
            MaterialMap albedo = gotham.model.materials[i].maps[MATERIAL_MAP_ALBEDO];
            printf("Material %d | TexID: %u | Color: (%d,%d,%d,%d) | %dx%d\n",
                   i, albedo.texture.id,
                   albedo.color.r, albedo.color.g, albedo.color.b, albedo.color.a,
                   albedo.texture.width, albedo.texture.height);
        }
        printf("=======================================\n\n");
    }
    NormalizarEscenario(&gotham, 28.0f);

    int totalMallas = (gotham.model.meshCount > 0) ? gotham.model.meshCount : 1;
    bool *meshOculta = (bool *)calloc((size_t)totalMallas, sizeof(bool));
    int meshSel = 0;
    bool debugMallas = false;

    // 2. Cargar Batman en Y = 0.0f
    const char *batmanObj =
        "assets/personajes/batman/source/Xbox 360 - Batman_ Arkham Asylum - Heroes - Batman (Armored)/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured.obj";

    Personaje3D batman = {
        .nombre = "BATMAN",
        .model = LoadModel(batmanObj),
        //.pos = { -1.8f, 0.0f, 0.5f },
        .pos = { -1.8f, 0.30f, 0.5f },
        .yaw = 90.0f,
        .scale = 1.0f,
        .estado = ESTADO_IDLE,
        .duracionGolpe = 0.28f
    };
    PrepararColoresSinTextura(batman.model, (Color){ 170, 170, 170, 255 });
    GuardarColoresOriginales(&batman);
    NormalizarPersonaje(&batman, 2.0f);

    // 3. Cargar Ladron en Y = 0.0f
    Personaje3D ladron = {
        .nombre = "LADRON",
        .model = LoadModel("assets/personajes/villano_generico/tower_tenant.glb"),
        .pos = { 1.8f, 0.45f, 0.5f },
        .yaw = -90.0f,
        .scale = 2.0f,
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
        .target = { 0.0f, 1.1f, 0.0f },
        .up = { 0.0f, 1.0f, 0.0f },
        .fovy = 45.0f,
        .projection = CAMERA_PERSPECTIVE
    };

    int seleccionado = 0; // 0 = Batman, 1 = Ladron
    bool mostrarGrid = true;
    bool mostrarBoxes = false;

    while (!WindowShouldClose() && !salirJuego) {
        float dt = GetFrameTime();

        if (estadoActual == ESTADO_MENU) {
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) opcionSeleccionada = 0;
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) opcionSeleccionada = 1;

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
                if (opcionSeleccionada == 0) {
                    estadoActual = ESTADO_JUEGO;
                } else {
                    salirJuego = true;
                }
            }
        } else if (estadoActual == ESTADO_JUEGO) {
            //if (IsKeyPressed(KEY_ESCAPE)) {
            //    estadoActual = ESTADO_MENU;
            //}
            // Regresar al menu sin cerrar la ventana
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
                estadoActual = ESTADO_MENU;
            }
            
            if (IsKeyPressed(KEY_TAB)) seleccionado = (seleccionado == 0) ? 1 : 0;
            if (IsKeyPressed(KEY_G)) mostrarGrid = !mostrarGrid;
            if (IsKeyPressed(KEY_H)) mostrarBoxes = !mostrarBoxes;
            if (IsKeyPressed(KEY_F1)) debugMallas = !debugMallas;

            Personaje3D *activo = (seleccionado == 0) ? &batman : &ladron;

            if (debugMallas && gotham.model.meshCount > 0 && meshOculta != NULL) {
                int n = gotham.model.meshCount;
                if (IsKeyPressed(KEY_RIGHT_BRACKET)) meshSel = (meshSel + 1) % n;
                if (IsKeyPressed(KEY_LEFT_BRACKET))  meshSel = (meshSel - 1 + n) % n;
                if (IsKeyPressed(KEY_X)) meshOculta[meshSel] = !meshOculta[meshSel];
                if (IsKeyPressed(KEY_F2)) {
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

            // Combate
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

            camera.target.x = Lerp(camera.target.x, activo->pos.x, 5.0f * dt);
            camera.position.x = camera.target.x;

            if (IsKeyPressed(KEY_R)) {
                gotham.pos = (Vector3){ 0.0f, 0.0f, -2.5f };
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
        }

        BeginDrawing();
            ClearBackground((Color){ 10, 12, 20, 255 });
            if (estadoActual == ESTADO_MENU) {

                // Fondo del menu
                if (menuBg.id != 0) {

                    DrawTexturePro(
                        menuBg,
                        (Rectangle){ 0, 0, (float)menuBg.width, (float)menuBg.height },
                        (Rectangle){ 0, 0, (float)screenWidth, (float)screenHeight },
                        (Vector2){ 0, 0 },
                        0.0f,
                        WHITE
                    );

                } else {

                    DrawRectangleGradientV(
                        0, 0,
                        screenWidth, screenHeight,
                        DARKBLUE,
                        BLACK
                    );

                    DrawText(
                        "ERROR: NO SE PUDO CARGAR EL FONDO",
                        20, 20, 20, RED
                    );
                }

     

                DrawRectangle(screenWidth / 2 - 170, screenHeight / 2 + 80, 340, 140, (Color){ 10, 12, 18, 210 });
                DrawRectangleLines(screenWidth / 2 - 170, screenHeight / 2 + 80, 340, 140, GOLD);

                Color cJugar = (opcionSeleccionada == 0) ? GOLD : LIGHTGRAY;
                Color cSalir = (opcionSeleccionada == 1) ? GOLD : LIGHTGRAY;

                const char *txtJugar = "INICIAR JUEGO";
                const char *txtSalir = "SALIR";
                DrawText(txtJugar, screenWidth / 2 - MeasureText(txtJugar, 24) / 2, screenHeight / 2 + 105, 24, cJugar);
                DrawText(txtSalir, screenWidth / 2 - MeasureText(txtSalir, 24) / 2, screenHeight / 2 + 155, 24, cSalir);

                if (opcionSeleccionada == 0) {
                    DrawText(">", screenWidth / 2 - MeasureText(txtJugar, 24) / 2 - 24, screenHeight / 2 + 105, 24, GOLD);
                } else {
                    DrawText(">", screenWidth / 2 - MeasureText(txtSalir, 24) / 2 - 24, screenHeight / 2 + 155, 24, GOLD);
                }

                const char *hint = "W / S / FLECHAS: Seleccionar   |   ENTER: Aceptar";
                DrawText(hint, screenWidth / 2 - MeasureText(hint, 16) / 2, screenHeight - 45, 16, RAYWHITE);
            } else {
                BeginMode3D(camera);
                    DibujarEscenario(&gotham, meshOculta, meshSel, debugMallas);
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
                        Personaje3D *act = (seleccionado == 0) ? &batman : &ladron;
                        if (act->estado == ESTADO_GOLPEAR) {
                            DrawBoundingBox(ObtenerHitboxGolpe(act), RED);
                        }
                    }
                EndMode3D();

                Personaje3D *activo = (seleccionado == 0) ? &batman : &ladron;
                DrawText("TAB: Personaje | WASD: Caminar | J/Espacio: Golpear | Q/E: Rotar | +/-: Escala PJ | ESC: Menu",
                         16, 16, 17, RAYWHITE);
                DrawText(TextFormat("Gotham -> I/K: Y (%.2f) | O/L: Escala (%.2f) | U/P: Rot (%.0f) | G: Grid | H: Boxes",
                                    gotham.pos.y, gotham.scale, gotham.yaw),
                         16, 40, 17, SKYBLUE);
                DrawText(TextFormat("Activo: %s (Escala: %.2f) | Golpes Batman: %d | Golpes Ladron: %d",
                                    activo->nombre, activo->scale, batman.golpesDados, ladron.golpesDados),
                         16, 64, 17, GOLD);
            }
        EndDrawing();
    }

    if (menuBg.id != 0) UnloadTexture(menuBg);
    if (meshOculta != NULL) free(meshOculta);
    LiberarColoresOriginales(&batman);
    LiberarColoresOriginales(&ladron);
    if (gotham.model.meshCount > 0) UnloadModel(gotham.model);
    if (batman.model.meshCount > 0) UnloadModel(batman.model);
    if (ladron.model.meshCount > 0) UnloadModel(ladron.model);
    CloseWindow();
    return 0;
}