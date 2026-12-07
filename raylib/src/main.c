#include "raylib.h"
#include "menu_inicio.h"
#include "cinematica.h"
#include "niveles.h"
#include "nivel_2.h"
#include <stdbool.h>
 
/*
EJECUCION
gcc src/main.c -Iinclude -I/usr/local/include -L/usr/local/lib -o build/batman_cine -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 && ./build/batman_cine
*/
 
typedef enum {
    PANTALLA_MENU = 0,
    PANTALLA_CINEMATICA = 1,
    PANTALLA_NIVEL1 = 2,
    PANTALLA_DERROTA = 3,
    PANTALLA_VICTORIA = 4, 
    PANTALLA_PAUSA = 5
} PantallaJuego;
 
int main(int argc, char *argv[]){
    const int ancho_ventana = 1280;
    const int alto_ventana = 620;
 
    InitWindow(ancho_ventana, alto_ventana, "Batman - Ciudad Gotica");
    SetExitKey(KEY_NULL); // Evita que ESC cierre la ventana al instante
    SetTargetFPS(60);
 
    MenuInicio menu = crear_menu_inicio("assets/Escenario/menu_background.png");
    Cinematica cinematica = crear_cinematica();
    Nivel1 nivel1 = nivel1_crear(&cinematica.ciudad_gotica);   // reutiliza la ciudad de la cinematica
 
    PantallaDerrota derrota = { 0 };
    PantallaVictoria victoria = { 0 };
    PantallaPausa pausa = { 0 };
    PantallaJuego pantalla_nivel = PANTALLA_NIVEL1;


    PantallaJuego pantalla = PANTALLA_MENU;
    bool salir = false;
 
    while (!WindowShouldClose() && !salir) {
        float dt = GetFrameTime();
 
        if (pantalla == PANTALLA_MENU){
            bool iniciar_cine = false;
            actualizar_menu_inicio(&menu, &iniciar_cine, &salir);
 
            if (iniciar_cine) {
                reiniciar_cinematica(&cinematica);
                pantalla = PANTALLA_CINEMATICA;
            }

            if (IsKeyPressed(KEY_ONE)) {
                nivel1_iniciar(&nivel1);
                pantalla = PANTALLA_NIVEL1;
            }
        } 
        else if (pantalla == PANTALLA_CINEMATICA) {
            bool volver_menu = false;
            actualizar_cinematica(&cinematica, dt, &volver_menu);
 
            if (volver_menu) 
                pantalla = PANTALLA_MENU;
            else if (cinematica.terminada || IsKeyPressed(KEY_N)) {   // N: saltar al nivel 1
                nivel1_iniciar(&nivel1);
                pantalla = PANTALLA_NIVEL1;
            }
        } 
        else if (pantalla == PANTALLA_NIVEL1) {
            ResultadoNivel r = nivel1_actualizar(&nivel1, dt);
            
            if (r == NIVEL_PERDIDO){
                derrota_iniciar(&derrota);
                pantalla = PANTALLA_DERROTA;
            } 
            else if (r == NIVEL_GANADO){
                victoria_iniciar(&victoria);
                pantalla = PANTALLA_VICTORIA;
            } 
            else if (r == NIVEL_SALIR){
                pantalla = PANTALLA_MENU;
            }
            else if (r == NIVEL_PAUSA){          
                pausa_iniciar(&pausa);
                pantalla_nivel = pantalla;
                pantalla = PANTALLA_PAUSA;
            }
        } 
        else if (pantalla == PANTALLA_DERROTA){
            OpcionDerrota op = derrota_actualizar(&derrota);

            if (op == DERROTA_REINTENTAR){
                nivel1_iniciar(&nivel1);
                nivel1.intro = false;
                pantalla = PANTALLA_NIVEL1;
            } 
            else if (op == DERROTA_MENU)
                pantalla = PANTALLA_MENU;
            
        } 
        else if (pantalla == PANTALLA_VICTORIA){
            OpcionVictoria op = victoria_actualizar(&victoria);

            if (op == VICTORIA_REJUGAR){
                nivel1_iniciar(&nivel1);
                nivel1.intro = false;
                pantalla = PANTALLA_NIVEL1;
            } 
            else if (op == VICTORIA_MENU)
                pantalla = PANTALLA_MENU;
            
        }
        else if (pantalla == PANTALLA_PAUSA){       
            OpcionPausa op = pausa_actualizar(&pausa);

            if(op == PAUSA_CONTINUAR)
                pantalla = pantalla_nivel;
            else if (op == PAUSA_REINTENTAR){
                if (pantalla_nivel == PANTALLA_NIVEL1){
                    nivel1_iniciar(&nivel1);
                    nivel1.intro = false;
                }
                pantalla = pantalla_nivel;
            }
            else if (op == PAUSA_MENU)
                pantalla = PANTALLA_MENU;
            
        }

        BeginDrawing();
            if (pantalla == PANTALLA_MENU) 
                dibujar_menu_inicio(&menu, ancho_ventana, alto_ventana);
            else if (pantalla == PANTALLA_CINEMATICA){
                dibujar_cinematica(&cinematica, ancho_ventana, alto_ventana);
                const char *aviso = "N: saltar cinematica";
                DrawText(aviso, ancho_ventana - MeasureText(aviso, 18) - 20, 20, 18, GOLD);
            } 
            else if (pantalla == PANTALLA_NIVEL1)
                nivel1_dibujar(&nivel1, ancho_ventana, alto_ventana);
            else if (pantalla == PANTALLA_DERROTA){
                nivel1_dibujar(&nivel1, ancho_ventana, alto_ventana);
                derrota_dibujar(&derrota, ancho_ventana, alto_ventana);
            } 
            else if (pantalla == PANTALLA_VICTORIA){
                nivel1_dibujar(&nivel1, ancho_ventana, alto_ventana);
                victoria_dibujar(&victoria, ancho_ventana, alto_ventana);
            }
            else if (pantalla == PANTALLA_PAUSA) {
                if (pantalla_nivel == PANTALLA_NIVEL1)
                    nivel1_dibujar(&nivel1, ancho_ventana, alto_ventana);
                pausa_dibujar(&pausa, ancho_ventana, alto_ventana);
            }
        EndDrawing();
    }
 
    nivel1_destruir(&nivel1);
    destruir_cinematica(&cinematica);
    destruir_menu_inicio(&menu);
    CloseWindow();
    return 0;
}    