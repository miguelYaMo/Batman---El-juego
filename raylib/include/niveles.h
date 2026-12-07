#ifndef NIVELES_H
#define NIVELES_H

#include "raylib.h"

// Lo que devuelve la funcion actualizar de cada nivel, main decide que pantalla sigue
typedef enum{NIVEL_EN_CURSO=0,NIVEL_GANADO,NIVEL_PERDIDO,NIVEL_SALIR,NIVEL_PAUSA} ResultadoNivel;

// Derrota
typedef enum{DERROTA_ESPERANDO=0,DERROTA_REINTENTAR,DERROTA_MENU}OpcionDerrota;

typedef struct{
    int seleccion;     // 0 = reintentar, 1 = menu principal
} PantallaDerrota;

static inline void derrota_iniciar(PantallaDerrota *d){
    d->seleccion = 0;
}
static inline OpcionDerrota derrota_actualizar(PantallaDerrota *d){
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_S))
        d->seleccion = 1 - d->seleccion;

    if (IsKeyPressed(KEY_R)) 
        return DERROTA_REINTENTAR;
    if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) 
        return DERROTA_MENU;
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
        return (d->seleccion == 0) ? DERROTA_REINTENTAR : DERROTA_MENU;

    return DERROTA_ESPERANDO;
}
static inline void derrota_dibujar(const PantallaDerrota *d, int ancho, int alto){
    DrawRectangle(0,0,ancho,alto,Fade(BLACK,0.72f));

    int w=620,h=330, x=(ancho - w)/2, y = (alto - h)/2;
    DrawRectangle(x,y,w,h,(Color){24,14,18,245});
    DrawRectangleLines(x,y,w,h,RED);

    const char *titulo = "HAS PERDIDO";
    DrawText(titulo, x + (w - MeasureText(titulo, 44)) / 2, y + 30, 44, RED);
    DrawText("Gotica sigue necesitando a Batman...", x+ 70, y + 92, 20, RAYWHITE);

    const char *opciones[2] = { "Intentarlo de nuevo", "Volver al menu principal" };
    for (int i = 0; i < 2; i++) {
        bool elegida = (d->seleccion == i);
        Color c = elegida ? GOLD : GRAY;
        if (elegida) 
            DrawRectangle(x+60,y+140 + i * 56,w - 120, 44,Fade(GOLD, 0.15f));
        DrawText(TextFormat("%s%s", elegida ? "> " : "  ", opciones[i]), x + 80, y + 150 + i * 56, 26, c);
    }

    DrawText("Flechas + ENTER   |   R: reintentar   |   M: menu principal", x + 50, y + h - 40, 16, SKYBLUE);
}

// Victoria
typedef enum {VICTORIA_ESPERANDO=0,VICTORIA_REJUGAR,VICTORIA_MENU}OpcionVictoria;
typedef struct{
    int seleccion; 
} PantallaVictoria;

static inline void victoria_iniciar(PantallaVictoria *v){
    v->seleccion = 0;
}
static inline OpcionVictoria victoria_actualizar(PantallaVictoria *v){
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_S))
        v->seleccion = 1 - v->seleccion;

    if (IsKeyPressed(KEY_R)) 
        return VICTORIA_REJUGAR;
    if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE))
        return VICTORIA_MENU;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
        return (v->seleccion == 0) ? VICTORIA_REJUGAR : VICTORIA_MENU;

    return VICTORIA_ESPERANDO;
}
static inline void victoria_dibujar(const PantallaVictoria *v, int ancho, int alto){
    DrawRectangle(0, 0, ancho, alto, Fade(BLACK, 0.76f));

    int w = 620, h = 330, x = (ancho - w) / 2, y = (alto - h) / 2;
    DrawRectangle(x, y, w, h, (Color){ 15, 25, 22, 245 });
    DrawRectangleLines(x, y, w, h, LIME);

    const char *titulo = "¡VICTORIA!";
    DrawText(titulo, x + (w - MeasureText(titulo, 48)) / 2, y + 30, 48, LIME);
    DrawText("Has derrotado al Guason y salvado Gotica.", x + 70, y + 100, 20, RAYWHITE);

    const char *opciones[2] = { "Volver a jugar", "Salir al menu principal" };

    for (int i = 0; i < 2; i++) {
        bool elegida = (v->seleccion == i);
        Color c = elegida ? GOLD : GRAY;
        if (elegida) 
            DrawRectangle(x + 60, y + 145 + i * 56, w - 120, 44, Fade(GOLD, 0.15f));
        DrawText(TextFormat("%s%s", elegida ? "> " : "  ", opciones[i]),x+80,y+155+i*56,26,c);
    }

    DrawText("Flechas + ENTER | R: volver a jugar | M: menu principal",x+50,y+ h - 40,16, SKYBLUE);
}


//Pausa

// Pausa
typedef enum {PAUSA_ESPERANDO=0, PAUSA_CONTINUAR, PAUSA_REINTENTAR, PAUSA_MENU} OpcionPausa;
typedef struct{
    int seleccion;     // 0 = continuar, 1 = reiniciar, 2 = menu
} PantallaPausa;

static inline void pausa_iniciar(PantallaPausa *p){
    p->seleccion = 0;
}
static inline OpcionPausa pausa_actualizar(PantallaPausa *p){
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        p->seleccion = (p->seleccion + 2) % 3;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        p->seleccion = (p->seleccion + 1) % 3;

    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) 
        return PAUSA_CONTINUAR;
    if (IsKeyPressed(KEY_R)) 
        return PAUSA_REINTENTAR;
    if (IsKeyPressed(KEY_M)) 
        return PAUSA_MENU;
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)){
        if (p->seleccion == 0) return PAUSA_CONTINUAR;
        if (p->seleccion == 1) return PAUSA_REINTENTAR;
        return PAUSA_MENU;
    }
    return PAUSA_ESPERANDO;
}
static inline void pausa_dibujar(const PantallaPausa *p, int ancho, int alto){
    DrawRectangle(0, 0, ancho, alto, Fade(BLACK, 0.65f));

    int w = 620, h = 360, x = (ancho - w) / 2, y = (alto - h) / 2;
    DrawRectangle(x, y, w, h, (Color){ 20, 22, 34, 245 });
    DrawRectangleLines(x, y, w, h, GOLD);

    const char *titulo = "PAUSA";
    DrawText(titulo, x + (w - MeasureText(titulo, 44)) / 2, y + 28, 44, GOLD);

    const char *opciones[3] = { "Continuar", "Reiniciar nivel", "Volver al menu principal" };
    for (int i = 0; i < 3; i++) {
        bool elegida = (p->seleccion == i);
        Color c = elegida ? GOLD : GRAY;
        if (elegida)
            DrawRectangle(x + 60, y + 105 + i * 56, w - 120, 44, Fade(GOLD, 0.15f));
        DrawText(TextFormat("%s%s", elegida ? "> " : "  ", opciones[i]), x + 80, y + 115 + i * 56, 26, c);
    }

    DrawText("Flechas + ENTER  |  P / ESC: continuar  |  R: reiniciar  |  M: menu", x + 40, y + h - 36, 16, SKYBLUE);
}


#endif