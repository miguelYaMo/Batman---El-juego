#include "raylib.h"
#include "raymath.h"
#include <stdio.h>

int main(void) {
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "Prueba Ladron GLB - raylib");
    SetTargetFPS(60);

const char *glbPath = "assets/personajes/villano_generico/tower_tenant.glb";

    Model ladron = LoadModel(glbPath);
    printf("[DEBUG] Meshes: %d | Materials: %d\n", ladron.meshCount, ladron.materialCount);

    for (int i = 0; i < ladron.materialCount; i++) {
        ladron.materials[i].maps[MATERIAL_MAP_ALBEDO].color = WHITE;
    }

    // Calcular bounding box total para centrar y normalizar altura (~2 unidades)
    Vector3 autoOffset = { 0.0f, 0.0f, 0.0f };
    float autoScale = 1.0f;
    BoundingBox box = { 0 };
    bool tieneBox = false;

    if (ladron.meshCount > 0) {
        box = GetMeshBoundingBox(ladron.meshes[0]);
        for (int m = 1; m < ladron.meshCount; m++) {
            BoundingBox b = GetMeshBoundingBox(ladron.meshes[m]);
            if (b.min.x < box.min.x) box.min.x = b.min.x;
            if (b.min.y < box.min.y) box.min.y = b.min.y;
            if (b.min.z < box.min.z) box.min.z = b.min.z;
            if (b.max.x > box.max.x) box.max.x = b.max.x;
            if (b.max.y > box.max.y) box.max.y = b.max.y;
            if (b.max.z > box.max.z) box.max.z = b.max.z;
        }
        tieneBox = true;

        float alto = box.max.y - box.min.y;
        if (alto > 0.0001f) {
            autoScale = 2.0f / alto;
        }

        Vector3 centro = {
            (box.min.x + box.max.x) * 0.5f,
            box.min.y,
            (box.min.z + box.max.z) * 0.5f
        };
        autoOffset = (Vector3){ -centro.x, -centro.y, -centro.z };

        printf("[DEBUG] Box min: (%.3f, %.3f, %.3f) max: (%.3f, %.3f, %.3f) | autoScale: %.4f\n",
               box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z, autoScale);
    }

    Camera3D camera = { 0 };
    camera.position   = (Vector3){ 0.0f, 2.2f, 5.0f };
    camera.target     = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.up         = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy       = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    Vector3 pos = { 0.0f, 0.0f, 0.0f };
    float yaw = 0.0f;
    float scale = 1.0f;
    bool mostrarWireframe = false;
    bool mostrarBox = false;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) pos.x += 2.5f * dt;
        if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) pos.x -= 2.5f * dt;
        if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) pos.z -= 2.5f * dt;
        if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) pos.z += 2.5f * dt;

        if (IsKeyDown(KEY_Q)) yaw -= 90.0f * dt;
        if (IsKeyDown(KEY_E)) yaw += 90.0f * dt;

        if (IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD)) scale += 0.5f * dt;
        if (IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT)) {
            scale -= 0.5f * dt;
            if (scale < 0.05f) scale = 0.05f;
        }

        if (IsKeyPressed(KEY_F)) mostrarWireframe = !mostrarWireframe;
        if (IsKeyPressed(KEY_B)) mostrarBox = !mostrarBox;

        if (IsKeyPressed(KEY_R)) {
            pos = (Vector3){ 0.0f, 0.0f, 0.0f };
            yaw = 0.0f;
            scale = 1.0f;
        }

        float totalScale = autoScale * scale;
        Vector3 offsetEscalado = Vector3Scale(autoOffset, totalScale);

        Matrix mOffset = MatrixTranslate(offsetEscalado.x, offsetEscalado.y, offsetEscalado.z);
        Matrix mScale  = MatrixScale(totalScale, totalScale, totalScale);
        Matrix mRotY   = MatrixRotateY(yaw * DEG2RAD);
        Matrix mTrans  = MatrixTranslate(pos.x, pos.y, pos.z);

        ladron.transform = MatrixMultiply(
            MatrixMultiply(MatrixMultiply(mOffset, mScale), mRotY),
            mTrans
        );

        BeginDrawing();
            ClearBackground((Color){ 24, 24, 30, 255 });

            BeginMode3D(camera);
                DrawGrid(16, 1.0f);

                if (mostrarWireframe) {
                    DrawModelWires(ladron, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, LIME);
                } else {
                    DrawModel(ladron, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }

                if (mostrarBox && tieneBox) {
                    BoundingBox worldBox = {
                        Vector3Add(pos, (Vector3){
                            -(box.max.x - box.min.x) * 0.5f * totalScale,
                            0.0f,
                            -(box.max.z - box.min.z) * 0.5f * totalScale
                        }),
                        Vector3Add(pos, (Vector3){
                            (box.max.x - box.min.x) * 0.5f * totalScale,
                            (box.max.y - box.min.y) * totalScale,
                            (box.max.z - box.min.z) * 0.5f * totalScale
                        })
                    };
                    DrawBoundingBox(worldBox, YELLOW);
                }
            EndMode3D();

            DrawText("WASD/Flechas: Mover | Q/E: Rotar | +/-: Escala | F: Wireframe | B: Box | R: Reset",
                     16, 16, 18, RAYWHITE);
            DrawText(TextFormat("Escala: %.2f (auto %.2f) | Pos: (%.1f, %.1f, %.1f) | Meshes: %d | Mats: %d",
                                scale, autoScale, pos.x, pos.y, pos.z, ladron.meshCount, ladron.materialCount),
                     16, 42, 18, LIGHTGRAY);
        EndDrawing();
    }

    UnloadModel(ladron);
    CloseWindow();
    return 0;
}