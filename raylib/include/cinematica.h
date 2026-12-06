#ifndef CINEMATICA_H
#define CINEMATICA_H

#include "raylib.h"
#include "utilidades_3d.h"
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

typedef enum{ ESCENA_BATICUEVA_ALFRED = 0,ESCENA_BATIMOVIL_CIUDAD = 1, 
               ESCENA_BATIMOVIL_SIGUE = 2,ESCENA_GORDON_CALLE = 3
             } TipoEscenaCine;

typedef struct NodoEscena{
    TipoEscenaCine tipo;
    float tiempo_inicio;
    float tiempo_fin;
    Vector3 cam_ini;
    Vector3 cam_fin;
    Vector3 mira_ini;
    Vector3 mira_fin;
    float fovy;
    const char *dialogo;
    struct NodoEscena *anterior;
    struct NodoEscena *siguiente;
} NodoEscena;

// Que se esta editando en el modo ajuste (teclas 1 a 7)
typedef enum{ AJ_ESCENARIO = 0, AJ_BATMAN, AJ_ALFRED, AJ_BATIMOVIL, AJ_GORDON,
               AJ_CAMARA, AJ_MIRA, AJ_TOTAL
             } ObjetivoAjuste;

#define MAX_PUNTOS_RUTA 32

typedef struct {
    NodoEscena *cabeza;
    NodoEscena *cola;
    NodoEscena *actual;

    float tiempo_global;
    float duracion_total;
    bool pausada;
    bool terminada;

    // Ayudas de calibracion
    bool modo_ajuste; // TAB: editar posiciones en vivo
    bool mostrar_grid; // G: mostrar u ocultar la cuadricula
    int objetivo; // ObjetivoAjuste
    Vector3 ruta_grabada[MAX_PUNTOS_RUTA];   // puntos de la ruta del Batimovil (tecla B)
    int n_grabada;

    bool alfred_visible; // Alfred aparece a mitad de la escena 1

    Objeto3D baticueva;
    Objeto3D ciudad_gotica;

    Objeto3D batman;
    Objeto3D alfred;
    Objeto3D batimovil;
    Objeto3D gordon;

    Shader luz; // Shader de iluminacion compartido por todos los modelos
    Shader luz_gordon; // Shader por zonas solo para Gordon

    Camera3D camara;
} Cinematica;

typedef struct {
    float t_ini, t_fin;
    const char *quien;
    const char *texto;
} LineaDialogo;

static const LineaDialogo DIALOGOS[] = {
    // Baticueva
    {  8.0f, 12.0f,"BATICOMPUTADORA","Alerta: llamada entrante del comisionado Gordon." },
    { 12.4f, 17.0f,"GORDON (RADIO)", "Batman, te necesito en la ciudad. Es urgente." },
    { 22.2f, 24.5f,"ALFRED","Su cena sigue en la mesa, amo Bruce." },
    { 24.7f, 26.8f,"BATMAN","Tendra que esperar, Alfred." },
    { 27.0f, 29.8f,"ALFRED","Como siempre. Cuidese alla afuera." },

    // Batimovil
    { 30.5f, 36.5f,"GOTICA","Batman parte en el Batimovil rumbo al encuentro con el comisionado Gordon." },
    { 50.0f, 53.8f,"GORDON (RADIO)","Batman, donde estas? Date prisa!" },
    { 54.2f, 57.8f,"BATMAN","Ya casi llego, Jim. Aguanta." },

    // Gordon
    { 60.0f, 63.5f,"GORDON","El Guason escapo. Y no vino solo." },
    { 63.6f, 67.5f,"GORDON","Libero a un monton de criminales por toda la ciudad." },
    { 67.6f, 71.5f,"GORDON","No puedes irte: tu limpias la mitad de Gotica, nosotros la otra." },
    { 71.6f, 75.0f,"GORDON","La policia no da abasto, estamos rebasados." },
    { 75.1f, 79.0f,"GORDON","Y lo peor: el Guason se volvio una cabeza gigante que lanza proyectiles." },
    { 79.5f, 83.0f,"BATMAN","Entendido, Jim. Yo me encargo." },
};

#define N_DIALOGOS ((int)(sizeof(DIALOGOS) / sizeof(DIALOGOS[0])))
#define LETRAS_POR_SEG 30.0f

static inline void dibujar_dialogos(Cinematica *cine, int ancho, int alto) {
    for (int i = 0; i < N_DIALOGOS; i++) {
        const LineaDialogo *d = &DIALOGOS[i];
        if (cine->tiempo_global < d->t_ini || cine->tiempo_global > d->t_fin) continue;

        int total = (int)TextLength(d->texto);
        int letras = (int)((cine->tiempo_global - d->t_ini) * LETRAS_POR_SEG);
        if (letras > total) letras = total;

        DrawRectangle(40, alto - 130, ancho - 80, 100, Fade(BLACK, 0.75f));
        DrawRectangleLines(40, alto - 130, ancho - 80, 100, GOLD);
        DrawText(d->quien, 60, alto - 120, 20, GOLD);
        DrawText(TextSubtext(d->texto, 0, letras), 60, alto - 90, 24, RAYWHITE);
        return;
    }
}

// Escena 1: Baticueva
// Duracion de la escena 1 (segundos). Todos los tiempos de abajo son segundos DENTRO de la escena.
#define S1_DURACION 30.0f
// Duracion total de la cinematica: la escena de Gordon es la ultima y absorbe el resto
#define DURACION_TOTAL 90.0f

// Pose del escenario en la baticueva (calibrada)
static const Vector3 S1_ESCENARIO_POS = {-3.20f,-6.90f,-3.60f};
static const float   S1_ESCENARIO_YAW = 347.4f;

// El escenario cambia de posicion durante la escena 1
static const Vector3 S1_ESCENARIO_POS_A = {6.70f,-6.95f,-5.50f };   // caminata de Batman
static const Vector3 S1_ESCENARIO_POS_B = {-3.55f,-6.95f,-3.30f };  // charla con Alfred
static const float   S1_CAMBIO_ESCENARIO_T = 17.2f;                 // segundo en que se cambia

// Recorrido de Batman: entra, observa la baticomputadora, baja la rampa, regresa y habla con Alfred.
// Entre dos claves la posicion es lineal y el giro es suave.
typedef struct { float t; Vector3 pos; float yaw; } ClaveBatman;
static const ClaveBatman S1_BATMAN_CLAVES[] = {
    // --- 1) Entra caminando por la izquierda (0 - 7.5 s)
    {  0.0f, { -5.35f,  0.55f, -1.95f },  76.5f },
    {  2.7f, { -2.45f,  0.55f, -1.95f },  76.5f },
    {  4.5f, { -0.50f,  0.55f, -1.95f },  76.5f },
    {  5.0f, {  0.00f,  0.50f, -1.95f },  76.5f },
    {  5.3f, {  0.30f,  0.35f, -1.95f },  76.5f },
    {  5.65f,{  0.65f,  0.10f, -1.95f },  76.5f },
    {  7.5f, {  2.75f,  0.10f, -1.95f },  76.5f },
    // --- 2) Se voltea y observa la baticomputadora (7.5 - 13.2 s)
    {  8.7f, {  2.75f,  0.10f, -1.95f }, 166.5f },
    { 13.2f, {  2.75f,  0.10f, -1.95f }, 166.5f },
    // --- 3) Se aleja hacia la derecha y baja (13.2 - 17.2 s)
    { 14.0f, {  2.95f,  0.10f, -1.95f },  72.0f },
    { 15.2f, {  4.30f,  0.10f, -1.95f },  72.0f },
    { 15.7f, {  4.80f,  0.10f, -1.95f },  72.0f },
    { 16.1f, {  5.20f, -0.35f, -1.95f },  72.0f },
    { 16.7f, {  5.75f, -0.70f, -1.95f },  72.0f },
    { 17.2f, {  5.75f, -0.70f, -1.95f }, -71.4f },
    // --- 4) Regresa al centro, se voltea hacia Alfred y charlan (17.2 - 30 s)
    { 21.0f, {  1.15f, -0.30f, -0.40f }, -71.4f },
    { 21.9f, {  1.15f, -0.30f, -0.40f },  66.0f },
    { 30.0f, {  1.15f, -0.30f, -0.40f },  66.0f }
};
#define N_S1_BATMAN_CLAVES ((int)(sizeof(S1_BATMAN_CLAVES) / sizeof(S1_BATMAN_CLAVES[0])))

// Alfred entra por la derecha mientras Batman regresa y se detiene a charlar
static const float S1_ALFRED_APARECE_T = 18.0f;
static const float S1_ALFRED_LLEGA_T = 22.0f;
static const float S1_ALFRED_X_INI = 6.61f; // fuera de camara
static const float S1_ALFRED_X_FIN = 3.21f;
static const float S1_ALFRED_Z = -1.50f;
static const float S1_ALFRED_Y = -0.65f; // altura de los pies de Alfred
static const float S1_ALFRED_YAW = -90.0f; // mira hacia Batman

// Escena 4: Gordon y Batman
static const Vector3 S4_BATMAN_POS = { -1.2f, 0.0f, 0.8f };
static const Vector3 S4_GORDON_POS = {  1.2f, 0.0f, 0.8f };
static const float S4_BATMAN_YAW = 90.0f;    // mira a Gordon
static const float S4_GORDON_YAW = -90.0f;   // mira a Batman
static const float S4_BATMAN_YAW_SALIDA = -90.0f;   // mira hacia donde se va (izquierda)
static const float S4_GORDON_YAW_SALIDA = 90.0f;    // mira hacia donde se va (derecha)
static const float S4_BATMAN_X_SALIDA = -6.5f;    // fuera de camara
static const float S4_GORDON_X_SALIDA = 6.5f;
static const float S4_GIRO_INI = 0.70f;    // fraccion de la escena: empiezan a voltearse
static const float S4_GIRO_FIN = 0.78f;
static const float S4_SALE_INI = 0.78f;    // empiezan a caminar
static const float S4_SALE_FIN = 1.00f;    // ya salieron

// Escenas 2 y 3
static const Vector3 RUTA_BATIMOVIL[] = {{-4.0f, 0.0f, 1.2f}, {4.0f, 0.0f, 1.2f} };
#define N_RUTA_BATIMOVIL ((int)(sizeof(RUTA_BATIMOVIL) / sizeof(RUTA_BATIMOVIL[0])))

static const float BATIMOVIL_YAW_EXTRA = 0.0f;   // corrige si el modelo "mira" hacia otro lado
static const float CAM_SIGUE_DIST = 7.0f;   // distancia de la camara detras del auto
static const float CAM_SIGUE_ALTURA = 3.0f;   // altura de la camara
static const float SIGUE_MEZCLA = 0.25f;  // escena 3: fraccion en que la camara pasa de su pose inicial a seguir al auto
static const float T_AUTO_INI = S1_DURACION;          // el auto arranca al terminar la baticueva
static const float T_AUTO_FIN = S1_DURACION + 28.0f;  // el auto llega junto a la patrulla

static inline float suavizar(float u) {
    u = Clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

// Interpola angulos en grados por el camino mas corto
static inline float lerp_angulo(float a, float b, float u){
    float d = fmodf(b - a, 360.0f);
    if (d > 180.0f) d -= 360.0f;
    if (d < -180.0f) d += 360.0f;
    return a + d * u;
}
// Pose de Batman en la baticueva a los t segundos de la escena. Devuelve true si esta caminando.
static inline bool muestrear_batman_s1(float t, Vector3 *pos, float *yaw){
    int n = N_S1_BATMAN_CLAVES;
    if (t <= S1_BATMAN_CLAVES[0].t) {
        *pos = S1_BATMAN_CLAVES[0].pos;
        *yaw = S1_BATMAN_CLAVES[0].yaw;
        return false;
    }
    for (int i = 0; i < n - 1; i++) {
        const ClaveBatman *a = &S1_BATMAN_CLAVES[i];
        const ClaveBatman *b = &S1_BATMAN_CLAVES[i + 1];
        if (t <= b->t) {
            float dur = b->t - a->t;
            float u = (dur > 0.0001f) ? (t - a->t) / dur : 1.0f;
            u = Clamp(u, 0.0f, 1.0f);
            *pos = Vector3Lerp(a->pos, b->pos, u);
            *yaw = lerp_angulo(a->yaw, b->yaw, suavizar(u));
            return Vector3Distance(a->pos, b->pos) > 0.01f;
        }
    }
    *pos = S1_BATMAN_CLAVES[n - 1].pos;
    *yaw = S1_BATMAN_CLAVES[n - 1].yaw;
    return false;
}
static inline bool escena_con_batimovil(TipoEscenaCine tipo){
    return (tipo == ESCENA_BATIMOVIL_CIUDAD || tipo == ESCENA_BATIMOVIL_SIGUE);
}

// Posicion y rumbo (grados) sobre la ruta; p va de 0 a 1
static inline void muestrear_ruta(float p, Vector3 *pos, float *yaw_deg){
    int n = N_RUTA_BATIMOVIL;
    *pos = RUTA_BATIMOVIL[0];
    *yaw_deg = 90.0f;
    if (n < 2) return;

    float total = 0.0f;
    for (int i = 0; i < n - 1; i++) 
        total += Vector3Distance(RUTA_BATIMOVIL[i], RUTA_BATIMOVIL[i + 1]);
    
    if (total < 0.0001f) return;

    float d = Clamp(p, 0.0f, 1.0f) * total;
    float acum = 0.0f;
    for (int i = 0; i < n - 1; i++) {
        Vector3 a = RUTA_BATIMOVIL[i];
        Vector3 b = RUTA_BATIMOVIL[i + 1];
        float len = Vector3Distance(a, b);
        if (d <= acum + len || i == n - 2) {
            float u = (len > 0.0001f) ? (d - acum) / len : 0.0f;
            u = Clamp(u, 0.0f, 1.0f);
            *pos = Vector3Lerp(a, b, u);
            *yaw_deg = atan2f(b.x - a.x, b.z - a.z) * RAD2DEG;
            return;
        }
        acum += len;
    }
}

// Numero de la escena actual (1..total) segun su posicion en la lista
static inline int indice_escena(const Cinematica *cine, int *total){
    int idx = 0, n = 0, i = 0;
    for (NodoEscena *e = cine->cabeza; e != NULL; e = e->siguiente){
        i++;
        n++;
        if (e == cine->actual) idx = i;
    }
    if (total != NULL) *total = n;
    return idx;
}
static inline void agregar_escena_cine(Cinematica *cine, NodoEscena datos){
    NodoEscena *nuevo = (NodoEscena *)malloc(sizeof(NodoEscena));
    if (nuevo == NULL) return;

    *nuevo = datos;
    nuevo->anterior = NULL;
    nuevo->siguiente = NULL;

    if (cine->cabeza == NULL) {
        cine->cabeza = nuevo;
        cine->cola = nuevo;
        cine->actual = nuevo;
    } 
    else {
        nuevo->anterior = cine->cola;
        cine->cola->siguiente = nuevo;
        cine->cola = nuevo;
    }
}
static inline void reiniciar_cinematica(Cinematica *cine){
    cine->tiempo_global = 0.0f;
    cine->pausada = false;
    cine->terminada = false;
    cine->actual = cine->cabeza;
}
static inline void ir_escena_siguiente(Cinematica *cine){
    if (cine->actual != NULL && cine->actual->siguiente != NULL){
        cine->actual = cine->actual->siguiente;
        cine->tiempo_global = cine->actual->tiempo_inicio;
        cine->terminada = false;
    }
}
static inline void ir_escena_anterior(Cinematica *cine){
    if (cine->actual != NULL && cine->actual->anterior != NULL) {
        cine->actual = cine->actual->anterior;
        cine->tiempo_global = cine->actual->tiempo_inicio;
        cine->terminada = false;
    } else if (cine->cabeza != NULL) {
        cine->actual = cine->cabeza;
        cine->tiempo_global = 0.0f;
        cine->terminada = false;
    }
}
static inline Cinematica crear_cinematica(void){
    Cinematica cine = { 0 };
    cine.duracion_total = DURACION_TOTAL;
    cine.mostrar_grid = true;
    cine.alfred_visible = true;

    // ---------------- Escenarios ----------------
    // IMPORTANTE: si ya calibraste la baticueva y la ciudad, conserva TUS valores
    // de posicion y escala en las lineas siguientes.
    cine.baticueva = cargar_objeto_3d("assets/Escenario/the_batcave.glb", 24.0f, true, (Color){ 65, 72, 88, 255 });
    cine.baticueva.posicion = S1_ESCENARIO_POS;
    cine.baticueva.rotacion_y = S1_ESCENARIO_YAW;

    cine.ciudad_gotica = cargar_objeto_3d("assets/Escenario/gotham_by_night.glb", 28.0f, true, (Color){ 55, 62, 78, 255 });
    cine.ciudad_gotica.posicion = (Vector3){ 2.30f, -1.10f, 5.45f };
    cine.ciudad_gotica.rotacion_y = 0.0f;
    cine.ciudad_gotica.escala = 1.000f;

    // ---------------- Personajes y batimovil ----------------
    const char *ruta_batman =
        "assets/personajes/batman/source/Xbox 360 - Batman_ Arkham Asylum - Heroes - Batman (Armored)/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured.obj";

    cine.batman = cargar_objeto_3d(ruta_batman, 2.0f, false, (Color){ 110, 115, 130, 255 });
    cine.alfred = cargar_objeto_3d("assets/personajes/alfred/alfred_pennyworth_batman_arkham_knight.glb", 1.9f, false, (Color){ 120, 120, 130, 255 });
    cine.batimovil = cargar_objeto_3d("assets/personajes/batimovil/chris_nolan_batmovil.glb", 4.5f, true, (Color){ 90, 95, 110, 255 });
    cine.gordon = cargar_objeto_3d("assets/personajes/james_gordon/detective.glb", 1.95f, false, (Color){ 95, 100, 112, 255 });

    // Iluminacion simple y diagnostico de materiales
    cine.luz = crear_shader_luz();
    aplicar_shader_objeto(&cine.baticueva, cine.luz);
    aplicar_shader_objeto(&cine.ciudad_gotica, cine.luz);
    aplicar_shader_objeto(&cine.batman, cine.luz);
    aplicar_shader_objeto(&cine.alfred, cine.luz);
    aplicar_shader_objeto(&cine.batimovil, cine.luz);
    // Gordon no trae colores utilizables: se pinta por zonas (zapatos, pantalon, gabardina, cara, sombrero)
    cine.luz_gordon = crear_shader_zonas(cine.gordon.modelo);
    aplicar_shader_objeto(&cine.gordon, cine.luz_gordon);
    imprimir_materiales("GORDON", cine.gordon.modelo);

    cine.camara = (Camera3D){
        .position = { 0.0f, 2.2f, 6.5f },
        .target = { 0.0f, 1.1f, 0.5f },
        .up = { 0.0f, 1.0f, 0.0f },
        .fovy = 45.0f,
        .projection = CAMERA_PERSPECTIVE
    };

    // Escena 1: baticueva (0 - 30 s)
    agregar_escena_cine(&cine, (NodoEscena){
        .tipo = ESCENA_BATICUEVA_ALFRED,
        .tiempo_inicio = 0.0f,
        .tiempo_fin = S1_DURACION,
        .cam_ini = { 0.0f, 2.1f, 5.8f },
        .cam_fin = { 0.0f, 2.1f, 5.2f },
        .mira_ini = { 0.0f, 1.0f, 0.5f },
        .mira_fin = { 0.0f, 1.0f, 0.5f },
        .fovy = 45.0f,
        .dialogo = "Baticueva: Batman entra, revisa la baticomputadora y conversa brevemente con Alfred antes de partir."
    });

    // Escena 2: camara fija, el Batimovil sale por la calle (30 - 44 s)
    agregar_escena_cine(&cine, (NodoEscena){
        .tipo = ESCENA_BATIMOVIL_CIUDAD,
        .tiempo_inicio = T_AUTO_INI,
        .tiempo_fin = T_AUTO_INI + 14.0f,
        .cam_ini = { 0.0f, 2.4f, 7.5f },
        .cam_fin = { 0.0f, 2.4f, 7.5f },
        .mira_ini = { 0.0f, 1.1f, 0.5f },
        .mira_fin = { 0.0f, 1.1f, 0.5f },
        .fovy = 45.0f,
        .dialogo = "Gotica: El Batimovil cruza la ciudad."
    });

    // Escena 2b: camara que sigue al Batimovil en la vuelta (44 - 58 s)
    agregar_escena_cine(&cine, (NodoEscena){
        .tipo = ESCENA_BATIMOVIL_SIGUE,
        .tiempo_inicio = T_AUTO_INI + 14.0f,
        .tiempo_fin = T_AUTO_FIN,
        .cam_ini = { -6.97f, 3.00f, 1.20f },    // pose inicial de la camara
        .mira_ini = { 0.03f, 1.00f, 1.20f },
        .fovy = 50.0f,
        .dialogo = "Gotica: El Batimovil toma la curva y llega junto a la patrulla."
    });

    // Escena 3: Gordon (58 - 90 s)
    agregar_escena_cine(&cine, (NodoEscena){
        .tipo = ESCENA_GORDON_CALLE,
        .tiempo_inicio = T_AUTO_FIN,
        .tiempo_fin = DURACION_TOTAL,
        .cam_ini = { 0.00f, 2.10f, 5.50f },
        .cam_fin = { 0.00f, 2.10f, 5.00f },
        .mira_ini = { 0.00f, 1.00f, 0.50f },
        .mira_fin = { 0.00f, 1.00f, 0.50f },
        .fovy = 45.0f,
        .dialogo = "Gotica: Batman se detiene con Gordon y hablan sobre la situacion en la ciudad."
    });

    reiniciar_cinematica(&cine);
    return cine;
}

// Escenario que corresponde a la escena actual
static inline Objeto3D *escenario_actual(Cinematica *cine){
    if (cine->actual == NULL) return NULL;
    return (cine->actual->tipo == ESCENA_BATICUEVA_ALFRED) ? &cine->baticueva : &cine->ciudad_gotica;
}
static inline Objeto3D *objeto_objetivo(Cinematica *cine){
    switch (cine->objetivo) {
        case AJ_ESCENARIO: return escenario_actual(cine);
        case AJ_BATMAN:    return &cine->batman;
        case AJ_ALFRED:    return &cine->alfred;
        case AJ_BATIMOVIL: return &cine->batimovil;
        case AJ_GORDON:    return &cine->gordon;
        default:           return NULL;
    }
}
static inline const char *nombre_objetivo(int objetivo){
    static const char *nombres[AJ_TOTAL] = {
        "ESCENARIO", "BATMAN", "ALFRED", "BATIMOVIL", "GORDON", "CAMARA (posicion)", "CAMARA (mira)"
    };
    return (objetivo >= 0 && objetivo < AJ_TOTAL) ? nombres[objetivo] : "?";
}

// Modo de calibracion (TAB). Con el tiempo detenido, mueve lo que elijas, con esto se editaban
// las escenas
static inline void ajustar_en_vivo(Cinematica *cine, float dt){
    if (IsKeyPressed(KEY_TAB)) cine->modo_ajuste = !cine->modo_ajuste;
    if (IsKeyPressed(KEY_G)) cine->mostrar_grid = !cine->mostrar_grid;
    if (!cine->modo_ajuste) return;

    if (IsKeyPressed(KEY_ONE))   cine->objetivo = AJ_ESCENARIO;
    if (IsKeyPressed(KEY_TWO))   cine->objetivo = AJ_BATMAN;
    if (IsKeyPressed(KEY_THREE)) cine->objetivo = AJ_ALFRED;
    if (IsKeyPressed(KEY_FOUR))  cine->objetivo = AJ_BATIMOVIL;
    if (IsKeyPressed(KEY_FIVE))  cine->objetivo = AJ_GORDON;
    if (IsKeyPressed(KEY_SIX))   cine->objetivo = AJ_CAMARA;
    if (IsKeyPressed(KEY_SEVEN)) cine->objetivo = AJ_MIRA;

    bool rapido = IsKeyDown(KEY_LEFT_SHIFT);
    float v = (rapido ? 12.0f : 3.0f) * dt;

    Objeto3D *obj = objeto_objetivo(cine);
    Vector3 *pv = NULL;
    if (cine->objetivo == AJ_CAMARA) pv = &cine->camara.position;
    if (cine->objetivo == AJ_MIRA)   pv = &cine->camara.target;
    if (obj != NULL && !obj->cargado) return;
    if (obj != NULL) pv = &obj->posicion;
    if (pv == NULL) return;

    if (IsKeyDown(KEY_I)) pv->y += v;
    if (IsKeyDown(KEY_K)) pv->y -= v;
    if (IsKeyDown(KEY_J)) pv->x -= v;
    if (IsKeyDown(KEY_L)) pv->x += v;
    if (IsKeyDown(KEY_U)) pv->z -= v;
    if (IsKeyDown(KEY_O)) pv->z += v;

    if (obj != NULL) {
        float g = (rapido ? 270.0f : 90.0f) * dt;
        if (IsKeyDown(KEY_Q)) obj->rotacion_y -= g;
        if (IsKeyDown(KEY_E)) obj->rotacion_y += g;

        float f = rapido ? 2.5f : 0.8f;
        if (IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD)) obj->escala *= (1.0f + f * dt);
        if (IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT)) {
            obj->escala /= (1.0f + f * dt);
            if (obj->escala < 0.05f) obj->escala = 0.05f;
        }
    }

    // Grabar la ruta del Batimovil punto por punto
    if (cine->objetivo == AJ_BATIMOVIL){
        if (IsKeyPressed(KEY_B) && cine->n_grabada < MAX_PUNTOS_RUTA){
            cine->ruta_grabada[cine->n_grabada++] = cine->batimovil.posicion;
            printf("[RUTA] Punto %d guardado: (%.2f, %.2f, %.2f)\n", cine->n_grabada,
                   cine->batimovil.posicion.x, cine->batimovil.posicion.y, cine->batimovil.posicion.z);
        }
        if (IsKeyPressed(KEY_V)){
            cine->n_grabada = 0;
            printf("[RUTA] Puntos borrados\n");
        }
    }

    if (IsKeyPressed(KEY_ENTER)) {
        int total = 0;
        int idx = indice_escena(cine, &total);
        float t = 0.0f;
        if (cine->actual != NULL){
            float dur = cine->actual->tiempo_fin - cine->actual->tiempo_inicio;
            if (dur > 0.0001f) t = (cine->tiempo_global - cine->actual->tiempo_inicio) / dur;
        }
        printf("\n[POSE] escena %d/%d | tiempo %.1f s | avance de la escena %.2f | objetivo: %s\n",
               idx, total, cine->tiempo_global, t, nombre_objetivo(cine->objetivo));

        if (obj != NULL){
            printf("    posicion = { %.2ff, %.2ff, %.2ff }  rotacion_y = %.1ff  escala = %.3ff\n",
                   obj->posicion.x, obj->posicion.y, obj->posicion.z, obj->rotacion_y, obj->escala);
        }
        printf("    camara.position = { %.2ff, %.2ff, %.2ff }  camara.target = { %.2ff, %.2ff, %.2ff }\n",
               cine->camara.position.x, cine->camara.position.y, cine->camara.position.z,
               cine->camara.target.x, cine->camara.target.y, cine->camara.target.z);

        if (cine->objetivo == AJ_BATIMOVIL && cine->n_grabada > 0) {
            printf("    // Ruta grabada (pegala en RUTA_BATIMOVIL):\n");
            printf("    static const Vector3 RUTA_BATIMOVIL[] = {\n");
            for (int i = 0; i < cine->n_grabada; i++) {
                printf("        { %.2ff, %.2ff, %.2ff }%s\n",
                       cine->ruta_grabada[i].x, cine->ruta_grabada[i].y, cine->ruta_grabada[i].z,
                       (i < cine->n_grabada - 1) ? "," : "");
            }
            printf("    };\n");
        }
        printf("\n");
    }
}
static inline void actualizar_cinematica(Cinematica *cine, float dt, bool *volver_menu){
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        *volver_menu = true;
        return;
    }
    if (IsKeyPressed(KEY_R)) reiniciar_cinematica(cine);
    if (IsKeyPressed(KEY_P)) cine->pausada = !cine->pausada;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) ir_escena_siguiente(cine);
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) ir_escena_anterior(cine);

    ajustar_en_vivo(cine, dt);

    // En modo ajuste el tiempo se detiene para no cambiar de escena mientras se calibra
    if (!cine->pausada && !cine->modo_ajuste && !cine->terminada && cine->actual != NULL){
        cine->tiempo_global += dt;
        if (cine->tiempo_global >= cine->duracion_total) {
            cine->tiempo_global = cine->duracion_total;
            cine->terminada = true;
        }
        while (cine->actual->siguiente != NULL && cine->tiempo_global > cine->actual->tiempo_fin) {
            cine->actual = cine->actual->siguiente;
        }
        while (cine->actual->anterior != NULL && cine->tiempo_global < cine->actual->tiempo_inicio) {
            cine->actual = cine->actual->anterior;
        }
    }

    if (cine->actual == NULL) return;

    // En modo ajuste nada se recoloca solo lo se que mueva se queda donde se haya movido
    if (cine->modo_ajuste){
        cine->alfred_visible = true;
        return;
    }

    NodoEscena *esc = cine->actual;
    float dur_tramo = esc->tiempo_fin - esc->tiempo_inicio;
    float t = 0.0f;
    if (dur_tramo > 0.0001f){
        t = (cine->tiempo_global - esc->tiempo_inicio) / dur_tramo;
        t = Clamp(t, 0.0f, 1.0f);
    }

    cine->alfred_visible = true;

    if (esc->tipo == ESCENA_BATICUEVA_ALFRED){
        cine->camara.position = Vector3Lerp(esc->cam_ini, esc->cam_fin, t);
        cine->camara.target = Vector3Lerp(esc->mira_ini, esc->mira_fin, t);
        cine->camara.fovy = esc->fovy;

        // Tiempo en segundos dentro de la escena (la escena dura S1_DURACION)
        float ts = cine->tiempo_global - esc->tiempo_inicio;

        // Escenario en dos posiciones: caminata de Batman y charla con Alfred
        cine->baticueva.posicion = (ts < S1_CAMBIO_ESCENARIO_T) ? S1_ESCENARIO_POS_A : S1_ESCENARIO_POS_B;

        // Batman: entra, observa la baticomputadora y charla con Alfred
        Vector3 pos_b;
        float yaw_b;
        bool camina = muestrear_batman_s1(ts, &pos_b, &yaw_b);
        if (camina) pos_b.y += fabsf(sinf(cine->tiempo_global * 9.0f)) * 0.04f;   // pasito al caminar
        cine->batman.posicion = pos_b;
        cine->batman.rotacion_y = yaw_b;

        // Alfred entra por la derecha y camina hacia Batman
        float avance = Clamp((ts - S1_ALFRED_APARECE_T) / (S1_ALFRED_LLEGA_T - S1_ALFRED_APARECE_T), 0.0f, 1.0f);
        cine->alfred.posicion = (Vector3){ Lerp(S1_ALFRED_X_INI, S1_ALFRED_X_FIN, avance), S1_ALFRED_Y, S1_ALFRED_Z };
        if (avance > 0.0f && avance < 1.0f) cine->alfred.posicion.y += fabsf(sinf(cine->tiempo_global * 9.0f)) * 0.03f;
        cine->alfred.rotacion_y = S1_ALFRED_YAW;
        cine->alfred_visible = (ts >= S1_ALFRED_APARECE_T);

    } 
    else if (escena_con_batimovil(esc->tipo)){
        // El auto avanza por la ruta durante las dos escenas (40 a 68 s)
        float p = (cine->tiempo_global - T_AUTO_INI) / (T_AUTO_FIN - T_AUTO_INI);
        p = Clamp(p, 0.0f, 1.0f);

        Vector3 pos;
        float yaw_ruta;
        muestrear_ruta(p, &pos, &yaw_ruta);

        float objetivo_yaw = yaw_ruta + BATIMOVIL_YAW_EXTRA;
        if(p <= 0.001f){
            cine->batimovil.rotacion_y = objetivo_yaw;
        } 
        else{
            float k = 1.0f - expf(-6.0f * dt);   // giro suave en las curvas
            cine->batimovil.rotacion_y = lerp_angulo(cine->batimovil.rotacion_y, objetivo_yaw, k);
        }
        cine->batimovil.posicion = pos;

        if (esc->tipo == ESCENA_BATIMOVIL_CIUDAD) {
            cine->camara.position = Vector3Lerp(esc->cam_ini, esc->cam_fin, t);
            cine->camara.target = Vector3Lerp(esc->mira_ini, esc->mira_fin, t);
        } 
        else{
            // Camara de seguimiento: detras y arriba del auto, mirandolo
            float rumbo = (cine->batimovil.rotacion_y - BATIMOVIL_YAW_EXTRA) * DEG2RAD;
            Vector3 adelante = { sinf(rumbo), 0.0f, cosf(rumbo) };
            Vector3 cam_sigue = {
                pos.x - adelante.x * CAM_SIGUE_DIST,
                pos.y + CAM_SIGUE_ALTURA,
                pos.z - adelante.z * CAM_SIGUE_DIST
            };
            Vector3 mira_sigue = { pos.x, pos.y + 1.0f, pos.z };

            // Empieza en la pose definida (cam_ini / mira_ini) y pasa suavemente a seguir al auto
            float mezcla = suavizar(t / SIGUE_MEZCLA);
            cine->camara.position = Vector3Lerp(esc->cam_ini, cam_sigue, mezcla);
            cine->camara.target = Vector3Lerp(esc->mira_ini, mira_sigue, mezcla);
        }
        cine->camara.fovy = esc->fovy;

    } 
    else if(esc->tipo == ESCENA_GORDON_CALLE){
        cine->camara.position = Vector3Lerp(esc->cam_ini, esc->cam_fin, t);
        cine->camara.target = Vector3Lerp(esc->mira_ini, esc->mira_fin, t);
        cine->camara.fovy = esc->fovy;

        // Conversan; luego se dan la media vuelta y salen caminando por lados opuestos
        float giro = suavizar((t - S4_GIRO_INI) / (S4_GIRO_FIN - S4_GIRO_INI));
        float sale = Clamp((t - S4_SALE_INI) / (S4_SALE_FIN - S4_SALE_INI), 0.0f, 1.0f);

        cine->batman.rotacion_y = lerp_angulo(S4_BATMAN_YAW, S4_BATMAN_YAW_SALIDA, giro);
        cine->gordon.rotacion_y = lerp_angulo(S4_GORDON_YAW, S4_GORDON_YAW_SALIDA, giro);

        cine->batman.posicion = S4_BATMAN_POS;
        cine->gordon.posicion = S4_GORDON_POS;
        cine->batman.posicion.x = Lerp(S4_BATMAN_POS.x, S4_BATMAN_X_SALIDA, sale);
        cine->gordon.posicion.x = Lerp(S4_GORDON_POS.x, S4_GORDON_X_SALIDA, sale);

        // Pequeño rebote al caminar (los modelos no tienen animacion propia)
        if(sale > 0.0f && sale < 1.0f){
            float rebote = fabsf(sinf(cine->tiempo_global * 9.0f)) * 0.04f;
            cine->batman.posicion.y += rebote;
            cine->gordon.posicion.y += rebote;
        }
    }
}
static inline void dibujar_cinematica(Cinematica *cine, int ancho, int alto) {
    (void)ancho;
    ClearBackground((Color){ 10, 12, 20, 255 });

    BeginMode3D(cine->camara);
        if (cine->actual != NULL) {
            if (cine->actual->tipo == ESCENA_BATICUEVA_ALFRED) {
                dibujar_objeto_3d(&cine->baticueva);
                dibujar_objeto_3d(&cine->batman);
                if (cine->alfred_visible) dibujar_objeto_3d(&cine->alfred);
            } else if (escena_con_batimovil(cine->actual->tipo)) {
                dibujar_objeto_3d(&cine->ciudad_gotica);
                dibujar_objeto_3d(&cine->batimovil);
            } else if (cine->actual->tipo == ESCENA_GORDON_CALLE) {
                dibujar_objeto_3d(&cine->ciudad_gotica);
                dibujar_objeto_3d(&cine->batman);
                dibujar_objeto_3d(&cine->gordon);
            }
        }
        if (cine->mostrar_grid && cine->modo_ajuste) DrawGrid(20, 1.0f);

        // En modo ajuste, marca los puntos grabados de la ruta
        if (cine->modo_ajuste) {
            for (int i = 0; i < cine->n_grabada; i++) {
                DrawSphere(cine->ruta_grabada[i], 0.15f, RED);
                if (i > 0) DrawLine3D(cine->ruta_grabada[i - 1], cine->ruta_grabada[i], YELLOW);
            }
        }
    EndMode3D();

    int seg_actual = (int)cine->tiempo_global;
    int seg_total = (int)cine->duracion_total;
    int total_escenas = 0;
    int num_escena = indice_escena(cine, &total_escenas);
    if (num_escena < 1) num_escena = 1;

    DrawText(TextFormat("CINEMATICA: %02d:%02d / %02d:%02d | Escena %d/%d | %s",
                        seg_actual / 60, seg_actual % 60,
                        seg_total / 60, seg_total % 60,
                        num_escena, total_escenas,
                        cine->modo_ajuste ? "AJUSTE" :
                        (cine->pausada ? "PAUSADA" : (cine->terminada ? "FIN" : "REPRODUCIENDO"))),
             20, 20, 18, GOLD);
    DrawText("R: Reiniciar | A/D: Escenas | P: Pausa | G: Grid | TAB: Modo ajuste | ESC: Menu",
             20, 44, 16, RAYWHITE);

    if (cine->modo_ajuste) {
        Objeto3D *obj = objeto_objetivo(cine);
        if (obj != NULL) {
            DrawText(TextFormat("AJUSTE [%s] pos (%.2f, %.2f, %.2f) | giro %.0f | escala %.3f",
                                nombre_objetivo(cine->objetivo),
                                obj->posicion.x, obj->posicion.y, obj->posicion.z,
                                obj->rotacion_y, obj->escala),
                     20, 68, 16, SKYBLUE);
        } else {
            Vector3 v = (cine->objetivo == AJ_CAMARA) ? cine->camara.position : cine->camara.target;
            DrawText(TextFormat("AJUSTE [%s] (%.2f, %.2f, %.2f)",
                                nombre_objetivo(cine->objetivo), v.x, v.y, v.z),
                     20, 68, 16, SKYBLUE);
        }
        DrawText("1 Escenario 2 Batman 3 Alfred 4 Batimovil 5 Gordon 6 Camara 7 Mira | I/K: Y  J/L: X  U/O: Z  Q/E: girar  +/-: escala",
                 20, 90, 16, SKYBLUE);
        DrawText(TextFormat("SHIFT: rapido | B: guardar punto de ruta (%d) | V: borrar puntos | ENTER: imprimir valores",
                            cine->n_grabada),
                 20, 112, 16, SKYBLUE);
    }

   dibujar_dialogos(cine,ancho,alto);
}
static inline void destruir_cinematica(Cinematica *cine) {
    NodoEscena *actual = cine->cabeza;
    while (actual != NULL) {
        NodoEscena *sig = actual->siguiente;
        free(actual);
        actual = sig;
    }
    cine->cabeza = NULL;
    cine->cola = NULL;
    cine->actual = NULL;

    descargar_objeto_3d(&cine->baticueva);
    descargar_objeto_3d(&cine->ciudad_gotica);
    descargar_objeto_3d(&cine->batman);
    descargar_objeto_3d(&cine->alfred);
    descargar_objeto_3d(&cine->batimovil);
    descargar_objeto_3d(&cine->gordon);

    UnloadShader(cine->luz);
    UnloadShader(cine->luz_gordon);
}

#endif