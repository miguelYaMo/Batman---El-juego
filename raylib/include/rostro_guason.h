#ifndef ROSTRO_GUASON_H
#define ROSTRO_GUASON_H

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define GU_NUM_PUNTOS 478
#define GU_NUM_EXPRESIONES 4
#define GU_ALTO_OBJETIVO 8.0f  // alto del rostro en el mundo
#define GU_DURACION_ANIM 0.35f // segundos que tarda en cambiar de expresion

// Colores
#define GU_COLOR_PIEL ((Color){240,240,235,255})   // blanco payaso
#define GU_COLOR_LABIOS ((Color){200,20,35,255}) // rojo
#define GU_COLOR_NARIZ ((Color){240,240, 235,255})  // pon rojo aqui si quieres nariz de payaso
#define GU_COLOR_CEJA ((Color){25,22,28,255})
#define GU_COLOR_IRIS ((Color){20,20,24,255})
#define GU_COLOR_OJO ((Color){225,225,215,255})   // el ojo abierto (lo que rodea al iris)
#define GU_COLOR_SOMBRA ((Color){ 70,45,95,255}) // maquillaje alrededor de los ojos
#define GU_COLOR_CABELLO ((Color){ 60,170,70,255})  // verde
#define GU_SOMBRA_OJOS 1                               // 0 = sin sombra alrededor de los ojos

// Elipse para encontrar los labios 
#define GU_RX_SUP 40.0f
#define GU_RY_SUP 12.0f
#define GU_RX_INF 32.0f
#define GU_RY_INF 10.5f

#define GU_CABELLO_H_MIN  0.72f

typedef enum {GU_FELIZ = 0, GU_SERIO = 1, GU_ENOJADO = 2, GU_TRISTE = 3} ExpresionGuason;

// Marcas de cada punto segun su etiqueta del .dom
enum {GU_M_LABIOS = 1,GU_M_NARIZ = 2,GU_M_OJO = 4,GU_M_IRIS = 8,GU_M_CEJA = 16,GU_M_CONTORNO = 32};

typedef struct {
    float x, y, z;
    char parte[32];
}PuntoRostro;

typedef struct {
    int id_p1, id_p2, id_p3;
}TrianguloRostro;

typedef struct {
    bool cargado;
    bool con_cabello;
    char error[200];                   

    PuntoRostro crudo[GU_NUM_PUNTOS];
    unsigned char marca[GU_NUM_PUNTOS];
    bool es_labio[GU_NUM_PUNTOS];
    float rx_sup, ry_sup, rx_inf, ry_inf;

    Vector3 centro_crudo;
    float escala_norm;

    // Expresiones ya normalizadas, animacion y pose actual
    Vector3 expresiones[GU_NUM_EXPRESIONES][GU_NUM_PUNTOS];
    Vector3 origen[GU_NUM_PUNTOS];
    Vector3 actual[GU_NUM_PUNTOS];
    int destino;
    float t;
    bool animando;

    TrianguloRostro *triangulos;
    int num_triangulos;

    int id_cabello[GU_NUM_PUNTOS];     // puntos de donde sale una pua de cabello
    int n_cabello;

    Model modelo;                      // malla sin indices: 3 vertices por triangulo, color por vertice
} Guason;

// Lectura de archivos
static inline unsigned char gu_marca_de_parte(const char *parte){
    unsigned char m = 0;
    if (strstr(parte, "labios"))   
        m |= GU_M_LABIOS;
    if (strstr(parte, "nariz"))    
        m |= GU_M_NARIZ;
    if (strstr(parte, "ojo"))      
        m |= GU_M_OJO;
    if (strstr(parte, "iris"))     
        m |= GU_M_IRIS;
    if (strstr(parte, "ceja"))     
        m |= GU_M_CEJA;
    if (strstr(parte, "contorno")) 
        m |= GU_M_CONTORNO;
    return m;
}

// Devuelve cuantos puntos leyo (deben ser GU_NUM_PUNTOS) o -1 si no pudo abrir el archivo
static inline int gu_leer_dom(PuntoRostro *puntos, const char *ruta){
    FILE *arch = fopen(ruta, "r");
    if (arch == NULL) return -1;

    char linea[150];
    int n = 0;
    while (n < GU_NUM_PUNTOS && fgets(linea, sizeof(linea), arch)) {
        PuntoRostro *p = &puntos[n];
        if (sscanf(linea, "%f,%f,%f |%31s", &p->x, &p->y, &p->z, p->parte) == 4) n++;
    }
    fclose(arch);
    return n;
}

// Devuelve cuantos triangulos validos leyo (o -1). Descarta los que apuntan a puntos que no existen.
static inline int gu_leer_tri(TrianguloRostro **triangulos, const char *ruta){
    FILE *arch = fopen(ruta, "r");
    if (arch == NULL) return -1;

    char linea[150];
    int total = 0;
    if (fgets(linea, sizeof(linea), arch) == NULL || sscanf(linea, "TRI %d", &total) != 1 || total <= 0) {
        fclose(arch);
        return -1;
    }

    TrianguloRostro *tri = (TrianguloRostro *)malloc(sizeof(TrianguloRostro) * total);
    if (tri == NULL) {
        fclose(arch);
        return -1;
    }

    int i = 0;
    while (i < total && fgets(linea, sizeof(linea), arch)) {
        TrianguloRostro t;
        if (sscanf(linea, "%d,%d,%d", &t.id_p1, &t.id_p2, &t.id_p3) != 3) continue;
        if (t.id_p1 < 0 || t.id_p1 >= GU_NUM_PUNTOS) continue;
        if (t.id_p2 < 0 || t.id_p2 >= GU_NUM_PUNTOS) continue;
        if (t.id_p3 < 0 || t.id_p3 >= GU_NUM_PUNTOS) continue;
        tri[i++] = t;
    }
    fclose(arch);
    *triangulos = tri;
    return i;
}


static int gu_comparar_float(const void *a, const void *b){
    float fa = *(const float *)a;
    float fb = *(const float *)b;
    return (fa > fb) - (fa < fb);
}
static inline float gu_mediana_arreglo(float *v, int n){
    if (n == 0) return 0.0f;
    qsort(v, n, sizeof(float), gu_comparar_float);
    if (n % 2 == 1) return v[n / 2];                       // cantidad impar: valor central
    return (v[n / 2 - 1] + v[n / 2]) / 2.0f;               // cantidad par: promedio de los dos centrales
}

static inline void gu_marcar_labios(Guason *g){
    float lx[GU_NUM_PUNTOS], ly[GU_NUM_PUNTOS];
    int n = 0;
    for (int i = 0; i < GU_NUM_PUNTOS; i++) {
        if (g->marca[i] & GU_M_LABIOS) {
            lx[n] = g->crudo[i].x;
            ly[n] = g->crudo[i].y;
            n++;
        }
    }
    float cx = gu_mediana_arreglo(lx, n);
    float cy = gu_mediana_arreglo(ly, n);

    for (int i = 0; i < GU_NUM_PUNTOS; i++) {
        float dx = g->crudo[i].x - cx;
        float dy = g->crudo[i].y - cy;

        float radio_x = (dy < 0) ? g->rx_sup : g->rx_inf;
        float radio_y = (dy < 0) ? g->ry_sup : g->ry_inf;

        float d = (dx * dx) / (radio_x * radio_x) + (dy * dy) / (radio_y * radio_y);
        g->es_labio[i] = (n > 0 && d < 1.0f);
    }
}

// Color y malla
static inline Color gu_color_triangulo(const Guason *g, TrianguloRostro t){
    unsigned char m1 = g->marca[t.id_p1], m2 = g->marca[t.id_p2], m3 = g->marca[t.id_p3];

    // Iris
    if ((m1 | m2 | m3) & GU_M_IRIS) 
        return GU_COLOR_IRIS;

    // Cejas: los 3 vertices
    if ((m1 & m2 & m3) & GU_M_CEJA) 
        return GU_COLOR_CEJA;

    // Labios: los 3 vertices dentro de la elipse
    if (g->es_labio[t.id_p1] && g->es_labio[t.id_p2] && g->es_labio[t.id_p3]) 
        return GU_COLOR_LABIOS;

    // Nariz
    if ((m1 | m2 | m3) & GU_M_NARIZ) 
        return GU_COLOR_NARIZ;

    // Ojo abierto (3 vertices de ojo) y, si esta activada, la sombra de alrededor
    if ((m1 & m2 & m3) & GU_M_OJO) 
        return GU_COLOR_OJO;
#if GU_SOMBRA_OJOS
    if ((m1 | m2 | m3) & GU_M_OJO) return GU_COLOR_SOMBRA;
#endif

    return GU_COLOR_PIEL;
}
static inline void gu_llenar_malla(const Guason *g, Mesh *m){
    Vector3 normal[GU_NUM_PUNTOS] = { 0 };

    for (int i = 0; i < g->num_triangulos; i++) {
        const TrianguloRostro *t = &g->triangulos[i];
        Vector3 a = g->actual[t->id_p1], b = g->actual[t->id_p2], c = g->actual[t->id_p3];
        Vector3 n = Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a));
        normal[t->id_p1] = Vector3Add(normal[t->id_p1], n);
        normal[t->id_p2] = Vector3Add(normal[t->id_p2], n);
        normal[t->id_p3] = Vector3Add(normal[t->id_p3], n);
    }
    for (int i = 0; i < GU_NUM_PUNTOS; i++) normal[i] = Vector3Normalize(normal[i]);

    for (int i = 0; i < g->num_triangulos; i++) {
        int ids[3] = { g->triangulos[i].id_p1, g->triangulos[i].id_p2, g->triangulos[i].id_p3 };
        for (int k = 0; k < 3; k++) {
            int v = (i * 3 + k) * 3;
            m->vertices[v + 0] = g->actual[ids[k]].x;
            m->vertices[v + 1] = g->actual[ids[k]].y;
            m->vertices[v + 2] = g->actual[ids[k]].z;
            m->normals[v + 0] = normal[ids[k]].x;
            m->normals[v + 1] = normal[ids[k]].y;
            m->normals[v + 2] = normal[ids[k]].z;
        }
    }
}
static inline void gu_llenar_colores(const Guason *g, Mesh *m){
    for (int i = 0; i < g->num_triangulos; i++) {
        Color c = gu_color_triangulo(g, g->triangulos[i]);
        for (int k = 0; k < 3; k++) {
            int v = (i * 3 + k) * 4;
            m->colors[v + 0] = c.r;
            m->colors[v + 1] = c.g;
            m->colors[v + 2] = c.b;
            m->colors[v + 3] = c.a;
        }
    }
}

// Sube la pose actual
static inline void gu_actualizar_malla(Guason *g){
    Mesh *m = &g->modelo.meshes[0];
    gu_llenar_malla(g, m);
    UpdateMeshBuffer(*m, 0, m->vertices, m->vertexCount * 3 * (int)sizeof(float), 0);
    UpdateMeshBuffer(*m, 2, m->normals,  m->vertexCount * 3 * (int)sizeof(float), 0);
}
static inline void gu_actualizar_colores(Guason *g){
    Mesh *m = &g->modelo.meshes[0];
    gu_llenar_colores(g, m);
    UpdateMeshBuffer(*m, 3, m->colors, m->vertexCount * 4, 0);
}

static inline Vector3 gu_normalizar_punto(const Guason *g, const PuntoRostro *p){
    return (Vector3){
        (p->x - g->centro_crudo.x) * g->escala_norm,
        (p->y - g->centro_crudo.y) * g->escala_norm,
        (p->z - g->centro_crudo.z) * g->escala_norm
    };
}

// Carga una expresion .
static inline bool guason_cargar_expresion(Guason *g, int id, const char *ruta){
    if (!g->cargado || id < 0 || id >= GU_NUM_EXPRESIONES) 
        return false;

    PuntoRostro *tmp = (PuntoRostro *)malloc(sizeof(PuntoRostro) * GU_NUM_PUNTOS);
    if (tmp == NULL) 
        return false;

    if (gu_leer_dom(tmp, ruta) != GU_NUM_PUNTOS) {
        printf("[GUASON] No se pudo leer la expresion: %s\n", ruta);
        free(tmp);
        return false;
    }
    for (int i = 0; i < GU_NUM_PUNTOS; i++) 
        g->expresiones[id][i] = gu_normalizar_punto(g, &tmp[i]);
    free(tmp);

    // Si justo se esta mostrando esa expresion, se refresca
    if (id == g->destino && !g->animando){
        memcpy(g->actual, g->expresiones[id], sizeof(g->actual));
        gu_actualizar_malla(g);
    }
    return true;
}
static inline Guason guason_crear(const char *ruta_tri, const char *ruta_serio, Shader luz){
    Guason g = { 0 };
    g.con_cabello = true;
    g.rx_sup = GU_RX_SUP; g.ry_sup = GU_RY_SUP;
    g.rx_inf = GU_RX_INF; g.ry_inf = GU_RY_INF;

    // Puntos de la expresion seria
    int leidos = gu_leer_dom(g.crudo, ruta_serio);
    if (leidos != GU_NUM_PUNTOS){
        if (leidos < 0) 
            snprintf(g.error, sizeof(g.error), "no se encontro %s", ruta_serio);
        else    
            snprintf(g.error, sizeof(g.error), "%s tiene %d puntos validos (se esperan %d)", ruta_serio, leidos, GU_NUM_PUNTOS);
        printf("[GUASON] %s | carpeta de trabajo: %s\n", g.error, GetWorkingDirectory());
        return g;
    }
    for (int i = 0; i < GU_NUM_PUNTOS; i++) 
        g.marca[i] = gu_marca_de_parte(g.crudo[i].parte);
    gu_marcar_labios(&g);

    // Centro y escala: el rostro queda centrado en el origen y con GU_ALTO_OBJETIVO de alto
    Vector3 mn = { g.crudo[0].x, g.crudo[0].y, g.crudo[0].z };
    Vector3 mx = mn;
    for (int i = 1; i < GU_NUM_PUNTOS; i++) {
        if (g.crudo[i].x < mn.x) mn.x = g.crudo[i].x;
        if (g.crudo[i].y < mn.y) mn.y = g.crudo[i].y;
        if (g.crudo[i].z < mn.z) mn.z = g.crudo[i].z;
        if (g.crudo[i].x > mx.x) mx.x = g.crudo[i].x;
        if (g.crudo[i].y > mx.y) mx.y = g.crudo[i].y;
        if (g.crudo[i].z > mx.z) mx.z = g.crudo[i].z;
    }
    g.centro_crudo = (Vector3){ (mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f, (mn.z + mx.z) * 0.5f };
    float alto = mx.y - mn.y;
    g.escala_norm = (alto > 0.0001f) ? GU_ALTO_OBJETIVO / alto : 1.0f;


    for (int i = 0; i < GU_NUM_PUNTOS; i++) 
        g.expresiones[GU_SERIO][i] = gu_normalizar_punto(&g, &g.crudo[i]);
    for (int e = 0; e < GU_NUM_EXPRESIONES; e++)
        if (e != GU_SERIO) 
            memcpy(g.expresiones[e], g.expresiones[GU_SERIO], sizeof(g.expresiones[e]));

    // Topologia
    g.num_triangulos = gu_leer_tri(&g.triangulos, ruta_tri);
    if (g.num_triangulos <= 0) {
        if (g.num_triangulos < 0) 
            snprintf(g.error, sizeof(g.error), "no se pudo leer %s (existe y empieza con TRI n?)", ruta_tri);
        else 
            snprintf(g.error, sizeof(g.error), "%s no tiene triangulos validos", ruta_tri);
        printf("[GUASON] %s | carpeta de trabajo: %s\n", g.error, GetWorkingDirectory());
        free(g.triangulos);
        g.triangulos = NULL;
        g.num_triangulos = 0;
        return g;
    }

    // Todos los triangulos deben mirar hacia +z (el frente del rostro); si no, se invierte el orden
    for (int i = 0; i < g.num_triangulos; i++){
        TrianguloRostro *t = &g.triangulos[i];
        Vector3 a = g.expresiones[GU_SERIO][t->id_p1];
        Vector3 b = g.expresiones[GU_SERIO][t->id_p2];
        Vector3 c = g.expresiones[GU_SERIO][t->id_p3];
        Vector3 n = Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a));
        if (n.z < 0.0f){
            int aux = t->id_p2;
            t->id_p2 = t->id_p3;
            t->id_p3 = aux;
        }
    }

    g.destino = GU_SERIO;
    memcpy(g.actual, g.expresiones[GU_SERIO], sizeof(g.actual));
    memcpy(g.origen, g.expresiones[GU_SERIO], sizeof(g.origen));

    // Puntos de donde sale el cabello
    for (int i = 0; i < GU_NUM_PUNTOS; i++) {
        float h = (g.actual[i].y + GU_ALTO_OBJETIVO * 0.5f) / GU_ALTO_OBJETIVO;
        if (((g.marca[i] & GU_M_CONTORNO) && h > GU_CABELLO_H_MIN) || h > 0.93f)
            g.id_cabello[g.n_cabello++] = i;
    }

    // Malla: 3 vertices por triangulo para que cada triangulo tenga su color sin degradados
    Mesh m = { 0 };
    m.triangleCount = g.num_triangulos;
    m.vertexCount = g.num_triangulos * 3;
    m.vertices = (float *)MemAlloc(m.vertexCount * 3 * sizeof(float));
    m.normals = (float *)MemAlloc(m.vertexCount * 3 * sizeof(float));
    m.colors = (unsigned char *)MemAlloc(m.vertexCount * 4 * sizeof(unsigned char));
    gu_llenar_malla(&g, &m);
    gu_llenar_colores(&g, &m);
    UploadMesh(&m, true);                       // true = dinamica (cambia con las expresiones)

    g.modelo = LoadModelFromMesh(m);
    g.modelo.materials[0].shader = luz;
    g.cargado = true;

    printf("[GUASON] %d triangulos, %d puas de cabello\n", g.num_triangulos, g.n_cabello);
    return g;
}

// Ajusta la elipse de los labios y repinta
static inline void guason_ajustar_labios(Guason *g, float rx_sup, float ry_sup, float rx_inf, float ry_inf){
    if (!g->cargado) return;
    g->rx_sup = (rx_sup > 1.0f) ? rx_sup : 1.0f;
    g->ry_sup = (ry_sup > 1.0f) ? ry_sup : 1.0f;
    g->rx_inf = (rx_inf > 1.0f) ? rx_inf : 1.0f;
    g->ry_inf = (ry_inf > 1.0f) ? ry_inf : 1.0f;
    gu_marcar_labios(g);
    gu_actualizar_colores(g);
}
static inline float gu_suavizar(float t){
    return t * t * (3.0f - 2.0f * t);
}

// Empieza a cambiar hacia una expresion (feliz, serio, enojado, triste)
static inline void guason_expresion(Guason *g, int destino){
    if (!g->cargado || destino < 0 || destino >= GU_NUM_EXPRESIONES) return;
    if (destino == g->destino && !g->animando) return;

    memcpy(g->origen, g->actual, sizeof(g->origen));
    g->destino = destino;
    g->t = 0.0f;
    g->animando = true;
}
static inline void guason_actualizar(Guason *g, float dt){
    if (!g->cargado || !g->animando) 
        return;

    g->t += dt / GU_DURACION_ANIM;
    if (g->t >= 1.0f){
        g->t = 1.0f;
        g->animando = false;
    }

    float u = gu_suavizar(g->t);
    for (int i = 0; i < GU_NUM_PUNTOS; i++)
        g->actual[i] = Vector3Lerp(g->origen[i], g->expresiones[g->destino][i], u);

    gu_actualizar_malla(g);
}

// Cabello, un cono por cada punto de la frente, en dos capas (una mas atras y mas larga).
static inline void gu_dibujar_pua(Vector3 base, Vector3 dir, float radio, float largo, Color color){
    Vector3 eje = Vector3CrossProduct((Vector3){ 0.0f, 1.0f, 0.0f }, dir);
    float angulo = acosf(Clamp(dir.y, -1.0f, 1.0f)) * RAD2DEG;

    rlPushMatrix();
        rlTranslatef(base.x, base.y, base.z);
        if (Vector3Length(eje) > 0.0001f) 
            rlRotatef(angulo, eje.x, eje.y, eje.z);
        DrawCylinder((Vector3){ 0.0f, 0.0f, 0.0f }, 0.0f, radio, largo, 6, color);
    rlPopMatrix();
}
static inline void gu_dibujar_cabello(const Guason *g, Vector3 pos, float escala, float yaw){
    if (!g->con_cabello) 
        return;
    const float alto = GU_ALTO_OBJETIVO;

    rlPushMatrix();
        rlTranslatef(pos.x, pos.y, pos.z);
        rlRotatef(yaw, 0.0f, 1.0f, 0.0f);
        rlScalef(escala, escala, escala);

        for (int k = 0; k < g->n_cabello; k++){
            int i = g->id_cabello[k];
            Vector3 p = g->actual[i];
            float v = (float)((i * 37) % 11) / 10.0f;              
            Color color = ColorBrightness(GU_COLOR_CABELLO, -0.35f * v);

            // Capa delantera
            Vector3 dir1 = Vector3Normalize((Vector3){ p.x / (alto * 0.5f) * 0.5f, 1.0f, -0.3f });
            gu_dibujar_pua(p, dir1, alto * 0.045f, alto * (0.16f + 0.16f * v), color);

            // Capa trasera
            Vector3 base2 = { p.x, p.y + alto * 0.02f, p.z - alto * 0.10f };
            Vector3 dir2 = Vector3Normalize((Vector3){ p.x / (alto * 0.5f) * 0.5f, 1.0f, -0.7f });
            gu_dibujar_pua(base2, dir2, alto * 0.05f, alto * (0.22f + 0.22f * v), color);
        }
    rlPopMatrix();
}

static inline Vector3 guason_posicion_boca(const Guason *g, Vector3 pos, float escala, float yaw){
    Vector3 suma = { 0 };
    int n = 0;
    for (int i = 0; i < GU_NUM_PUNTOS; i++){
        if (g->es_labio[i]){
            suma = Vector3Add(suma, g->actual[i]);
            n++;
        }
    }
    Vector3 c = (n > 0) ? Vector3Scale(suma, 1.0f / n) : (Vector3){ 0.0f, -GU_ALTO_OBJETIVO * 0.2f, 0.0f };
    c.z += GU_ALTO_OBJETIVO * 0.04f;                    

    float a = yaw * DEG2RAD;                            
    Vector3 r = { c.x * cosf(a) + c.z * sinf(a), c.y, -c.x * sinf(a) + c.z * cosf(a) };
    return Vector3Add(pos, Vector3Scale(r, escala));
}

static inline void guason_dibujar(Guason *g, Vector3 pos, float escala, float yaw){
    if (!g->cargado) return;
    DrawModelEx(g->modelo, pos, (Vector3){ 0.0f, 1.0f, 0.0f }, yaw, (Vector3){ escala, escala, escala }, WHITE);
    gu_dibujar_cabello(g, pos, escala, yaw);
}
static inline void guason_destruir(Guason *g){
    if (g->cargado) {
        // El shader de luz es compartido y se libera aparte, se quita para que UnloadModel no lo toque
        for (int i = 0; i < g->modelo.materialCount; i++)
            g->modelo.materials[i].shader = (Shader){ 0 };
        UnloadModel(g->modelo);
        g->cargado = false;
    }
    free(g->triangulos);
    g->triangulos = NULL;
    g->num_triangulos = 0;
}

#endif