#ifndef MENU_INICIO_H
#define MENU_INICIO_H

#include "raylib.h"
#include <stdbool.h>
#include <stdio.h>

typedef struct {
    Texture2D fondo;
    bool fondo_cargado;
    int opcion_actual; // 0 = Iniciar cinematica, 1 = Salir
} MenuInicio;

static inline MenuInicio crear_menu_inicio(const char *ruta_imagen) {
    MenuInicio menu = { 0 };
    Image img = LoadImage(ruta_imagen);

    if (img.data != NULL){
        menu.fondo = LoadTextureFromImage(img);
        UnloadImage(img);
        menu.fondo_cargado = (menu.fondo.id != 0);
        printf("Imagen cargada: %s (%dx%d)\n", ruta_imagen, menu.fondo.width, menu.fondo.height);
    } else {
        printf("No se pudo cargar imagen: %s\n", ruta_imagen);
    }

    return menu;
}
static inline void destruir_menu_inicio(MenuInicio *menu) {
    if (menu->fondo_cargado) {
        UnloadTexture(menu->fondo);
        menu->fondo_cargado = false;
    }
}

static inline void actualizar_menu_inicio(MenuInicio *menu, bool *iniciar_cinematica, bool *salir_programa) {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) 
        menu->opcion_actual = 0;
    
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) 
        menu->opcion_actual = 1;
    
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        if (menu->opcion_actual == 0) {
            *iniciar_cinematica = true;
        } else {
            *salir_programa = true;
        }
    }
}
static inline void dibujar_menu_inicio(const MenuInicio *menu, int ancho, int alto) {
    ClearBackground((Color){ 8, 10, 18, 255 });

    if (menu->fondo_cargado)
        DrawTexturePro(menu->fondo,(Rectangle){0.0f, 0.0f, (float)menu->fondo.width, (float)menu->fondo.height },
                       (Rectangle){ 0.0f, 0.0f, (float)ancho, (float)alto }, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE );
    else 
        DrawRectangleGradientV(0, 0, ancho, alto,(Color){ 10, 12, 22, 255 }, (Color){ 28, 34, 52, 255 });

    DrawRectangle(0, 0, ancho, alto, (Color){ 5, 8, 16, 110 });

    int caja_x = ancho / 2 - 190;
    int caja_y = alto / 2 + 80;
    DrawRectangle(caja_x, caja_y, 380, 135, (Color){ 10, 12, 20, 220 });
    DrawRectangleLines(caja_x, caja_y, 380, 135, GOLD);

    const char *op1 = "JUGAR";
    const char *op2 = "SALIR";

    Color c1 = (menu->opcion_actual == 0) ? GOLD : LIGHTGRAY;
    Color c2 = (menu->opcion_actual == 1) ? GOLD : LIGHTGRAY;

    DrawText(op1, ancho / 2 - MeasureText(op1, 22) / 2, caja_y + 25, 22, c1);
    DrawText(op2, ancho / 2 - MeasureText(op2, 22) / 2, caja_y + 75, 22, c2);

    if (menu->opcion_actual == 0) 
        DrawText(">", ancho / 2 - MeasureText(op1, 22) / 2 - 24, caja_y + 25, 22, GOLD);
    else 
        DrawText(">", ancho / 2 - MeasureText(op2, 22) / 2 - 24, caja_y + 75, 22, GOLD);


    const char *ayuda = "W / S o Flechas: Mover   |   ENTER: Elegir";
    DrawText(ayuda, ancho / 2 - MeasureText(ayuda, 16) / 2, alto - 35, 16, RAYWHITE);
}

#endif