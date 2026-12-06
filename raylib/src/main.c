#include "raylib.h"
#include "menu_inicio.h"
#include "cinematica.h"
#include <stdbool.h>

/*
EJECUCION
gcc src/main.c -Iinclude -I/usr/local/include -L/usr/local/lib -o build/batman_cine -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 && ./build/batman_cine
*/


typedef enum {
    PANTALLA_MENU = 0,
    PANTALLA_CINEMATICA = 1
} PantallaJuego;

int main(int argc, char *argv[]){
    const int ancho_ventana = 1280;
    const int alto_ventana = 720;

    InitWindow(ancho_ventana, alto_ventana, "Batman - Ciudad Gotica");
    SetExitKey(KEY_NULL); // Evita que ESC cierre la ventana al instante
    SetTargetFPS(60);

    MenuInicio menu = crear_menu_inicio("assets/Escenario/menu_background.png");
    Cinematica cinematica = crear_cinematica();

    PantallaJuego pantalla = PANTALLA_MENU;
    bool salir = false;

    while (!WindowShouldClose() && !salir) {
        float dt = GetFrameTime();

        if (pantalla == PANTALLA_MENU) {
            bool iniciar_cine = false;
            actualizar_menu_inicio(&menu, &iniciar_cine, &salir);

            if (iniciar_cine) {
                reiniciar_cinematica(&cinematica);
                pantalla = PANTALLA_CINEMATICA;
            }
        } else if (pantalla == PANTALLA_CINEMATICA) {
            bool volver_menu = false;
            actualizar_cinematica(&cinematica, dt, &volver_menu);

            if (volver_menu) {
                pantalla = PANTALLA_MENU;
            }
        }

        BeginDrawing();
            if (pantalla == PANTALLA_MENU) {
                dibujar_menu_inicio(&menu, ancho_ventana, alto_ventana);
            } else if (pantalla == PANTALLA_CINEMATICA) {
                dibujar_cinematica(&cinematica, ancho_ventana, alto_ventana);
            }
        EndDrawing();
    }

    destruir_cinematica(&cinematica);
    destruir_menu_inicio(&menu);
    CloseWindow();
    return 0;
}
