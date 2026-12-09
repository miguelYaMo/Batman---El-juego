#ifndef ENTRADA_H
#define ENTRADA_H


#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>
#include <stdio.h>
#include <math.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define ENTRADA_PUERTO 5005
#define ENTRADA_TIMEOUT  0.4f    // segundos sin paquetes para considerar que la fuente se perdio

typedef enum { ENT_TECLADO = 0, ENT_CONTROL = 1, ENT_VISION = 2 } ModoEntrada;

typedef struct {
    int sock;                    // -1 si no se pudo abrir el puerto (el teclado sigue funcionando)
    ModoEntrada modo;            // lo que el jugador pidio (F1, F2, F3)
    ModoEntrada fuente;          // lo que realmente se esta usando ahora

    // Ultimos datos crudos
    float vision_x, vision_y;    // centro de la caja detectada, 0..1 en la imagen de la camara
    float t_vision;              // segundos desde el ultimo paquete de vision
    float control_x;             // posicion horizontal del joystick, 0..1
    float control_y;             // posicion vertical del joystick, 0..1 (0 = arriba, 1 = abajo)
    bool  control_boton;
    float t_control;
    float teclado_x;

    // Conversion vision -> carril:  x = 0.5 + (vision_x - centro) * ganancia
    float centro;                // vision_x que corresponde al centro del carril (tecla C lo calibra)
    float ganancia;              // >1 amplifica: no hace falta cruzar toda la imagen para llegar a la orilla

    // Salida unificada
    float x;                     // 0 = orilla izquierda, 1 = orilla derecha
    float y;                     // 0 = arriba, 1 = abajo, 0.5 = centro (solo el control la manda, la usa el nivel A)
    bool  dispara;               // boton de disparo presionado (espacio o control)
} Entrada;

static inline Entrada entrada_crear(){
    Entrada e = {0};
    e.modo = ENT_VISION;
    e.fuente = ENT_TECLADO;
    e.teclado_x = 0.5f;
    e.x = 0.5f;
    e.y = 0.5f;
    e.control_y = 0.5f;
    e.centro = 0.5f;
    e.ganancia = 2.0f;
    e.t_vision = 999.0f;
    e.t_control = 999.0f;

    e.sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (e.sock >= 0) {
        int si = 1;
        setsockopt(e.sock, SOL_SOCKET, SO_REUSEADDR, &si, sizeof(si));
        struct sockaddr_in a = { 0 };
        a.sin_family = AF_INET;
        a.sin_port = htons(ENTRADA_PUERTO);
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(e.sock, (struct sockaddr *)&a, sizeof(a)) < 0) {
            printf("[ENTRADA] No se pudo abrir el puerto %d: solo teclado\n", ENTRADA_PUERTO);
            close(e.sock);
            e.sock = -1;
        } 
        else{
            printf("[ENTRADA] Escuchando vision y control en UDP %d\n", ENTRADA_PUERTO);
        }
    }
    return e;
}
static inline void entrada_destruir(Entrada *e) {
    if (e->sock >= 0) close(e->sock);
    e->sock = -1;
}
static inline void entrada_actualizar(Entrada *e, float dt) {
    e->t_vision += dt;
    e->t_control += dt;

    // 1) Leer todos los paquetes pendientes (sin bloquear)
    if (e->sock >= 0) {
        char buf[96];
        int n;
        while ((n = (int)recv(e->sock, buf, sizeof(buf) - 1, MSG_DONTWAIT)) > 0) {
            buf[n] = '\0';
            float a, b;
            int boton;
            if (buf[0] == 'V' && sscanf(buf, "V,%f,%f", &a, &b) == 2) {
                e->vision_x = Clamp(a, 0.0f, 1.0f);
                e->vision_y = Clamp(b, 0.0f, 1.0f);
                e->t_vision = 0.0f;
            } else if (buf[0] == 'C') {
                // Formato: C,x,boton,y   (la y es opcional, asi el control viejo "C,x,boton" sigue funcionando)
                float y_leido = 0.5f;
                int campos = sscanf(buf, "C,%f,%d,%f", &a, &boton, &y_leido);
                if (campos >= 2) {
                    e->control_x = Clamp(a, 0.0f, 1.0f);
                    e->control_y = (campos == 3) ? Clamp(y_leido, 0.0f, 1.0f) : 0.5f;
                    e->control_boton = (boton != 0);
                    e->t_control = 0.0f;
                }
            }
        }
    }

    // 2) Elegir fuente (1, 2, 3; tambien el teclado numerico)
    if (IsKeyPressed(KEY_ONE)   || IsKeyPressed(KEY_KP_1)) 
        e->modo = ENT_TECLADO;
    if (IsKeyPressed(KEY_TWO)   || IsKeyPressed(KEY_KP_2)) 
        e->modo = ENT_CONTROL;
    if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) 
        e->modo = ENT_VISION;

    bool vision_ok = (e->t_vision < ENTRADA_TIMEOUT);
    bool control_ok = (e->t_control < ENTRADA_TIMEOUT);

    e->fuente = ENT_TECLADO;
    if (e->modo == ENT_VISION && vision_ok) 
        e->fuente = ENT_VISION;
    if (e->modo == ENT_CONTROL && control_ok) 
        e->fuente = ENT_CONTROL;

    // 3) Calibrar: la posicion actual de la persona pasa a ser el centro del carril
    if (IsKeyPressed(KEY_C) && vision_ok) 
        e->centro = e->vision_x;

    // 4) Calcular x
    if (e->fuente == ENT_VISION){
        e->x = Clamp(0.5f + (e->vision_x - e->centro) * e->ganancia, 0.0f, 1.0f);
        e->teclado_x = e->x;       // el teclado retoma desde aqui si se pierde la senal
    } 
    else if (e->fuente == ENT_CONTROL){
        e->x = e->control_x;
        e->teclado_x = e->x;
    } 
    else{
        float v = 0.8f * dt;       // cruzar toda la calle en ~1.25 s
        if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) e->teclado_x -= v;
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) e->teclado_x += v;
        e->teclado_x = Clamp(e->teclado_x, 0.0f, 1.0f);
        e->x = e->teclado_x;
    }

    // 4b) Eje vertical: solo existe con el control, con las otras fuentes queda en el centro
    if (e->fuente == ENT_CONTROL) 
        e->y = e->control_y;
    else
        e->y = 0.5f;

    // 5) Disparo: el espacio siempre funciona; el boton del control, cuando llega
    e->dispara = IsKeyDown(KEY_SPACE) || (control_ok && e->control_boton);
}
static inline const char *entrada_nombre_fuente(const Entrada *e) {
    if (e->fuente == ENT_VISION)  
        return "VISION";
    if (e->fuente == ENT_CONTROL) 
        return "CONTROL";
    return (e->modo == ENT_TECLADO) ? "TECLADO" : "TECLADO (sin senal)";
}

#endif