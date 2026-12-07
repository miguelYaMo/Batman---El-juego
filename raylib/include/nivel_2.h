#ifndef NIVEL_2_H
#define NIVEL_2_H

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "utilidades_3d.h"
#include "entrada.h"
#include "niveles.h"
#include "rostro_guason.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#define N1_VEL_BATARANG 22.0f
#define N1_ENFRIAMIENTO 2.0f // segundos entre batarangs
#define N1_VIDA_INICIAL 3
#define N1_VIDA_GUASON 25
#define N1_GUASON_ESCALA 0.28f
#define N1_GUASON_VEL 5.8f
#define N1_GUASON_LIM_X_MIN (-5.2f)
#define N1_GUASON_LIM_X_MAX (-3.2f)
#define N1_GUASON_LIM_Z_MIN (-1.0f)
#define N1_GUASON_LIM_Z_MAX (2.6f)
#define N1_GUASON_ESQUIVA_DIST 1.65f
#define N1_GUASON_ESQUIVA_TIEMPO 0.75f
#define N1_GUASON_CAMBIO_RUTA_MIN 1.2f
#define N1_GUASON_CAMBIO_RUTA_MAX 2.2f

// Ataque del Guason: sonrie y, con la sonrisa completa, lanza una carta desde la boca hacia Batman
#define N1_JOKER_INTERVALO 2.2f   // segundos entre ataques
#define N1_JOKER_SONRISA 0.45f  // segundos sonriendo antes de lanzar
#define N1_VEL_PROYECTIL 9.0f

// Ubicacion en la ciudad. Se calibran con el modo ajuste (TAB, luego P imprime estas lineas).
#define N1_BASE_INICIAL ((Vector3){ 3.5f, 0.0f,  0.8f })   // Batman, al final de la calle (+x)
#define N1_JOKER_INICIAL ((Vector3){-4.5f, 1.8f,  0.8f })   // Guason, al otro extremo (-x), frente a Batman

// Camara detras de Batman, relativa a su base
#define N1_CAM_OFFSET_INICIAL ((Vector3){6.5f, 2.6f, 0.0f })   // donde esta la camara respecto a la base
#define N1_CAM_MIRA_INICIAL ((Vector3){-6.0f, 2.4f, 0.0f })   // a donde mira, respecto a la base

#define N1_BATMAN_YAW   (-90.0f)

// Movimiento del jugador
#define N1_DIR_CARRIL ((Vector3){ 0.0f, 0.0f, -1.0f })
#define N1_LIM_CARRIL 2.0f
#define N1_DIR_DISPARO ((Vector3){ -1.0f, 0.0f, 0.0f })   // hacia el Guason (-x), en linea recta

//Expresiones del guason
#define N1_RUTA_GUASON_TRI "assets/personajes/guason/Rostro.tri"
#define N1_RUTA_GUASON_SERIO "assets/personajes/guason/serio.dom"
#define N1_RUTA_GUASON_FELIZ "assets/personajes/guason/feliz.dom"
#define N1_RUTA_GUASON_ENOJADO "assets/personajes/guason/enojado.dom"
#define N1_RUTA_GUASON_TRISTE "assets/personajes/guason/triste.dom"
#define N1_GUASON_YAW 90.0f    // el rostro mira hacia +x, hacia Batman y la camara

#define N1_RUTA_BATMAN "assets/personajes/batman/source/Xbox 360 - Batman_ Arkham Asylum - Heroes - Batman (Armored)/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured.obj"

// Lista enlazada de batarangs, se insertan al lanzar y se quitan al salir o al golpear
typedef struct Batarang {
    Vector3 pos;
    Vector3 vel;       
    float angulo;
    struct Batarang *sig;
}Batarang;

// Lista enlazada de proyectiles del Guason,salen de su boca y se quitan al golpear o pasar de largo
typedef struct Proyectil{
    Vector3 pos;
    Vector3 vel;
    float angulo;
    struct Proyectil *sig;
}Proyectil;

typedef struct{
    Entrada entrada;
    Objeto3D batman;
    Objeto3D *ciudad;        // prestada por la cinematica (no se libera aqui)
    Guason guason;           // rostro del Guason
    Shader luz;
    Camera3D camara;
    Vector3 cam_offset;      // posicion de la camara respecto a la base de Batman
    Vector3 cam_mira;        // punto al que mira la camara, respecto a la base

    Vector3 base;            // centro del carril de Batman dentro de la ciudad
    Vector3 joker_pos;       // centro de la cabeza del Guason dentro de la ciudad
    Vector3 pos;             // posicion actual de Batman (base + desplazamiento)
    float x_suave;           // 0...1 suavizado
    int vida;
    int vida_guason;
    Vector3 joker_destino;
    float joker_reloj_movimiento;
    float joker_enfriamiento_esquiva;
    float tiempo;
    float enfriamiento;

    Batarang *batarangs;
    int n_batarangs;

    Proyectil *proyectiles;
    int n_proyectiles;
    float joker_reloj;       // cuenta regresiva hasta el siguiente paso del ataque
    int joker_fase;          // 0 = espera, 1 = sonriendo

    bool intro;              // true = mostrando instrucciones, esperando ENTER
    bool mostrar_hitbox;     // H
    bool modo_ajuste;        // TAB: mover Guason / Batman / camara con teclas
}Nivel1;

// Hitboxes y camara
static inline BoundingBox n1_hitbox_batman(Vector3 p){
    return (BoundingBox){
        { p.x - 0.30f, p.y,p.z - 0.40f },
        { p.x + 0.30f, p.y + 1.90f, p.z + 0.40f }
    };
}
static inline BoundingBox n1_hitbox_guason(Vector3 p){
    const float hx = 0.65f * N1_GUASON_ESCALA;
    const float hy = 4.0f * N1_GUASON_ESCALA;
    const float hz = 4.5f * N1_GUASON_ESCALA;
    return (BoundingBox){
        { p.x - hx, p.y - hy, p.z - hz },
        { p.x + hx, p.y + hy, p.z + hz }
    };
}
static inline void n1_actualizar_camara(Nivel1 *n){
    n->camara.position = Vector3Add(n->base, n->cam_offset);
    n->camara.target = Vector3Add(n->base, n->cam_mira);
}

// Batarangs
static inline void n1_vaciar_batarangs(Nivel1 *n){
    Batarang *b = n->batarangs;
    while (b != NULL) {
        Batarang *sig = b->sig;
        free(b);
        b = sig;
    }
    n->batarangs = NULL;
    n->n_batarangs = 0;
}
static inline void n1_lanzar_batarang(Nivel1 *n){
 
    Batarang *b = (Batarang *)malloc(sizeof(Batarang));
    if (b == NULL) 
        return;
    b->pos = (Vector3){ n->pos.x - 0.6f, n->pos.y + 1.2f, n->pos.z };
    b->vel = Vector3Scale(N1_DIR_DISPARO, N1_VEL_BATARANG);   // recta, sin apuntar
    b->angulo = 0.0f;
    b->sig = n->batarangs;
    n->batarangs = b;
    n->n_batarangs++;
}
static inline void n1_dibujar_batarang(const Batarang *b){
    rlPushMatrix();
        rlTranslatef(b->pos.x, b->pos.y, b->pos.z);
        rlRotatef(b->angulo, 0.0f, 1.0f, 0.0f);
        DrawCube((Vector3){ 0, 0, 0 }, 0.55f, 0.04f, 0.18f, (Color){ 30, 30, 36, 255 });
        DrawCube((Vector3){ 0, 0, 0 }, 0.18f, 0.04f, 0.55f, (Color){ 30, 30, 36, 255 });
        DrawCubeWires((Vector3){ 0, 0, 0 }, 0.55f, 0.04f, 0.18f, GOLD);
    rlPopMatrix();
}

// Proyectiles del guason
static inline void n1_vaciar_proyectiles(Nivel1 *n){
    Proyectil *p = n->proyectiles;
    while (p != NULL) {
        Proyectil *sig = p->sig;
        free(p);
        p = sig;
    }
    n->proyectiles = NULL;
    n->n_proyectiles = 0;
}
static inline Vector3 n1_boca_guason(const Nivel1 *n){
    if(n->guason.cargado) 
        return guason_posicion_boca(&n->guason, n->joker_pos, N1_GUASON_ESCALA, N1_GUASON_YAW);
    
    return (Vector3){ n->joker_pos.x + 0.6f, n->joker_pos.y - 1.5f, n->joker_pos.z };
}
static inline void n1_lanzar_proyectil(Nivel1 *n){
    Proyectil *p = (Proyectil *)malloc(sizeof(Proyectil));
    
    if (p == NULL) 
        return;
    
    p->pos = n1_boca_guason(n);
    Vector3 objetivo = { n->pos.x, n->pos.y + 1.0f, n->pos.z };
    p->vel = Vector3Scale(Vector3Normalize(Vector3Subtract(objetivo, p->pos)), N1_VEL_PROYECTIL);
    p->angulo = 0.0f;
    p->sig = n->proyectiles;
    n->proyectiles = p;
    n->n_proyectiles++;
}
static inline void n1_dibujar_proyectil(const Proyectil *p){
    rlPushMatrix();
        rlTranslatef(p->pos.x, p->pos.y, p->pos.z);
        rlRotatef(p->angulo, 1.0f, 0.0f, 0.0f);
        DrawCube((Vector3){ 0, 0, 0 }, 0.05f, 0.9f, 0.6f, RAYWHITE);
        DrawCubeWires((Vector3){ 0, 0, 0 }, 0.05f, 0.9f, 0.6f, (Color){ 160, 40, 200, 255 });
    rlPopMatrix();
}

// Movimiento del guason y modo de ajuste
static inline void n1_ajustar_posiciones(Nivel1 *n, float dt){
    float v = 4.0f * dt;
    Vector3 d = { 0 };
    if (IsKeyDown(KEY_J)) 
        d.x -= v;
    if (IsKeyDown(KEY_L)) 
        d.x += v;
    if (IsKeyDown(KEY_I)) 
        d.z -= v;
    if (IsKeyDown(KEY_K)) 
        d.z += v;
    if (IsKeyDown(KEY_U)) 
        d.y += v;
    if (IsKeyDown(KEY_O)) 
        d.y -= v;

    if (IsKeyDown(KEY_LEFT_CONTROL)){
        n->cam_offset = Vector3Add(n->cam_offset, d);
        n->cam_mira   = Vector3Add(n->cam_mira, d);
    } 
    else if (IsKeyDown(KEY_LEFT_SHIFT)) 
        n->base = Vector3Add(n->base, d); 
    else 
        n->joker_pos = Vector3Add(n->joker_pos, d);
    

    if (IsKeyPressed(KEY_G)) {
        printf("#define N1_BASE_INICIAL      ((Vector3){ %.2ff, %.2ff, %.2ff })\n"
               "#define N1_JOKER_INICIAL     ((Vector3){ %.2ff, %.2ff, %.2ff })\n"
               "#define N1_CAM_OFFSET_INICIAL ((Vector3){ %.2ff, %.2ff, %.2ff })\n"
               "#define N1_CAM_MIRA_INICIAL   ((Vector3){ %.2ff, %.2ff, %.2ff })\n",
               n->base.x, n->base.y, n->base.z,
               n->joker_pos.x, n->joker_pos.y, n->joker_pos.z,
               n->cam_offset.x, n->cam_offset.y, n->cam_offset.z,
               n->cam_mira.x, n->cam_mira.y, n->cam_mira.z);
    }
}
static inline void n1_actualizar_movimiento_guason(Nivel1 *n, float dt){
    if (n->joker_enfriamiento_esquiva > 0.0f)
        n->joker_enfriamiento_esquiva -= dt;

    bool esquiva = false;
    Vector3 destino_esquiva = n->joker_pos;

    if (n->joker_enfriamiento_esquiva <= 0.0f){
        for (Batarang *b = n->batarangs; b != NULL; b = b->sig){
            float vv = Vector3DotProduct(b->vel, b->vel);
            if (vv < 0.001f) 
                continue;

            Vector3 hacia = Vector3Subtract(n->joker_pos, b->pos);
            float t = Vector3DotProduct(hacia, b->vel) / vv;
            if (t < 0.0f || t > 0.70f) 
                continue;

            Vector3 punto_cercano = Vector3Add(b->pos, Vector3Scale(b->vel, t));
            if (Vector3Distance(punto_cercano, n->joker_pos) < N1_GUASON_ESQUIVA_DIST) {
                float lado = (n->joker_pos.z >= b->pos.z) ? 1.0f : -1.0f;
                float z_nuevo = n->joker_pos.z + lado * 1.7f;
                if (z_nuevo > N1_GUASON_LIM_Z_MAX || z_nuevo < N1_GUASON_LIM_Z_MIN)
                    z_nuevo = n->joker_pos.z - lado * 1.7f;

                destino_esquiva = (Vector3){ n->joker_pos.x, n->joker_pos.y, z_nuevo };
                esquiva = true;
                break;
            }
        }
    }

    if (esquiva){
        n->joker_destino = destino_esquiva;
        n->joker_enfriamiento_esquiva = N1_GUASON_ESQUIVA_TIEMPO;
        n->joker_reloj_movimiento = 0.8f;
    } 
    else{
        n->joker_reloj_movimiento -= dt;
        if (n->joker_reloj_movimiento <= 0.0f) {
            n->joker_destino.x = GetRandomValue(0, 1) ? N1_GUASON_LIM_X_MIN : N1_GUASON_LIM_X_MAX;
            n->joker_destino.z = (float)GetRandomValue(
                (int)(N1_GUASON_LIM_Z_MIN * 10.0f),
                (int)(N1_GUASON_LIM_Z_MAX * 10.0f)) / 10.0f;
            n->joker_destino.y = N1_JOKER_INICIAL.y;
            n->joker_reloj_movimiento = N1_GUASON_CAMBIO_RUTA_MIN + (float)GetRandomValue(0, 100) / 100.0f * (N1_GUASON_CAMBIO_RUTA_MAX - N1_GUASON_CAMBIO_RUTA_MIN);
        }
    }

    Vector3 diferencia = Vector3Subtract(n->joker_destino, n->joker_pos);
    float distancia = Vector3Length(diferencia);
    if (distancia > 0.02f) {
        float paso = N1_GUASON_VEL * dt;
        if (paso > distancia) paso = distancia;
        n->joker_pos = Vector3Add(n->joker_pos, Vector3Scale(Vector3Normalize(diferencia), paso));
    }
}

// Elementos de la interfaz
static inline void n1_dibujar_minimapa_vision(const Nivel1 *n, int ancho){
    const Entrada *e = &n->entrada;
    int w = 200, h = 150, x0 = ancho - w - 20, y0 = 20;
    DrawRectangle(x0, y0, w, h, Fade(BLACK, 0.6f));
    DrawRectangleLines(x0, y0, w, h, GOLD);

    // Linea del centro calibrado y de la posicion ya convertida en carril
    DrawLine(x0 + (int)(e->centro * w), y0, x0 + (int)(e->centro * w), y0 + h, Fade(WHITE, 0.4f));
    DrawLine(x0 + (int)(e->x * w), y0, x0 + (int)(e->x * w), y0 + h, SKYBLUE);

    if (e->t_vision < ENTRADA_TIMEOUT){
        DrawCircle(x0 + (int)(e->vision_x * w), y0 + (int)(e->vision_y * h), 6, LIME);
        DrawText("vision OK", x0 + 6, y0 + h - 20, 14, LIME);
    } 
    else
        DrawText("sin senal de vision", x0 + 6, y0 + h - 20, 14, ORANGE);
    
}
static inline void n1_dibujar_intro(const Nivel1 *n, int ancho, int alto){
    DrawRectangle(0, 0, ancho, alto, Fade(BLACK, 0.75f));
    int w = 860, h = 420, x = (ancho - w) / 2, y = (alto - h) / 2;
    DrawRectangle(x, y, w, h, (Color){ 20, 22, 34, 245 });
    DrawRectangleLines(x, y, w, h, GOLD);

    DrawText("NIVEL 1: FRENTE AL GUASON", x + 30, y + 24, 30, GOLD);
    DrawText("El Guason se volvio una cabeza gigante que lanza proyectiles.", x + 30, y + 80, 20, RAYWHITE);
    DrawText("- Muevete (camara, control o A/D) para esquivar sus proyectiles.", x + 30, y + 120, 20, RAYWHITE);
    DrawText("- Lanza batarangs con ESPACIO (o el boton del control).", x + 30, y + 150, 20, RAYWHITE);
    DrawText("- Si te golpean pierdes vida. Si llegas a 0, pierdes.", x + 30, y + 180, 20, RAYWHITE);
    DrawText("- Esquiva sus cartas y evita sus batarangs.", x + 30, y + 210, 20, RAYWHITE);
    DrawText("- El Guason se movera y esquivara tus ataques.", x + 30, y + 240, 20, RAYWHITE);

    DrawText("Control: 1 Teclado | 2 Control | 3 Vision | C: calibrar centro", x + 30, y + 295, 18, SKYBLUE);
    DrawText(TextFormat("Fuente actual: %s", entrada_nombre_fuente(&n->entrada)), x + 30, y + 322, 18, SKYBLUE);

    // Texto parpadeante
    if (((int)(GetTime() * 2.0)) % 2 == 0)
        DrawText("Presiona ENTER para comenzar", x + 30, y + 370, 26, LIME);
}

//Bucle principal del nivel
static inline Nivel1 nivel1_crear(Objeto3D *ciudad){
    Nivel1 n = { 0 };
    n.entrada = entrada_crear();
    n.ciudad = ciudad;

    n.batman = cargar_objeto_3d(N1_RUTA_BATMAN,2.0f,false,(Color){ 110, 115, 130, 255 });
    n.batman.rotacion_y = N1_BATMAN_YAW;
    n.luz = crear_shader_luz();
    aplicar_shader_objeto(&n.batman, n.luz);

    n.guason = guason_crear(N1_RUTA_GUASON_TRI, N1_RUTA_GUASON_SERIO, n.luz);
    if(n.guason.cargado){
        guason_cargar_expresion(&n.guason, GU_FELIZ,   N1_RUTA_GUASON_FELIZ);
        guason_cargar_expresion(&n.guason, GU_ENOJADO, N1_RUTA_GUASON_ENOJADO);
        guason_cargar_expresion(&n.guason, GU_TRISTE,  N1_RUTA_GUASON_TRISTE);
    }

    n.base = N1_BASE_INICIAL;
    n.joker_pos = N1_JOKER_INICIAL;
    n.joker_destino = n.joker_pos;

    n.cam_offset = N1_CAM_OFFSET_INICIAL;
    n.cam_mira = N1_CAM_MIRA_INICIAL;
    n.camara = (Camera3D){
        .up = { 0.0f, 1.0f, 0.0f },
        .fovy = 50.0f,
        .projection = CAMERA_PERSPECTIVE
    };
    n1_actualizar_camara(&n);
    n.mostrar_hitbox = true;
    return n;
}
static inline void nivel1_iniciar(Nivel1 *n){
    n1_vaciar_batarangs(n);
    n1_vaciar_proyectiles(n);
    n->joker_fase = 0;
    n->joker_reloj = 1.5f;                       // primer ataque poco despues de empezar
    guason_expresion(&n->guason, GU_SERIO);
    n->vida = N1_VIDA_INICIAL;
    n->vida_guason = N1_VIDA_GUASON;
    n->joker_pos = N1_JOKER_INICIAL;
    n->joker_destino = n->joker_pos;
    n->joker_reloj_movimiento = 1.0f;
    n->joker_enfriamiento_esquiva = 0.0f;
    n->modo_ajuste = false;
    n->tiempo = 0.0f;
    n->enfriamiento = 0.0f;
    n->x_suave = 0.5f;
    n->pos = n->base;
    n1_actualizar_camara(n);
    n->intro = true;
}
static inline ResultadoNivel nivel1_actualizar(Nivel1 *n, float dt){
    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE))
        return NIVEL_PAUSA;
    if (IsKeyPressed(KEY_BACKSPACE))
        return NIVEL_SALIR;
    if (IsKeyPressed(KEY_H))
        n->mostrar_hitbox = !n->mostrar_hitbox;    
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) 
        return NIVEL_SALIR;

    // La entrada se actualiza siempre: asi puedes elegir fuente (1/2/3) y calibrar (C) durante la intro
    entrada_actualizar(&n->entrada, dt);
    guason_actualizar(&n->guason, dt);

    // Pantalla de instrucciones: el juego queda congelado hasta pulsar ENTER
    if (n->intro) {
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) 
            n->intro = false;
        return NIVEL_EN_CURSO;
    }

    n->tiempo += dt;

    if (IsKeyPressed(KEY_TAB)) 
        n->modo_ajuste = !n->modo_ajuste;
    if (n->modo_ajuste) 
        n1_ajustar_posiciones(n, dt);

    // Conversion: posicion del jugador (0..1) -> desplazamiento sobre el carril
    n->x_suave += (n->entrada.x - n->x_suave) * (1.0f - expf(-12.0f * dt));
    float desp = Lerp(-N1_LIM_CARRIL, N1_LIM_CARRIL, n->x_suave);
    n->pos = Vector3Add(n->base, Vector3Scale(N1_DIR_CARRIL, desp));
    n->batman.posicion = n->pos;
    n->batman.rotacion_y = N1_BATMAN_YAW;
    n1_actualizar_camara(n);

    // Disparo con enfriamiento (manteniendo presionado dispara en rafaga)
    n->enfriamiento -= dt;
    if (n->entrada.dispara && n->enfriamiento <= 0.0f) {
        n1_lanzar_batarang(n);
        n->enfriamiento = N1_ENFRIAMIENTO;
    }

    // El Guason se mueve y puede esquivar antes de resolver los impactos
    // En modo ajuste permanece quieto para permitir calibrar su posicion manualmente
    if (!n->modo_ajuste) 
        n1_actualizar_movimiento_guason(n, dt);
    else n->joker_destino = n->joker_pos;

    // Mover batarangs hacia el guason y comprobar colision con su cabeza.
    BoundingBox caja_guason = n1_hitbox_guason(n->joker_pos);
    Batarang **pp = &n->batarangs;
    while (*pp != NULL){
        Batarang *b = *pp;
        b->pos = Vector3Add(b->pos, Vector3Scale(b->vel, dt));
        b->angulo += 900.0f*dt;

        BoundingBox caja_batarang = {
            { b->pos.x - 0.30f, b->pos.y - 0.25f, b->pos.z - 0.30f },
            { b->pos.x + 0.30f, b->pos.y + 0.25f, b->pos.z + 0.30f }
        };
        bool impacto = CheckCollisionBoxes(caja_batarang, caja_guason);
        bool fuera_de_rango = Vector3Distance(b->pos, n->joker_pos) > 30.0f;

        if (impacto || fuera_de_rango) {
            if (impacto && n->vida_guason > 0){
                n->vida_guason--;
                guason_expresion(&n->guason, GU_ENOJADO);
                TraceLog(LOG_INFO, "Batarang impacto al Guason. Vida restante: %d", n->vida_guason);
            }
            *pp = b->sig;
            free(b);
            n->n_batarangs--;
        } 
        else 
            pp = &b->sig;    
    }

    if (n->vida_guason <= 0) 
        return NIVEL_GANADO;

    // En modo ajuste el Guason no ataca
    if (n->modo_ajuste){
        n1_vaciar_proyectiles(n);
        if (n->joker_fase != 0) 
            guason_expresion(&n->guason, GU_SERIO);
        n->joker_fase = 0;
        n->joker_reloj = N1_JOKER_INTERVALO;     // al salir del ajuste espera un momento antes de atacar
    
        return NIVEL_EN_CURSO;
    }

    // Ataque del Guason, sonrie y con la sonrisa completa lanza el proyectil desde la boca
    n->joker_reloj -= dt;
    if (n->joker_reloj <= 0.0f){
        if (n->joker_fase == 0){
            guason_expresion(&n->guason, GU_FELIZ);
            n->joker_fase = 1;
            n->joker_reloj = N1_JOKER_SONRISA;
        }
        else{
            n1_lanzar_proyectil(n);
            guason_expresion(&n->guason, GU_SERIO);
            n->joker_fase = 0;
            n->joker_reloj = N1_JOKER_INTERVALO;
        }
    }

    // Mover proyectiles, si tocan la hitbox de Batman le quitan una vida
    BoundingBox caja_batman = n1_hitbox_batman(n->pos);
    Proyectil **qq = &n->proyectiles;
    while (*qq != NULL){
        Proyectil *p = *qq;
        p->pos = Vector3Add(p->pos, Vector3Scale(p->vel, dt));
        p->angulo += 540.0f * dt;

        BoundingBox caja_p = {
            { p->pos.x - 0.3f, p->pos.y - 0.3f, p->pos.z - 0.3f },
            { p->pos.x + 0.3f, p->pos.y + 0.3f, p->pos.z + 0.3f }
        };
        bool golpe = CheckCollisionBoxes(caja_batman, caja_p);
        if (golpe || p->pos.x > n->base.x + 4.0f){
            if (golpe) n->vida--;
            *qq = p->sig;
            free(p);
            n->n_proyectiles--;
        } 
        else
            qq = &p->sig;
        
    }
    if (n->vida <= 0) 
        return NIVEL_PERDIDO;

    return NIVEL_EN_CURSO;
}
static inline void nivel1_dibujar(Nivel1 *n, int ancho, int alto){
    ClearBackground((Color){ 12, 14, 24, 255 });

    BeginMode3D(n->camara);
        if (n->ciudad != NULL) 
            dibujar_objeto_3d(n->ciudad);

        if (n->guason.cargado) 
            guason_dibujar(&n->guason, n->joker_pos, N1_GUASON_ESCALA, N1_GUASON_YAW);
        else
            DrawCubeWires(n->joker_pos, 0.28f, 2.24f, 2.52f, PURPLE);

        dibujar_objeto_3d(&n->batman);
        if (n->mostrar_hitbox){
            DrawBoundingBox(n1_hitbox_batman(n->pos), LIME);
            DrawBoundingBox(n1_hitbox_guason(n->joker_pos), PURPLE);
        }

        for (const Batarang *b = n->batarangs; b != NULL; b = b->sig) 
            n1_dibujar_batarang(b);
        for (const Proyectil *p = n->proyectiles; p != NULL; p = p->sig) 
            n1_dibujar_proyectil(p);

        // En ajuste: muestra el carril de Batman y la linea que une Batman con el Guason
        if (n->modo_ajuste){
            Vector3 a = Vector3Add(n->base, Vector3Scale(N1_DIR_CARRIL, -N1_LIM_CARRIL));
            Vector3 b = Vector3Add(n->base, Vector3Scale(N1_DIR_CARRIL,  N1_LIM_CARRIL));
            a.y += 0.05f; b.y += 0.05f;
            DrawLine3D(a, b, ORANGE);
            DrawSphere(n->base, 0.12f, ORANGE);
            DrawLine3D(n->base, n->joker_pos, Fade(PURPLE, 0.6f));
        }
    EndMode3D();
   

    // Texto superior izquierdo (Batman / nivel).
    DrawText(TextFormat("NIVEL 2 | Vida Batman: %d | Tiempo: %.1f s", n->vida, n->tiempo),20, 18, 18, GOLD);
    DrawText(TextFormat("Fuente: %s", entrada_nombre_fuente(&n->entrada)),20, 40, 16, RAYWHITE);

            // Estado del batarang
    bool batarang_listo = (n->enfriamiento <= 0.0f);
    float carga = 1.0f - (n->enfriamiento / N1_ENFRIAMIENTO);
    if (carga < 0.0f) carga = 0.0f;
    if (carga > 1.0f) carga = 1.0f;

    if (batarang_listo)
        DrawText("BATARANG: LISTO", 20, 62, 18, LIME);
    else
        DrawText("BATARANG: RECARGANDO...", 20, 62, 18, ORANGE);

    DrawRectangle(20, 86, 150, 8, DARKGRAY);
    DrawRectangle(20, 86, (int)(150 * carga), 8, batarang_listo ? LIME : ORANGE);
    DrawRectangleLines(20, 86, 150, 8, RAYWHITE);


    // Nombre y barra del Guason mas abajo
    int barra_ancho = 300;
    int barra_x = (ancho - barra_ancho)/2;
    int guason_y = 68;
    float proporcion = (float)n->vida_guason / (float)N1_VIDA_GUASON;
    if (proporcion < 0.0f) proporcion = 0.0f;

    DrawText("GUASON", barra_x, guason_y, 18, PURPLE);
    DrawRectangle(barra_x, guason_y + 24, barra_ancho, 18, DARKGRAY);
    DrawRectangle(barra_x, guason_y + 24, (int)(barra_ancho * proporcion), 18, RED);
    DrawRectangleLines(barra_x, guason_y + 24, barra_ancho, 18, RAYWHITE);
    DrawText(TextFormat("%d / %d", n->vida_guason, N1_VIDA_GUASON),barra_x + barra_ancho + 10, guason_y + 24, 18, RAYWHITE);

    if (!n->guason.cargado)
        DrawText(TextFormat("GUASON NO CARGADO: %s", n->guason.error), 20, alto - 56, 16, RED);

    if (n->modo_ajuste){
        DrawText("AJUSTE (el Guason no ataca): I/K: z  J/L: x  U/O: y | sin tecla: Guason | SHIFT: Batman | CTRL: camara | P: imprimir | TAB: salir",20, 70, 16, ORANGE);
        DrawText(TextFormat("Batman (%.2f, %.2f, %.2f) | Guason (%.2f, %.2f, %.2f) | Camara (offset %.2f, %.2f, %.2f)",n->base.x, n->base.y, n->base.z,n->joker_pos.x, n->joker_pos.y, n->joker_pos.z,n->cam_offset.x, n->cam_offset.y, n->cam_offset.z),20, 92, 16, ORANGE);
    }

    n1_dibujar_minimapa_vision(n, ancho);

    if (n->intro) n1_dibujar_intro(n, ancho, alto);
}
static inline void nivel1_destruir(Nivel1 *n){
    n1_vaciar_batarangs(n);
    n1_vaciar_proyectiles(n);
    descargar_objeto_3d(&n->batman);
    guason_destruir(&n->guason);
    // La ciudad pertenece a la cinematica: ella la libera
    UnloadShader(n->luz);
    entrada_destruir(&n->entrada);
}

#endif