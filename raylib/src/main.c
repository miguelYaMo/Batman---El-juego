#include "raylib.h"
#include "menu_inicio.h"
#include "cinematica.h"
#include "niveles.h"
#include "nivel_a.h"   // Nivel A : ladrones + A*   (antes nivel_1.h, tipo NivelA)
#include "nivel_2.h"   // Nivel 2 : Guason          (sin tocar, su tipo se llama Nivel1)
#include <stdbool.h>

/*
EJECUCION
gcc src/main.c -Iinclude -I/usr/local/include -L/usr/local/lib -o build/batman_cine -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 && ./build/batman_cine
*/

typedef enum {
    PANTALLA_MENU = 0,
    PANTALLA_CINEMATICA,
    PANTALLA_NIVEL_A,
    PANTALLA_NIVEL_2,
    PANTALLA_DERROTA,
    PANTALLA_VICTORIA,
    PANTALLA_PAUSA
} PantallaJuego;

// nivel_a = NivelA (ladrones) | nivel_2 = Nivel1 (Guason, nombre interno de nivel_2.h)
static void iniciar_nivel(PantallaJuego nivel, NivelA *a, Nivel1 *g, bool con_intro) {
    if (nivel == PANTALLA_NIVEL_A) {
        nivelA_iniciar(a);
        if (!con_intro) a->intro = false;
    } else if (nivel == PANTALLA_NIVEL_2) {
        nivel1_iniciar(g);
        if (!con_intro) g->intro = false;
    }
}

static void dibujar_nivel(PantallaJuego nivel, NivelA *a, Nivel1 *g, int ancho, int alto) {
    if (nivel == PANTALLA_NIVEL_A)
        nivelA_dibujar(a, ancho, alto);
    else if (nivel == PANTALLA_NIVEL_2)
        nivel1_dibujar(g, ancho, alto);
}

static ResultadoNivel actualizar_nivel(PantallaJuego nivel, NivelA *a, Nivel1 *g, float dt) {
    if (nivel == PANTALLA_NIVEL_A) return nivelA_actualizar(a, dt);
    return nivel1_actualizar(g, dt);
}

int main(int argc, char *argv[]){
    const int ancho_ventana = 1280;
    const int alto_ventana = 620;

    InitWindow(ancho_ventana, alto_ventana, "Batman - Ciudad Gotica");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    MenuInicio menu = crear_menu_inicio("assets/Escenario/menu_background.png");
    Cinematica cinematica = crear_cinematica();
    // El nivel 2 crea la Entrada (teclado / control ESP32 / vision) y el nivel A la reutiliza,
    // asi el puerto del control y la camara solo se abren una vez y la fuente elegida se mantiene entre niveles
    Nivel1 nivel_2 = nivel1_crear(&cinematica.ciudad_gotica);               // Nivel 2: Guason
    NivelA nivel_a = nivelA_crear(&cinematica.ciudad_gotica, &nivel_2.entrada);   // Nivel A: ladrones + A*

    PantallaDerrota derrota = { 0 };
    PantallaVictoria victoria = { 0 };
    PantallaPausa pausa = { 0 };

    PantallaJuego pantalla_nivel = PANTALLA_NIVEL_A;   // nivel activo (para reintentar / pausa)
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
            // Atajos: 1 = Nivel A, 2 = Nivel 2
            if (IsKeyPressed(KEY_ONE)) {
                pantalla_nivel = PANTALLA_NIVEL_A;
                iniciar_nivel(pantalla_nivel, &nivel_a, &nivel_2, true);
                pantalla = pantalla_nivel;
            } else if (IsKeyPressed(KEY_TWO)) {
                pantalla_nivel = PANTALLA_NIVEL_2;
                iniciar_nivel(pantalla_nivel, &nivel_a, &nivel_2, true);
                pantalla = pantalla_nivel;
            }
        }
        else if (pantalla == PANTALLA_CINEMATICA) {
            bool volver_menu = false;
            actualizar_cinematica(&cinematica, dt, &volver_menu);

            if (volver_menu)
                pantalla = PANTALLA_MENU;
            else if (cinematica.terminada || IsKeyPressed(KEY_N)) {   // la cinematica lleva al Nivel A
                pantalla_nivel = PANTALLA_NIVEL_A;
                iniciar_nivel(pantalla_nivel, &nivel_a, &nivel_2, true);
                pantalla = pantalla_nivel;
            }
        }
        else if (pantalla == PANTALLA_NIVEL_A || pantalla == PANTALLA_NIVEL_2) {
            pantalla_nivel = pantalla;
            ResultadoNivel r = actualizar_nivel(pantalla_nivel, &nivel_a, &nivel_2, dt);

            if (r == NIVEL_PERDIDO) {
                derrota_iniciar(&derrota);
                pantalla = PANTALLA_DERROTA;
            }
            else if (r == NIVEL_GANADO) {
                victoria_iniciar(&victoria);
                pantalla = PANTALLA_VICTORIA;
            }
            else if (r == NIVEL_SALIR)
                pantalla = PANTALLA_MENU;
            else if (r == NIVEL_PAUSA) {
                pausa_iniciar(&pausa);
                pantalla = PANTALLA_PAUSA;
            }
        }
        else if (pantalla == PANTALLA_DERROTA) {
            OpcionDerrota op = derrota_actualizar(&derrota);

            if (op == DERROTA_REINTENTAR) {
                iniciar_nivel(pantalla_nivel, &nivel_a, &nivel_2, false);
                pantalla = pantalla_nivel;
            }
            else if (op == DERROTA_MENU)
                pantalla = PANTALLA_MENU;
        }
        else if (pantalla == PANTALLA_VICTORIA) {
            OpcionVictoria op = victoria_actualizar(&victoria);

            if (op == VICTORIA_REJUGAR) {
                iniciar_nivel(pantalla_nivel, &nivel_a, &nivel_2, false);
                pantalla = pantalla_nivel;
            }
            else if (op == VICTORIA_MENU)
                pantalla = PANTALLA_MENU;
            else if (pantalla_nivel == PANTALLA_NIVEL_A && IsKeyPressed(KEY_N)) {   // A -> 2
                pantalla_nivel = PANTALLA_NIVEL_2;
                iniciar_nivel(pantalla_nivel, &nivel_a, &nivel_2, true);
                pantalla = pantalla_nivel;
            }
        }
        else if (pantalla == PANTALLA_PAUSA) {
            OpcionPausa op = pausa_actualizar(&pausa);

            if (op == PAUSA_CONTINUAR)
                pantalla = pantalla_nivel;
            else if (op == PAUSA_REINTENTAR) {
                iniciar_nivel(pantalla_nivel, &nivel_a, &nivel_2, false);
                pantalla = pantalla_nivel;
            }
            else if (op == PAUSA_MENU)
                pantalla = PANTALLA_MENU;
        }

        BeginDrawing();
            if (pantalla == PANTALLA_MENU)
                dibujar_menu_inicio(&menu, ancho_ventana, alto_ventana);
            else if (pantalla == PANTALLA_CINEMATICA) {
                dibujar_cinematica(&cinematica, ancho_ventana, alto_ventana);
                const char *aviso = "N: saltar cinematica";
                DrawText(aviso, ancho_ventana - MeasureText(aviso, 18) - 20, 20, 18, GOLD);
            }
            else if (pantalla == PANTALLA_NIVEL_A || pantalla == PANTALLA_NIVEL_2)
                dibujar_nivel(pantalla, &nivel_a, &nivel_2, ancho_ventana, alto_ventana);
            else if (pantalla == PANTALLA_DERROTA) {
                dibujar_nivel(pantalla_nivel, &nivel_a, &nivel_2, ancho_ventana, alto_ventana);
                derrota_dibujar(&derrota, ancho_ventana, alto_ventana);
            }
            else if (pantalla == PANTALLA_VICTORIA) {
                dibujar_nivel(pantalla_nivel, &nivel_a, &nivel_2, ancho_ventana, alto_ventana);
                victoria_dibujar(&victoria, ancho_ventana, alto_ventana);
                if (pantalla_nivel == PANTALLA_NIVEL_A) {
                    const char *sig = "N: siguiente nivel";
                    DrawText(sig, (ancho_ventana - MeasureText(sig, 22)) / 2, alto_ventana - 50, 22, GOLD);
                }
            }
            else if (pantalla == PANTALLA_PAUSA) {
                dibujar_nivel(pantalla_nivel, &nivel_a, &nivel_2, ancho_ventana, alto_ventana);
                pausa_dibujar(&pausa, ancho_ventana, alto_ventana);
            }
        EndDrawing();
    }

    nivel1_destruir(&nivel_2);
    nivelA_destruir(&nivel_a);
    destruir_cinematica(&cinematica);
    destruir_menu_inicio(&menu);
    CloseWindow();
    return 0;
}