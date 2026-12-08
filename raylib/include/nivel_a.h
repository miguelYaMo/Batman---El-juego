#ifndef NIVEL_A_H
#define NIVEL_A_H

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "utilidades_3d.h"
#include "niveles.h"
#include "entrada.h"
#include "../assets/Escenario/grid_gotham.h"
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

/*
Problematica de los ladrones

Al principio los 5 ladrones caminaban en linea recta hacia Batman, pero se atoraban con los edificios
y ademas se amontonaban todos encima de el. Para arreglarlo hice lo siguiente:

1. La ciudad tiene una cuadricula (navGrid) donde 1 = se puede caminar y 0 = edificio. Con A* busco la
   ruta entre las celdas caminables, asi rodean los edificios.
2. Solo NA_MAX_ATACANTES ladrones pueden atacar al mismo tiempo, los demas dan vueltas alrededor de
   Batman a una distancia de espera hasta que les toque su turno.


                        ladron esperando
                              o
                     o     .-----.     o      <- NA_DISTANCIA_ESPERA
                          /       \
                         |  BATMAN  | <- ladron atacando (maximo 2)
                          \       /
                     o     '-----'
                      ladron esperando


Problematica del control (ESP32)

El control solo tiene un joystick y un boton. En el nivel 2 (Guason) el joystick solo servia para ir de un lado a otro
(entrada.x), pero aqui Batman camina por toda la ciudad, asi que tambien necesito el eje vertical (entrada.y).
Los dos ejes llegan entre 0 y 1, con 0.5 en el centro, y los convierto a una direccion entre -1 y 1:

                    y = 0 (arriba)
                          |
        x = 0  ------ centro 0.5 ------  x = 1
                          |
                    y = 1 (abajo)

Cerca del centro el joystick nunca queda exacto en 0.5, por eso hay una zona muerta (NA_ZONA_MUERTA_JOYSTICK).
El boton es entrada.dispara, pero llega "mientras esta presionado". Para golpear una sola vez por pulsacion
me fijo en el cambio de soltado a presionado.

La fuente (teclado o control) se elige con las teclas 1 y 2, igual que en el nivel 2. Si se elige el control pero
la ESP32 deja de mandar paquetes, entrada.h regresa solo al teclado.


Estados de un ladron:

    PERSIGUE --> ATACA --> PERSIGUE
        |
        +--> ATURDIDO (cuando Batman lo golpea) --> PERSIGUE
        |
        +--> MUERTO (cuando se queda sin vida)
*/

#define NA_RUTA_BATMAN "assets/personajes/batman/source/Xbox 360 - Batman_ Arkham Asylum - Heroes - Batman (Armored)/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured/B-AA_X360_HERO_Bruce_Wayne_Batman_Armoured.obj"
#define NA_RUTA_LADRON "assets/personajes/villano_generico/tower_tenant.glb"
#define NA_ESCALA_LADRON 3.0f

#define NA_SUELO_Y 0.0f
#define NA_INICIO_FILA 12
#define NA_INICIO_COL 20
#define NA_GRID_DESPL_INICIAL ((Vector2){ 0.0f, 0.0f })
#define NA_CAM_OFFSET_INICIAL ((Vector3){ 0.0f, 7.5f, 7.5f })

// Batman
#define NA_VIDA_INICIAL_BATMAN 5
#define NA_VELOCIDAD_BATMAN 5.0f
#define NA_DURACION_GOLPE_BATMAN 0.28f
#define NA_PORCENTAJE_GOLPE_APLICA 0.45f      // en que parte de la animacion el golpe pega (0 a 1)
#define NA_ENFRIAMIENTO_GOLPE_BATMAN 0.10f
#define NA_ALCANCE_GOLPE_BATMAN 1.9f
#define NA_COSENO_MINIMO_ARCO_GOLPE 0.30f     // que tan de frente debe estar el ladron para recibir el golpe
#define NA_FUERZA_EMPUJE 7.0f
#define NA_RADIO_COLISION 0.20f
#define NA_RANGO_AUTOAPUNTADO 3.5f

// Joystick del control (ESP32). Si Batman camina al reves, cambiar el signo a -1.0f
#define NA_ZONA_MUERTA_JOYSTICK 0.15f
#define NA_JOYSTICK_SIGNO_X 1.0f
#define NA_JOYSTICK_SIGNO_Y 1.0f

// Ladrones
#define NA_NUM_LADRONES 5
#define NA_VIDA_LADRON 3
#define NA_VELOCIDAD_LADRON 3.4f
#define NA_ALCANCE_LADRON 1.5f
#define NA_DISTANCIA_ESPERA 3.0f
#define NA_MAX_ATACANTES 2
#define NA_TIEMPO_CARGA_LADRON 0.55f
#define NA_TIEMPO_RECUPERACION_LADRON 0.50f
#define NA_ENFRIAMIENTO_ATAQUE_LADRON 1.5f
#define NA_TIEMPO_ATURDIDO 0.30f
#define NA_SEGUNDOS_ENTRE_REPLANEOS 0.5f
#define NA_DISTANCIA_MINIMA_APARICION 12
#define NA_TIEMPO_DESAPARECER_LADRON 0.6f
#define NA_SEPARACION_ENTRE_LADRONES 0.9f
#define NA_SEPARACION_CON_BATMAN 0.85f

// A*
#define NA_NUM_CELDAS (GRID_ROWS * GRID_COLS)
#define NA_MAX_RUTA 160


typedef struct{
    int fila, columna;
}NACelda;

typedef struct{
    Vector3 desplazamiento_base;     // ajuste_base de la ciudad
    float escala;
    float coseno_giro, seno_giro, giro_grados;
    Vector3 posicion_ciudad;
    float desplazamiento_grid_x, desplazamiento_grid_z;
}NAMapa;

typedef enum{
    LADRON_PERSIGUE = 0,
    LADRON_ATACA,
    LADRON_ATURDIDO,
    LADRON_MUERTO
}EstadoLadron;

typedef struct{
    int activo;
    Vector3 posicion;
    float giro_grados;
    int vida;
    EstadoLadron estado;
    float tiempo_en_estado;
    int golpe_ya_aplicado;
    float enfriamiento_ataque;
    float segundos_destello;
    Vector3 velocidad_empuje;
    float fase_caminata;
    float lado_rodeo;                // 1.0 = rodea a Batman hacia un lado, -1.0 = hacia el otro

    NACelda ruta[NA_MAX_RUTA];
    int cantidad_celdas_ruta;
    int celda_actual_ruta;
    NACelda destino_de_la_ruta;
    float segundos_para_replanear;
    float segundos_atascado;
}NALadron;

typedef struct{
    Objeto3D modelo_batman;
    Objeto3D modelo_ladron;
    Objeto3D *ciudad;                // prestada por la cinematica (no se libera aqui)
    Entrada *entrada;                // prestada por main (la misma del nivel 2), no se libera aqui
    Shader shader_luz;
    Camera3D camara;
    Vector3 camara_foco;
    Vector3 camara_desplazamiento;
    Vector2 grid_desplazamiento;
    NAMapa mapa;

    // Batman
    Vector3 posicion_batman;
    float giro_batman;
    int vida_batman;
    float segundos_invulnerable, segundos_destello, segundos_temblor;
    int esta_golpeando, golpe_ya_aplicado;
    int golpe_pedido;                // 1 si en este cuadro el jugador pidio golpear (tecla o boton del control)
    int boton_control_anterior;      // estado del boton en el cuadro anterior, para detectar la pulsacion
    float tiempo_golpe, enfriamiento_golpe;
    Vector3 velocidad_empuje;
    float fase_caminata;

    // Ladrones
    NALadron ladrones[NA_NUM_LADRONES];
    int celda_alcanzable[GRID_ROWS][GRID_COLS];
    NACelda celdas_libres[NA_NUM_CELDAS];
    int cantidad_celdas_libres;
    NACelda celda_inicio;

    int ladrones_derrotados, golpes_dados;
    float tiempo_transcurrido;
    int intro, mostrar_grid, mostrar_rutas, modo_ajuste;
}NivelA;


// Variables globales del A* (se reutilizan en cada busqueda)
float na_costo_desde_inicio[NA_NUM_CELDAS];
float na_costo_total[NA_NUM_CELDAS];
int na_celda_padre[NA_NUM_CELDAS];
int na_esta_cerrada[NA_NUM_CELDAS];
int na_esta_en_lista_abierta[NA_NUM_CELDAS];
int na_lista_abierta[NA_NUM_CELDAS];
int na_cantidad_lista_abierta;

// Cola para saber que celdas se pueden alcanzar desde el inicio
int na_cola_celdas[NA_NUM_CELDAS];

// Los 4 primeros vecinos son rectos y los 4 ultimos son diagonales
const int NA_VECINO_FILA[8]    = { 0, 0, 1, -1, 1,  1, -1, -1 };
const int NA_VECINO_COLUMNA[8] = { 1, -1, 0, 0, 1, -1,  1, -1 };


// Conversion entre la cuadricula y el mundo 3D
NAMapa na_crear_mapa(const Objeto3D *ciudad, Vector2 desplazamiento_grid){
    NAMapa mapa = { 0 };

    if(ciudad != NULL && ciudad->cargado){
        mapa.desplazamiento_base = ciudad->ajuste_base;
        mapa.escala = ciudad->escala_auto * ciudad->escala;
        mapa.giro_grados = ciudad->rotacion_y;
        mapa.posicion_ciudad = ciudad->posicion;
    }
    else{
        // Si la ciudad no cargo, centro la cuadricula en el origen
        mapa.desplazamiento_base.x = -(GRID_MIN_X + GRID_COLS * CELL_SIZE * 0.5f);
        mapa.desplazamiento_base.y = 0.0f;
        mapa.desplazamiento_base.z = -(GRID_MIN_Z + GRID_ROWS * CELL_SIZE * 0.5f);
        mapa.escala = 1.0f;
    }

    mapa.coseno_giro = cosf(mapa.giro_grados * DEG2RAD);
    mapa.seno_giro = sinf(mapa.giro_grados * DEG2RAD);
    mapa.desplazamiento_grid_x = desplazamiento_grid.x;
    mapa.desplazamiento_grid_z = desplazamiento_grid.y;

    return mapa;
}
Vector3 na_modelo_a_mundo(const NAMapa *mapa, float x_modelo, float z_modelo){
    float x = (x_modelo + mapa->desplazamiento_base.x) * mapa->escala;
    float z = (z_modelo + mapa->desplazamiento_base.z) * mapa->escala;

    Vector3 punto_en_mundo;
    punto_en_mundo.x = x * mapa->coseno_giro + z * mapa->seno_giro + mapa->posicion_ciudad.x;
    punto_en_mundo.y = NA_SUELO_Y;
    punto_en_mundo.z = -x * mapa->seno_giro + z * mapa->coseno_giro + mapa->posicion_ciudad.z;

    return punto_en_mundo;
}
void na_mundo_a_modelo(const NAMapa *mapa, float x_mundo, float z_mundo, float *x_modelo, float *z_modelo){
    float x = x_mundo - mapa->posicion_ciudad.x;
    float z = z_mundo - mapa->posicion_ciudad.z;

    float x_girado = x * mapa->coseno_giro - z * mapa->seno_giro;
    float z_girado = x * mapa->seno_giro + z * mapa->coseno_giro;

    *x_modelo = x_girado / mapa->escala - mapa->desplazamiento_base.x;
    *z_modelo = z_girado / mapa->escala - mapa->desplazamiento_base.z;
}
Vector3 na_centro_celda(const NAMapa *mapa, NACelda celda){
    float x_modelo = GRID_MIN_X + mapa->desplazamiento_grid_x + (celda.columna + 0.5f) * CELL_SIZE;
    float z_modelo = GRID_MIN_Z + mapa->desplazamiento_grid_z + (celda.fila + 0.5f) * CELL_SIZE;

    return na_modelo_a_mundo(mapa, x_modelo, z_modelo);
}
NACelda na_celda_de(const NAMapa *mapa, float x_mundo, float z_mundo){
    float x_modelo, z_modelo;
    na_mundo_a_modelo(mapa, x_mundo, z_mundo, &x_modelo, &z_modelo);

    NACelda celda;
    celda.fila = (int)floorf((z_modelo - GRID_MIN_Z - mapa->desplazamiento_grid_z) / CELL_SIZE);
    celda.columna = (int)floorf((x_modelo - GRID_MIN_X - mapa->desplazamiento_grid_x) / CELL_SIZE);

    return celda;
}

// Igual que na_celda_de pero con decimales, sirve para dibujar en el minimapa
void na_posicion_en_grid(const NAMapa *mapa, Vector3 posicion, float *columna, float *fila){
    float x_modelo, z_modelo;
    na_mundo_a_modelo(mapa, posicion.x, posicion.z, &x_modelo, &z_modelo);

    *columna = (x_modelo - GRID_MIN_X - mapa->desplazamiento_grid_x) / CELL_SIZE;
    *fila = (z_modelo - GRID_MIN_Z - mapa->desplazamiento_grid_z) / CELL_SIZE;
}

// Colisiones con los edificios
int na_es_caminable(NACelda celda){
    if(celda.fila < 0 || celda.fila >= GRID_ROWS)
        return 0;

    if(celda.columna < 0 || celda.columna >= GRID_COLS)
        return 0;

    if(navGrid[celda.fila][celda.columna] == 1)
        return 1;

    return 0;
}

// Un personaje es un cuadrado de lado 2*radio, las 4 esquinas deben estar en celdas caminables
int na_posicion_libre(const NAMapa *mapa, float x, float z){
    float radio = NA_RADIO_COLISION;

    NACelda esquina_arriba_izquierda = na_celda_de(mapa, x - radio, z - radio);
    NACelda esquina_arriba_derecha = na_celda_de(mapa, x + radio, z - radio);
    NACelda esquina_abajo_izquierda = na_celda_de(mapa, x - radio, z + radio);
    NACelda esquina_abajo_derecha = na_celda_de(mapa, x + radio, z + radio);

    if(!na_es_caminable(esquina_arriba_izquierda))
        return 0;
    if(!na_es_caminable(esquina_arriba_derecha))
        return 0;
    if(!na_es_caminable(esquina_abajo_izquierda))
        return 0;
    if(!na_es_caminable(esquina_abajo_derecha))
        return 0;

    return 1;
}
void na_mover(const NAMapa *mapa, Vector3 *posicion, Vector3 desplazamiento){

    // Si ya estaba atorado en un edificio o el camino esta libre, se mueve normal
    if(!na_posicion_libre(mapa, posicion->x, posicion->z) || na_posicion_libre(mapa, posicion->x + desplazamiento.x, posicion->z + desplazamiento.z)){
        posicion->x += desplazamiento.x;
        posicion->z += desplazamiento.z;
        return;
    }

    // Si no, intento moverme solo en x y despues solo en z (asi se desliza por las paredes)
    if(na_posicion_libre(mapa, posicion->x + desplazamiento.x, posicion->z))
        posicion->x += desplazamiento.x;

    if(na_posicion_libre(mapa, posicion->x, posicion->z + desplazamiento.z))
        posicion->z += desplazamiento.z;
}

// Revisa punto por punto cada 0.2 unidades si el camino entre a y b esta libre
int na_linea_libre(const NAMapa *mapa, Vector3 punto_a, Vector3 punto_b){
    float diferencia_x = punto_b.x - punto_a.x;
    float diferencia_z = punto_b.z - punto_a.z;
    float distancia = sqrtf(diferencia_x * diferencia_x + diferencia_z * diferencia_z);
    int cantidad_pasos = (int)(distancia / 0.2f) + 1;

    for(int i = 1; i <= cantidad_pasos; i++){
        float avance = (float)i / (float)cantidad_pasos;

        if(!na_posicion_libre(mapa, punto_a.x + diferencia_x * avance, punto_a.z + diferencia_z * avance))
            return 0;
    }

    return 1;
}

// Si la celda es un edificio busca la celda caminable mas cercana (hasta 8 celdas de distancia)
NACelda na_celda_cercana(NACelda celda){
    if(na_es_caminable(celda))
        return celda;

    for(int radio_busqueda = 1; radio_busqueda <= 8; radio_busqueda++)
        for(int desplazamiento_fila = -radio_busqueda; desplazamiento_fila <= radio_busqueda; desplazamiento_fila++)
            for(int desplazamiento_columna = -radio_busqueda; desplazamiento_columna <= radio_busqueda; desplazamiento_columna++){

                // Solo reviso el borde del cuadrado, el interior ya se reviso con un radio menor
                if(abs(desplazamiento_fila) != radio_busqueda && abs(desplazamiento_columna) != radio_busqueda)
                    continue;

                NACelda vecina;
                vecina.fila = celda.fila + desplazamiento_fila;
                vecina.columna = celda.columna + desplazamiento_columna;

                if(na_es_caminable(vecina))
                    return vecina;
            }

    return celda;
}

// Pathfinding A* (8 vecinos, heuristica octil)
float na_calcular_heuristica(int fila_a, int columna_a, int fila_b, int columna_b){
    int diferencia_columna = abs(columna_a - columna_b);
    int diferencia_fila = abs(fila_a - fila_b);

    int diferencia_menor = diferencia_fila;
    if(diferencia_columna < diferencia_fila)
        diferencia_menor = diferencia_columna;

    return (float)(diferencia_columna + diferencia_fila) + (1.41421356f - 2.0f) * (float)diferencia_menor;
}

// En diagonal tambien reviso que las 2 celdas de los lados esten libres, para no cruzar esquinas de edificios
int na_vecino_valido(int fila, int columna, int numero_vecino){
    NACelda vecina;
    vecina.fila = fila + NA_VECINO_FILA[numero_vecino];
    vecina.columna = columna + NA_VECINO_COLUMNA[numero_vecino];

    if(!na_es_caminable(vecina))
        return 0;

    if(numero_vecino >= 4){
        NACelda lado_vertical;
        lado_vertical.fila = fila + NA_VECINO_FILA[numero_vecino];
        lado_vertical.columna = columna;

        NACelda lado_horizontal;
        lado_horizontal.fila = fila;
        lado_horizontal.columna = columna + NA_VECINO_COLUMNA[numero_vecino];

        if(!na_es_caminable(lado_vertical) || !na_es_caminable(lado_horizontal))
            return 0;
    }

    return 1;
}
int na_buscar_ruta(NACelda inicio, NACelda fin, NACelda *ruta_salida, int maximo_celdas){
    if(!na_es_caminable(inicio) || !na_es_caminable(fin))
        return 0;

    if(inicio.fila == fin.fila && inicio.columna == fin.columna)
        return 0;

    // Limpiar los datos de la busqueda anterior
    for(int i = 0; i < NA_NUM_CELDAS; i++){
        na_costo_desde_inicio[i] = 1e9f;
        na_costo_total[i] = 1e9f;
        na_celda_padre[i] = -1;
        na_esta_cerrada[i] = 0;
        na_esta_en_lista_abierta[i] = 0;
    }
    na_cantidad_lista_abierta = 0;

    int indice_inicio = inicio.fila * GRID_COLS + inicio.columna;
    int indice_fin = fin.fila * GRID_COLS + fin.columna;

    // Meter la celda de inicio en la lista abierta
    na_costo_desde_inicio[indice_inicio] = 0.0f;
    na_costo_total[indice_inicio] = na_calcular_heuristica(inicio.fila, inicio.columna, fin.fila, fin.columna);
    na_lista_abierta[na_cantidad_lista_abierta] = indice_inicio;
    na_cantidad_lista_abierta++;
    na_esta_en_lista_abierta[indice_inicio] = 1;

    int llego_al_destino = 0;
    while(na_cantidad_lista_abierta > 0){

        // Buscar en la lista abierta la celda con menor costo total
        int posicion_menor = 0;
        for(int i = 1; i < na_cantidad_lista_abierta; i++)
            if(na_costo_total[na_lista_abierta[i]] < na_costo_total[na_lista_abierta[posicion_menor]])
                posicion_menor = i;

        int indice_actual = na_lista_abierta[posicion_menor];

        // Sacarla de la lista abierta (pongo la ultima en su lugar) y marcarla como cerrada
        na_cantidad_lista_abierta--;
        na_lista_abierta[posicion_menor] = na_lista_abierta[na_cantidad_lista_abierta];
        na_esta_en_lista_abierta[indice_actual] = 0;
        na_esta_cerrada[indice_actual] = 1;

        if(indice_actual == indice_fin){
            llego_al_destino = 1;
            break;
        }

        int fila_actual = indice_actual / GRID_COLS;
        int columna_actual = indice_actual % GRID_COLS;

        // Revisar los 8 vecinos
        for(int numero_vecino = 0; numero_vecino < 8; numero_vecino++){
            if(!na_vecino_valido(fila_actual, columna_actual, numero_vecino))
                continue;

            int fila_vecino = fila_actual + NA_VECINO_FILA[numero_vecino];
            int columna_vecino = columna_actual + NA_VECINO_COLUMNA[numero_vecino];
            int indice_vecino = fila_vecino * GRID_COLS + columna_vecino;

            if(na_esta_cerrada[indice_vecino])
                continue;

            float costo_del_paso = 1.0f;
            if(numero_vecino >= 4)
                costo_del_paso = 1.41421356f;

            float costo_nuevo = na_costo_desde_inicio[indice_actual] + costo_del_paso;

            if(costo_nuevo < na_costo_desde_inicio[indice_vecino]){
                na_costo_desde_inicio[indice_vecino] = costo_nuevo;
                na_celda_padre[indice_vecino] = indice_actual;
                na_costo_total[indice_vecino] = costo_nuevo + na_calcular_heuristica(fila_vecino, columna_vecino, fin.fila, fin.columna);

                if(!na_esta_en_lista_abierta[indice_vecino]){
                    na_lista_abierta[na_cantidad_lista_abierta] = indice_vecino;
                    na_cantidad_lista_abierta++;
                    na_esta_en_lista_abierta[indice_vecino] = 1;
                }
            }
        }
    }

    if(!llego_al_destino)
        return 0;

    // Contar cuantas celdas tiene la ruta, yendo del final hacia el inicio por los padres
    int largo_ruta = 0;
    for(int indice = indice_fin; indice != indice_inicio; indice = na_celda_padre[indice])
        largo_ruta++;

    // Guardar la ruta en orden (de inicio a fin)
    int posicion_en_ruta = largo_ruta - 1;
    for(int indice = indice_fin; indice != indice_inicio; indice = na_celda_padre[indice]){
        if(posicion_en_ruta < maximo_celdas){
            ruta_salida[posicion_en_ruta].fila = indice / GRID_COLS;
            ruta_salida[posicion_en_ruta].columna = indice % GRID_COLS;
        }
        posicion_en_ruta--;
    }

    // printf("Ruta encontrada de %d celdas\n", largo_ruta);

    if(largo_ruta < maximo_celdas)
        return largo_ruta;

    return maximo_celdas;
}

// Funciones de ayuda para los personajes
float na_distancia_xz(Vector3 punto_a, Vector3 punto_b){
    float diferencia_x = punto_a.x - punto_b.x;
    float diferencia_z = punto_a.z - punto_b.z;

    return sqrtf(diferencia_x * diferencia_x + diferencia_z * diferencia_z);
}

// Gira poco a poco desde el angulo actual hacia el objetivo, sin pasarse del giro maximo
float na_girar_hacia(float angulo_actual, float angulo_objetivo, float giro_maximo){
    float diferencia = fmodf(angulo_objetivo - angulo_actual + 540.0f, 360.0f) - 180.0f;

    if(diferencia > giro_maximo)
        diferencia = giro_maximo;
    if(diferencia < -giro_maximo)
        diferencia = -giro_maximo;

    return fmodf(angulo_actual + diferencia, 360.0f);
}

// Angulo (en grados) al que debe mirar un personaje que va en esa direccion
float na_calcular_giro(Vector3 direccion){
    return atan2f(direccion.x, direccion.z) * RAD2DEG;
}

void na_calcular_celdas_alcanzables(NivelA *nivel){
    for(int fila = 0; fila < GRID_ROWS; fila++)
        for(int columna = 0; columna < GRID_COLS; columna++)
            nivel->celda_alcanzable[fila][columna] = 0;

    nivel->cantidad_celdas_libres = 0;

    if(!na_es_caminable(nivel->celda_inicio))
        return;

    // Recorrido en anchura desde la celda donde empieza Batman
    int inicio_cola = 0;
    int fin_cola = 0;

    na_cola_celdas[fin_cola] = nivel->celda_inicio.fila * GRID_COLS + nivel->celda_inicio.columna;
    fin_cola++;
    nivel->celda_alcanzable[nivel->celda_inicio.fila][nivel->celda_inicio.columna] = 1;

    while(inicio_cola < fin_cola){
        int indice_actual = na_cola_celdas[inicio_cola];
        inicio_cola++;

        int fila_actual = indice_actual / GRID_COLS;
        int columna_actual = indice_actual % GRID_COLS;

        // Cada celda alcanzable se guarda en la lista de celdas libres (sirve para hacer aparecer ladrones)
        nivel->celdas_libres[nivel->cantidad_celdas_libres].fila = fila_actual;
        nivel->celdas_libres[nivel->cantidad_celdas_libres].columna = columna_actual;
        nivel->cantidad_celdas_libres++;

        for(int numero_vecino = 0; numero_vecino < 8; numero_vecino++){
            if(!na_vecino_valido(fila_actual, columna_actual, numero_vecino))
                continue;

            int fila_vecino = fila_actual + NA_VECINO_FILA[numero_vecino];
            int columna_vecino = columna_actual + NA_VECINO_COLUMNA[numero_vecino];

            if(nivel->celda_alcanzable[fila_vecino][columna_vecino])
                continue;

            nivel->celda_alcanzable[fila_vecino][columna_vecino] = 1;
            na_cola_celdas[fin_cola] = fila_vecino * GRID_COLS + columna_vecino;
            fin_cola++;
        }
    }
}
void na_spawnear_ladron(NivelA *nivel, int indice_ladron){
    if(indice_ladron < 0 || indice_ladron >= NA_NUM_LADRONES)
        return;

    if(nivel->cantidad_celdas_libres <= 0)
        return;

    NACelda celda_batman = na_celda_de(&nivel->mapa, nivel->posicion_batman.x, nivel->posicion_batman.z);

    // Por si ninguna celda cumple las condiciones, empiezo con una al azar
    NACelda celda_elegida = nivel->celdas_libres[GetRandomValue(0, nivel->cantidad_celdas_libres - 1)];

    for(int intento = 0; intento < 80; intento++){
        NACelda celda_candidata = nivel->celdas_libres[GetRandomValue(0, nivel->cantidad_celdas_libres - 1)];

        // Distancia en celdas entre la candidata y Batman
        int diferencia_fila = abs(celda_candidata.fila - celda_batman.fila);
        int diferencia_columna = abs(celda_candidata.columna - celda_batman.columna);
        int distancia_a_batman = diferencia_fila;
        if(diferencia_columna > diferencia_fila)
            distancia_a_batman = diferencia_columna;

        // Mientras mas intentos fallidos, menos lejos exijo que aparezca
        int distancia_minima = NA_DISTANCIA_MINIMA_APARICION - (intento / 10) * 2;
        if(distancia_a_batman < distancia_minima)
            continue;

        // No aparecer encima de otro ladron
        Vector3 posicion_candidata = na_centro_celda(&nivel->mapa, celda_candidata);
        int hay_ladron_cerca = 0;
        for(int i = 0; i < NA_NUM_LADRONES; i++){
            if(i != indice_ladron && nivel->ladrones[i].activo && na_distancia_xz(posicion_candidata, nivel->ladrones[i].posicion) < 2.5f)
                hay_ladron_cerca = 1;
        }
        if(hay_ladron_cerca)
            continue;

        celda_elegida = celda_candidata;
        break;
    }

    NALadron ladron_vacio = { 0 };
    nivel->ladrones[indice_ladron] = ladron_vacio;

    NALadron *ladron = &nivel->ladrones[indice_ladron];
    ladron->activo = 1;
    ladron->posicion = na_centro_celda(&nivel->mapa, celda_elegida);

    Vector3 direccion_hacia_batman = { nivel->posicion_batman.x - ladron->posicion.x, 0.0f, nivel->posicion_batman.z - ladron->posicion.z };
    ladron->giro_grados = na_calcular_giro(direccion_hacia_batman);

    ladron->vida = NA_VIDA_LADRON;
    ladron->estado = LADRON_PERSIGUE;
    ladron->enfriamiento_ataque = 0.8f;

    if(GetRandomValue(0, 1) == 0)
        ladron->lado_rodeo = 1.0f;
    else
        ladron->lado_rodeo = -1.0f;

    ladron->segundos_para_replanear = (float)GetRandomValue(0, 100) / 200.0f;
}

// Crear, iniciar y destruir el nivel
NivelA nivelA_crear(Objeto3D *ciudad, Entrada *entrada){
    NivelA nivel = { 0 };
    nivel.ciudad = ciudad;
    nivel.entrada = entrada;
    nivel.shader_luz = crear_shader_luz();

    Color color_base_batman = { 110, 115, 130, 255 };
    nivel.modelo_batman = cargar_objeto_3d(NA_RUTA_BATMAN, 2.0f, false, color_base_batman);
    aplicar_shader_objeto(&nivel.modelo_batman, nivel.shader_luz);

    Color color_base_ladron = { 170, 170, 170, 255 };
    nivel.modelo_ladron = cargar_objeto_3d(NA_RUTA_LADRON, 2.0f, false, color_base_ladron);
    aplicar_shader_objeto(&nivel.modelo_ladron, nivel.shader_luz);

    nivel.camara_desplazamiento = NA_CAM_OFFSET_INICIAL;
    nivel.grid_desplazamiento = NA_GRID_DESPL_INICIAL;

    nivel.camara.up.x = 0.0f;
    nivel.camara.up.y = 1.0f;
    nivel.camara.up.z = 0.0f;
    nivel.camara.fovy = 55.0f;
    nivel.camara.projection = CAMERA_PERSPECTIVE;

    // Celda donde empieza Batman, si cae en un edificio busco la mas cercana
    NACelda celda_deseada;
    celda_deseada.fila = NA_INICIO_FILA;
    celda_deseada.columna = NA_INICIO_COL;
    nivel.celda_inicio = na_celda_cercana(celda_deseada);

    na_calcular_celdas_alcanzables(&nivel);
    nivel.mapa = na_crear_mapa(ciudad, nivel.grid_desplazamiento);

    return nivel;
}
int nivelA_iniciar(NivelA *nivel){
    nivel->mapa = na_crear_mapa(nivel->ciudad, nivel->grid_desplazamiento);

    NALadron ladron_vacio = { 0 };
    for(int i = 0; i < NA_NUM_LADRONES; i++)
        nivel->ladrones[i] = ladron_vacio;

    // Batman
    nivel->posicion_batman = na_centro_celda(&nivel->mapa, nivel->celda_inicio);
    nivel->giro_batman = 180.0f;
    nivel->vida_batman = NA_VIDA_INICIAL_BATMAN;
    nivel->segundos_invulnerable = 0.0f;
    nivel->segundos_destello = 0.0f;
    nivel->segundos_temblor = 0.0f;
    nivel->esta_golpeando = 0;
    nivel->golpe_ya_aplicado = 0;
    nivel->golpe_pedido = 0;
    nivel->boton_control_anterior = 0;
    nivel->tiempo_golpe = 0.0f;
    nivel->enfriamiento_golpe = 0.0f;
    nivel->velocidad_empuje.x = 0.0f;
    nivel->velocidad_empuje.y = 0.0f;
    nivel->velocidad_empuje.z = 0.0f;
    nivel->fase_caminata = 0.0f;

    // Nivel
    nivel->ladrones_derrotados = 0;
    nivel->golpes_dados = 0;
    nivel->tiempo_transcurrido = 0.0f;
    nivel->camara_foco = nivel->posicion_batman;
    nivel->intro = 1;
    nivel->modo_ajuste = 0;

    for(int i = 0; i < NA_NUM_LADRONES; i++)
        na_spawnear_ladron(nivel, i);

    return 0;
}
int nivelA_destruir(NivelA *nivel){
    descargar_objeto_3d(&nivel->modelo_batman);
    descargar_objeto_3d(&nivel->modelo_ladron);
    UnloadShader(nivel->shader_luz);

    // La entrada pertenece al nivel 2, el la libera
    return 0;
}

// Combate
void na_danar_batman(NivelA *nivel, Vector3 origen_del_golpe){
    // Despues de un golpe Batman es invulnerable un segundo
    if(nivel->segundos_invulnerable > 0.0f)
        return;

    nivel->vida_batman--;
    nivel->segundos_invulnerable = 1.0f;
    nivel->segundos_destello = 0.18f;
    nivel->segundos_temblor = 0.25f;

    // Empujar a Batman en sentido contrario al ladron
    float diferencia_x = nivel->posicion_batman.x - origen_del_golpe.x;
    float diferencia_z = nivel->posicion_batman.z - origen_del_golpe.z;
    float distancia = sqrtf(diferencia_x * diferencia_x + diferencia_z * diferencia_z);

    if(distancia > 0.001f){
        nivel->velocidad_empuje.x = diferencia_x / distancia * 6.0f;
        nivel->velocidad_empuje.y = 0.0f;
        nivel->velocidad_empuje.z = diferencia_z / distancia * 6.0f;
    }
}
void na_golpe_batman(NivelA *nivel){
    Vector3 hacia_donde_mira = { sinf(nivel->giro_batman * DEG2RAD), 0.0f, cosf(nivel->giro_batman * DEG2RAD) };

    for(int i = 0; i < NA_NUM_LADRONES; i++){
        NALadron *ladron = &nivel->ladrones[i];

        if(!ladron->activo || ladron->estado == LADRON_MUERTO)
            continue;

        float diferencia_x = ladron->posicion.x - nivel->posicion_batman.x;
        float diferencia_z = ladron->posicion.z - nivel->posicion_batman.z;
        float distancia = sqrtf(diferencia_x * diferencia_x + diferencia_z * diferencia_z);

        // Fuera de alcance
        if(distancia > NA_ALCANCE_GOLPE_BATMAN)
            continue;

        // Direccion de Batman hacia el ladron (si estan encimados uso hacia donde mira Batman)
        Vector3 direccion_al_ladron = hacia_donde_mira;
        if(distancia > 0.001f){
            direccion_al_ladron.x = diferencia_x / distancia;
            direccion_al_ladron.y = 0.0f;
            direccion_al_ladron.z = diferencia_z / distancia;
        }

        // Fuera del arco frontal de Batman
        float producto_punto = direccion_al_ladron.x * hacia_donde_mira.x + direccion_al_ladron.z * hacia_donde_mira.z;
        if(distancia > 0.6f && producto_punto < NA_COSENO_MINIMO_ARCO_GOLPE)
            continue;

        // El golpe le pega al ladron
        ladron->vida--;
        ladron->segundos_destello = 0.14f;
        ladron->velocidad_empuje.x = direccion_al_ladron.x * NA_FUERZA_EMPUJE;
        ladron->velocidad_empuje.y = 0.0f;
        ladron->velocidad_empuje.z = direccion_al_ladron.z * NA_FUERZA_EMPUJE;
        ladron->tiempo_en_estado = 0.0f;
        ladron->golpe_ya_aplicado = 0;
        ladron->enfriamiento_ataque = 0.6f;

        if(ladron->vida <= 0){
            ladron->estado = LADRON_MUERTO;
            nivel->ladrones_derrotados++;
        }
        else
            ladron->estado = LADRON_ATURDIDO;

        nivel->golpes_dados++;
    }
}
int na_contar_ladrones_vivos(const NivelA *nivel){
    int ladrones_vivos = 0;

    for(int i = 0; i < NA_NUM_LADRONES; i++)
        if(nivel->ladrones[i].activo && nivel->ladrones[i].estado != LADRON_MUERTO)
            ladrones_vivos++;

    return ladrones_vivos;
}

// Inteligencia de los ladrones
void na_replanificar(NivelA *nivel, NALadron *ladron, NACelda destino){
    NACelda celda_del_ladron = na_celda_de(&nivel->mapa, ladron->posicion.x, ladron->posicion.z);
    NACelda celda_inicio_ruta = na_celda_cercana(celda_del_ladron);
    NACelda celda_destino_ruta = na_celda_cercana(destino);

    ladron->cantidad_celdas_ruta = na_buscar_ruta(celda_inicio_ruta, celda_destino_ruta, ladron->ruta, NA_MAX_RUTA);
    ladron->celda_actual_ruta = 0;
    ladron->destino_de_la_ruta = celda_destino_ruta;

    // Cada ladron vuelve a calcular su ruta en un momento distinto para que no se junten todos los calculos
    ladron->segundos_para_replanear = NA_SEGUNDOS_ENTRE_REPLANEOS + (float)GetRandomValue(0, 100) / 400.0f;
}

// Devuelve el punto al que debe caminar el ladron: directo a Batman si no hay edificios, si no sigue la ruta de A*
Vector3 na_calcular_meta_del_ladron(NivelA *nivel, NALadron *ladron, float dt){
    Vector3 meta = nivel->posicion_batman;

    if(na_linea_libre(&nivel->mapa, ladron->posicion, nivel->posicion_batman)){
        ladron->cantidad_celdas_ruta = 0;
        return meta;
    }

    NACelda celda_batman = na_celda_de(&nivel->mapa, nivel->posicion_batman.x, nivel->posicion_batman.z);
    ladron->segundos_para_replanear -= dt;

    // Si Batman se movio 4 celdas o mas, la ruta ya no sirve
    int diferencia_fila = abs(celda_batman.fila - ladron->destino_de_la_ruta.fila);
    int diferencia_columna = abs(celda_batman.columna - ladron->destino_de_la_ruta.columna);
    int destino_esta_lejos = 0;
    if(diferencia_fila + diferencia_columna >= 4)
        destino_esta_lejos = 1;

    if(ladron->cantidad_celdas_ruta == 0 || ladron->celda_actual_ruta >= ladron->cantidad_celdas_ruta || ladron->segundos_para_replanear <= 0.0f || destino_esta_lejos)
        na_replanificar(nivel, ladron, celda_batman);

    // Avanzar a la siguiente celda cuando ya llego a la actual
    while(ladron->celda_actual_ruta < ladron->cantidad_celdas_ruta){
        Vector3 centro_celda_actual = na_centro_celda(&nivel->mapa, ladron->ruta[ladron->celda_actual_ruta]);

        if(na_distancia_xz(centro_celda_actual, ladron->posicion) < 0.35f)
            ladron->celda_actual_ruta++;
        else
            break;
    }

    // Atajo: si puede ver directamente la siguiente celda, se salta la actual
    while(ladron->celda_actual_ruta + 1 < ladron->cantidad_celdas_ruta){
        Vector3 centro_siguiente_celda = na_centro_celda(&nivel->mapa, ladron->ruta[ladron->celda_actual_ruta + 1]);

        if(na_linea_libre(&nivel->mapa, ladron->posicion, centro_siguiente_celda))
            ladron->celda_actual_ruta++;
        else
            break;
    }

    if(ladron->celda_actual_ruta < ladron->cantidad_celdas_ruta)
        meta = na_centro_celda(&nivel->mapa, ladron->ruta[ladron->celda_actual_ruta]);

    return meta;
}
void na_actualizar_empuje_ladron(NivelA *nivel, NALadron *ladron, float dt){
    float fuerza_empuje = fabsf(ladron->velocidad_empuje.x) + fabsf(ladron->velocidad_empuje.z);

    if(fuerza_empuje > 0.05f){
        na_mover(&nivel->mapa, &ladron->posicion, Vector3Scale(ladron->velocidad_empuje, dt));
        ladron->velocidad_empuje = Vector3Scale(ladron->velocidad_empuje, expf(-10.0f * dt));
    }
    else{
        ladron->velocidad_empuje.x = 0.0f;
        ladron->velocidad_empuje.y = 0.0f;
        ladron->velocidad_empuje.z = 0.0f;
    }
}
void na_actualizar_ladron_atacando(NivelA *nivel, NALadron *ladron, float dt, float distancia_a_batman, Vector3 direccion_hacia_batman){
    ladron->tiempo_en_estado += dt;

    // Mientras carga el golpe sigue apuntando a Batman
    if(!ladron->golpe_ya_aplicado)
        ladron->giro_grados = na_girar_hacia(ladron->giro_grados, na_calcular_giro(direccion_hacia_batman), 400.0f * dt);

    // Termino de cargar: el golpe pega solo si Batman sigue cerca
    if(!ladron->golpe_ya_aplicado && ladron->tiempo_en_estado >= NA_TIEMPO_CARGA_LADRON){
        ladron->golpe_ya_aplicado = 1;

        if(distancia_a_batman <= NA_ALCANCE_LADRON + 0.35f)
            na_danar_batman(nivel, ladron->posicion);
    }

    // Termino de recuperarse: vuelve a perseguir
    if(ladron->tiempo_en_estado >= NA_TIEMPO_CARGA_LADRON + NA_TIEMPO_RECUPERACION_LADRON){
        ladron->estado = LADRON_PERSIGUE;
        ladron->enfriamiento_ataque = NA_ENFRIAMIENTO_ATAQUE_LADRON;
    }
}
void na_actualizar_ladron(NivelA *nivel, NALadron *ladron, float dt, int *cantidad_atacando){
    if(ladron->segundos_destello > 0.0f)
        ladron->segundos_destello -= dt;
    if(ladron->enfriamiento_ataque > 0.0f)
        ladron->enfriamiento_ataque -= dt;

    na_actualizar_empuje_ladron(nivel, ladron, dt);

    float distancia_a_batman = na_distancia_xz(ladron->posicion, nivel->posicion_batman);
    Vector3 direccion_hacia_batman = { nivel->posicion_batman.x - ladron->posicion.x, 0.0f, nivel->posicion_batman.z - ladron->posicion.z };

    // Estados en los que el ladron no camina
    if(ladron->estado == LADRON_MUERTO){
        ladron->tiempo_en_estado += dt;
        if(ladron->tiempo_en_estado >= NA_TIEMPO_DESAPARECER_LADRON)
            ladron->activo = 0;
        return;
    }
    if(ladron->estado == LADRON_ATURDIDO){
        ladron->tiempo_en_estado += dt;
        if(ladron->tiempo_en_estado >= NA_TIEMPO_ATURDIDO)
            ladron->estado = LADRON_PERSIGUE;
        return;
    }
    if(ladron->estado == LADRON_ATACA){
        na_actualizar_ladron_atacando(nivel, ladron, dt, distancia_a_batman, direccion_hacia_batman);
        return;
    }

    // A partir de aqui el estado es LADRON_PERSIGUE

    // Empezar un ataque: esta cerca, ya paso su enfriamiento y hay lugar entre los atacantes
    if(distancia_a_batman <= NA_ALCANCE_LADRON && ladron->enfriamiento_ataque <= 0.0f && *cantidad_atacando < NA_MAX_ATACANTES){
        ladron->estado = LADRON_ATACA;
        ladron->tiempo_en_estado = 0.0f;
        ladron->golpe_ya_aplicado = 0;
        (*cantidad_atacando)++;
        return;
    }

    Vector3 direccion = { 0.0f, 0.0f, 0.0f };
    float velocidad = NA_VELOCIDAD_LADRON;

    if(distancia_a_batman <= NA_DISTANCIA_ESPERA && (ladron->enfriamiento_ataque > 0.0f || *cantidad_atacando >= NA_MAX_ATACANTES)){

        // Esperar su turno: dar vueltas alrededor de Batman (direccion perpendicular a la que lo une con Batman)
        Vector3 hacia_batman_normalizado = { 0.0f, 0.0f, 1.0f };
        if(distancia_a_batman > 0.001f){
            hacia_batman_normalizado.x = direccion_hacia_batman.x / distancia_a_batman;
            hacia_batman_normalizado.z = direccion_hacia_batman.z / distancia_a_batman;
        }

        direccion.x = -hacia_batman_normalizado.z * ladron->lado_rodeo;
        direccion.z = hacia_batman_normalizado.x * ladron->lado_rodeo;

        // Si esta muy cerca de Batman se aleja un poco
        if(distancia_a_batman < NA_DISTANCIA_ESPERA - 0.8f){
            direccion.x = direccion.x - hacia_batman_normalizado.x;
            direccion.z = direccion.z - hacia_batman_normalizado.z;
        }

        velocidad = velocidad * 0.45f;
        ladron->giro_grados = na_girar_hacia(ladron->giro_grados, na_calcular_giro(direccion_hacia_batman), 360.0f * dt);
    }
    else{
        // Ir hacia Batman
        Vector3 meta = na_calcular_meta_del_ladron(nivel, ladron, dt);

        direccion.x = meta.x - ladron->posicion.x;
        direccion.z = meta.z - ladron->posicion.z;

        // Ya esta junto a Batman, se queda parado
        if(distancia_a_batman <= NA_ALCANCE_LADRON * 0.8f)
            velocidad = 0.0f;
    }

    // Mover al ladron
    float largo_direccion = sqrtf(direccion.x * direccion.x + direccion.z * direccion.z);

    if(largo_direccion > 0.001f && velocidad > 0.0f){
        direccion.x = direccion.x / largo_direccion;
        direccion.z = direccion.z / largo_direccion;

        Vector3 posicion_anterior = ladron->posicion;
        Vector3 desplazamiento = { direccion.x * velocidad * dt, 0.0f, direccion.z * velocidad * dt };

        // Version anterior: iba en linea recta y se atoraba en los edificios
        // ladron->posicion.x += desplazamiento.x;
        // ladron->posicion.z += desplazamiento.z;
        na_mover(&nivel->mapa, &ladron->posicion, desplazamiento);

        ladron->fase_caminata += dt * 10.0f;

        if(distancia_a_batman > NA_DISTANCIA_ESPERA)
            ladron->giro_grados = na_girar_hacia(ladron->giro_grados, na_calcular_giro(direccion), 500.0f * dt);

        // Si casi no avanzo es que esta atorado
        if(na_distancia_xz(posicion_anterior, ladron->posicion) < velocidad * dt * 0.3f)
            ladron->segundos_atascado += dt;
        else
            ladron->segundos_atascado = 0.0f;

        // Atorado medio segundo: calcular otra ruta y rodear a Batman por el otro lado
        if(ladron->segundos_atascado > 0.5f){
            ladron->segundos_atascado = 0.0f;
            ladron->cantidad_celdas_ruta = 0;
            ladron->lado_rodeo = -ladron->lado_rodeo;
        }
    }
}

// Evita que los ladrones se encimen entre ellos y con Batman
void na_separar_ladrones(NivelA *nivel){
    for(int i = 0; i < NA_NUM_LADRONES; i++){
        NALadron *ladron_a = &nivel->ladrones[i];

        if(!ladron_a->activo || ladron_a->estado == LADRON_MUERTO)
            continue;

        // Separar de los otros ladrones
        for(int j = i + 1; j < NA_NUM_LADRONES; j++){
            NALadron *ladron_b = &nivel->ladrones[j];

            if(!ladron_b->activo || ladron_b->estado == LADRON_MUERTO)
                continue;

            float distancia = na_distancia_xz(ladron_a->posicion, ladron_b->posicion);
            if(distancia >= NA_SEPARACION_ENTRE_LADRONES || distancia < 0.001f)
                continue;

            float empuje = (NA_SEPARACION_ENTRE_LADRONES - distancia) * 0.5f;
            Vector3 direccion_de_b_hacia_a = { (ladron_a->posicion.x - ladron_b->posicion.x) / distancia, 0.0f, (ladron_a->posicion.z - ladron_b->posicion.z) / distancia };

            na_mover(&nivel->mapa, &ladron_a->posicion, Vector3Scale(direccion_de_b_hacia_a, empuje));
            na_mover(&nivel->mapa, &ladron_b->posicion, Vector3Scale(direccion_de_b_hacia_a, -empuje));
        }

        // Separar de Batman
        float distancia_a_batman = na_distancia_xz(ladron_a->posicion, nivel->posicion_batman);
        if(distancia_a_batman < NA_SEPARACION_CON_BATMAN && distancia_a_batman > 0.001f){
            Vector3 direccion_de_batman_hacia_ladron = { (ladron_a->posicion.x - nivel->posicion_batman.x) / distancia_a_batman, 0.0f, (ladron_a->posicion.z - nivel->posicion_batman.z) / distancia_a_batman };

            na_mover(&nivel->mapa, &ladron_a->posicion, Vector3Scale(direccion_de_batman_hacia_ladron, NA_SEPARACION_CON_BATMAN - distancia_a_batman));
        }
    }
}

// Entrada: teclado o control con ESP32 (se cambia con las teclas 1 y 2, lo maneja entrada.h)
// Ojo: si eligen el control pero no llegan paquetes, entrada.h pasa solo al teclado, y aqui tambien
int na_fuente_es_control(const NivelA *nivel){
    if(nivel->entrada->fuente == ENT_CONTROL)
        return 1;

    return 0;
}
Vector3 na_leer_direccion_teclado(){
    Vector3 direccion = { 0.0f, 0.0f, 0.0f };

    if(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
        direccion.z -= 1.0f;
    if(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
        direccion.z += 1.0f;
    if(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
        direccion.x -= 1.0f;
    if(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
        direccion.x += 1.0f;

    // Normalizar para que en diagonal no vaya mas rapido
    float largo = sqrtf(direccion.x * direccion.x + direccion.z * direccion.z);
    if(largo > 0.001f){
        direccion.x = direccion.x / largo;
        direccion.z = direccion.z / largo;
    }

    return direccion;
}
Vector3 na_leer_direccion_joystick(const NivelA *nivel){
    Vector3 direccion = { 0.0f, 0.0f, 0.0f };

    // De 0..1 (centro 0.5) a -1..1
    float eje_x = (nivel->entrada->x - 0.5f) * 2.0f * NA_JOYSTICK_SIGNO_X;
    float eje_y = (nivel->entrada->y - 0.5f) * 2.0f * NA_JOYSTICK_SIGNO_Y;
    float largo = sqrtf(eje_x * eje_x + eje_y * eje_y);

    // Zona muerta: el joystick casi nunca queda exacto en el centro
    if(largo < NA_ZONA_MUERTA_JOYSTICK)
        return direccion;

    // En las esquinas del joystick el largo puede pasar de 1, lo dejo en 1
    if(largo > 1.0f){
        eje_x = eje_x / largo;
        eje_y = eje_y / largo;
    }

    direccion.x = eje_x;
    direccion.z = eje_y;

    return direccion;
}
Vector3 na_leer_direccion_de_movimiento(const NivelA *nivel){
    if(na_fuente_es_control(nivel))
        return na_leer_direccion_joystick(nivel);

    return na_leer_direccion_teclado();
}

// Dice si en este cuadro hay que empezar un golpe. Se llama una vez por cuadro.
int na_leer_golpe_pedido(NivelA *nivel){
    int boton_ahora = nivel->entrada->dispara;
    int boton_recien_presionado = 0;

    if(boton_ahora && !nivel->boton_control_anterior)
        boton_recien_presionado = 1;

    nivel->boton_control_anterior = boton_ahora;

    if(na_fuente_es_control(nivel))
        return boton_recien_presionado;

    if(IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_J))
        return 1;

    return 0;
}

// Batman
void na_empezar_golpe_batman(NivelA *nivel){
    nivel->esta_golpeando = 1;
    nivel->golpe_ya_aplicado = 0;
    nivel->tiempo_golpe = 0.0f;

    // Autoapuntado: Batman voltea hacia el ladron mas cercano
    float menor_distancia = NA_RANGO_AUTOAPUNTADO;
    for(int i = 0; i < NA_NUM_LADRONES; i++){
        NALadron *ladron = &nivel->ladrones[i];

        if(!ladron->activo || ladron->estado == LADRON_MUERTO)
            continue;

        float distancia = na_distancia_xz(ladron->posicion, nivel->posicion_batman);
        if(distancia < menor_distancia){
            menor_distancia = distancia;

            Vector3 direccion_al_ladron = { ladron->posicion.x - nivel->posicion_batman.x, 0.0f, ladron->posicion.z - nivel->posicion_batman.z };
            nivel->giro_batman = na_calcular_giro(direccion_al_ladron);
        }
    }
}
void na_actualizar_batman(NivelA *nivel, float dt){
    if(nivel->segundos_invulnerable > 0.0f)
        nivel->segundos_invulnerable -= dt;
    if(nivel->segundos_destello > 0.0f)
        nivel->segundos_destello -= dt;
    if(nivel->segundos_temblor > 0.0f)
        nivel->segundos_temblor -= dt;
    if(nivel->enfriamiento_golpe > 0.0f)
        nivel->enfriamiento_golpe -= dt;

    Vector3 direccion = na_leer_direccion_de_movimiento(nivel);
    float largo_direccion = sqrtf(direccion.x * direccion.x + direccion.z * direccion.z);

    // Empuje cuando un ladron lo golpea
    float fuerza_empuje = fabsf(nivel->velocidad_empuje.x) + fabsf(nivel->velocidad_empuje.z);
    if(fuerza_empuje > 0.05f){
        na_mover(&nivel->mapa, &nivel->posicion_batman, Vector3Scale(nivel->velocidad_empuje, dt));
        nivel->velocidad_empuje = Vector3Scale(nivel->velocidad_empuje, expf(-10.0f * dt));
    }

    // Empezar un golpe (golpe_pedido se calcula en nivelA_actualizar)
    if(nivel->golpe_pedido && !nivel->esta_golpeando && nivel->enfriamiento_golpe <= 0.0f)
        na_empezar_golpe_batman(nivel);

    // Avance del golpe: pega a mitad de la animacion
    if(nivel->esta_golpeando){
        nivel->tiempo_golpe += dt;

        if(!nivel->golpe_ya_aplicado && nivel->tiempo_golpe / NA_DURACION_GOLPE_BATMAN >= NA_PORCENTAJE_GOLPE_APLICA){
            nivel->golpe_ya_aplicado = 1;
            na_golpe_batman(nivel);
        }

        if(nivel->tiempo_golpe >= NA_DURACION_GOLPE_BATMAN){
            nivel->esta_golpeando = 0;
            nivel->enfriamiento_golpe = NA_ENFRIAMIENTO_GOLPE_BATMAN;
        }
    }

    // Caminar (mientras golpea va mas lento y no gira)
    if(largo_direccion > 0.001f){
        float velocidad = NA_VELOCIDAD_BATMAN;
        if(nivel->esta_golpeando)
            velocidad = NA_VELOCIDAD_BATMAN * 0.35f;

        Vector3 desplazamiento = { direccion.x * velocidad * dt, 0.0f, direccion.z * velocidad * dt };
        na_mover(&nivel->mapa, &nivel->posicion_batman, desplazamiento);

        nivel->fase_caminata += dt * 12.0f;

        if(!nivel->esta_golpeando)
            nivel->giro_batman = na_girar_hacia(nivel->giro_batman, na_calcular_giro(direccion), 900.0f * dt);
    }
}

// Modo ajuste (TAB): sirve para calibrar la camara y la cuadricula con el teclado
void na_actualizar_modo_ajuste(NivelA *nivel, float dt){
    float velocidad_ajuste = 4.0f * dt;
    Vector3 cambio = { 0.0f, 0.0f, 0.0f };

    if(IsKeyDown(KEY_J))
        cambio.x -= velocidad_ajuste;
    if(IsKeyDown(KEY_L))
        cambio.x += velocidad_ajuste;
    if(IsKeyDown(KEY_I))
        cambio.z -= velocidad_ajuste;
    if(IsKeyDown(KEY_K))
        cambio.z += velocidad_ajuste;
    if(IsKeyDown(KEY_U))
        cambio.y += velocidad_ajuste;
    if(IsKeyDown(KEY_O))
        cambio.y -= velocidad_ajuste;

    if(IsKeyDown(KEY_LEFT_SHIFT)){
        nivel->grid_desplazamiento.x += cambio.x * 0.5f;
        nivel->grid_desplazamiento.y += cambio.z * 0.5f;
    }
    else
        nivel->camara_desplazamiento = Vector3Add(nivel->camara_desplazamiento, cambio);

    // F imprime en la terminal los valores para pegarlos en los #define de arriba (P ahora es pausa)
    if(IsKeyPressed(KEY_F))
        printf("#define NA_GRID_DESPL_INICIAL  ((Vector2){ %.2ff, %.2ff })\n"
               "#define NA_CAM_OFFSET_INICIAL  ((Vector3){ %.2ff, %.2ff, %.2ff })\n",
               nivel->grid_desplazamiento.x, nivel->grid_desplazamiento.y,
               nivel->camara_desplazamiento.x, nivel->camara_desplazamiento.y, nivel->camara_desplazamiento.z);
}
void na_actualizar_camara(NivelA *nivel, float dt){
    // La camara sigue a Batman suavemente
    nivel->camara_foco = Vector3Lerp(nivel->camara_foco, nivel->posicion_batman, 1.0f - expf(-6.0f * dt));

    // Cuando le pegan a Batman la camara tiembla
    Vector3 sacudida = { 0.0f, 0.0f, 0.0f };
    if(nivel->segundos_temblor > 0.0f){
        sacudida.x = sinf(nivel->tiempo_transcurrido * 90.0f) * 0.15f * nivel->segundos_temblor * 4.0f;
        sacudida.z = cosf(nivel->tiempo_transcurrido * 70.0f) * 0.1f * nivel->segundos_temblor * 4.0f;
    }

    Vector3 posicion_sin_sacudida = Vector3Add(nivel->camara_foco, nivel->camara_desplazamiento);
    nivel->camara.position = Vector3Add(posicion_sin_sacudida, sacudida);

    nivel->camara.target.x = nivel->camara_foco.x;
    nivel->camara.target.y = nivel->camara_foco.y + 1.0f;
    nivel->camara.target.z = nivel->camara_foco.z;
}

// Bucle del nivel
ResultadoNivel nivelA_actualizar(NivelA *nivel, float dt){
    // P o ESC pausan, BACKSPACE regresa al menu
    if(IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE))
        return NIVEL_PAUSA;
    if(IsKeyPressed(KEY_BACKSPACE))
        return NIVEL_SALIR;

    // Si un cuadro tarda mucho no dejo que el juego pegue un salto
    if(dt > 0.05f)
        dt = 0.05f;

    if(IsKeyPressed(KEY_G))
        nivel->mostrar_grid = !nivel->mostrar_grid;
    if(IsKeyPressed(KEY_B))
        nivel->mostrar_rutas = !nivel->mostrar_rutas;
    if(IsKeyPressed(KEY_TAB))
        nivel->modo_ajuste = !nivel->modo_ajuste;

    // La entrada se actualiza siempre: asi puedes elegir la fuente (1 teclado / 2 control) durante la intro
    entrada_actualizar(nivel->entrada, dt);
    nivel->golpe_pedido = na_leer_golpe_pedido(nivel);

    nivel->mapa = na_crear_mapa(nivel->ciudad, nivel->grid_desplazamiento);

    // Pantalla de instrucciones: el tiempo no corre hasta pulsar ENTER
    if(nivel->intro){
        if(IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
            nivel->intro = 0;
    }
    else
        nivel->tiempo_transcurrido += dt;

    if(nivel->modo_ajuste && !nivel->intro)
        na_actualizar_modo_ajuste(nivel, dt);

    if(!nivel->intro)
        na_actualizar_batman(nivel, dt);

    na_actualizar_camara(nivel, dt);

    // En la intro o en modo ajuste los ladrones no hacen nada
    if(nivel->intro || nivel->modo_ajuste)
        return NIVEL_EN_CURSO;

    // Contar cuantos ladrones ya estan atacando
    int cantidad_atacando = 0;
    for(int i = 0; i < NA_NUM_LADRONES; i++)
        if(nivel->ladrones[i].activo && nivel->ladrones[i].estado == LADRON_ATACA)
            cantidad_atacando++;

    for(int i = 0; i < NA_NUM_LADRONES; i++)
        if(nivel->ladrones[i].activo)
            na_actualizar_ladron(nivel, &nivel->ladrones[i], dt, &cantidad_atacando);

    na_separar_ladrones(nivel);

    if(nivel->vida_batman <= 0)
        return NIVEL_PERDIDO;

    if(na_contar_ladrones_vivos(nivel) == 0)
        return NIVEL_GANADO;

    return NIVEL_EN_CURSO;
}

// Dibujo
int na_dibujar_personaje(Objeto3D *objeto, Vector3 posicion, float giro_grados, float escala, Color tinte){
    if(!objeto->cargado)
        return 0;

    float escala_final = objeto->escala_auto * escala;

    // Primero el ajuste del modelo, luego la escala, luego el giro y al final la posicion
    Matrix matriz_ajuste = MatrixTranslate(objeto->ajuste_base.x, objeto->ajuste_base.y, objeto->ajuste_base.z);
    Matrix matriz_escala = MatrixScale(escala_final, escala_final, escala_final);
    Matrix matriz_giro = MatrixRotateY(giro_grados * DEG2RAD);
    Matrix matriz_posicion = MatrixTranslate(posicion.x, posicion.y, posicion.z);

    Matrix matriz_final = MatrixMultiply(matriz_ajuste, matriz_escala);
    matriz_final = MatrixMultiply(matriz_final, matriz_giro);
    matriz_final = MatrixMultiply(matriz_final, matriz_posicion);

    objeto->modelo.transform = matriz_final;

    Vector3 origen = { 0.0f, 0.0f, 0.0f };
    DrawModel(objeto->modelo, origen, 1.0f, tinte);

    return 0;
}
int na_dibujar_sombra(Vector3 posicion, float radio){
    Vector3 centro_sombra = { posicion.x, NA_SUELO_Y + 0.03f, posicion.z };
    DrawCylinder(centro_sombra, radio, radio, 0.01f, 16, Fade(BLACK, 0.40f));

    return 0;
}

// Verde = celda caminable, rojo = edificio (solo las celdas cercanas a Batman)
int na_dibujar_grid(const NivelA *nivel){
    NACelda celda_batman = na_celda_de(&nivel->mapa, nivel->posicion_batman.x, nivel->posicion_batman.z);
    float lado_celda = nivel->mapa.escala * CELL_SIZE * 0.92f;

    for(int fila = celda_batman.fila - 14; fila <= celda_batman.fila + 14; fila++){
        for(int columna = celda_batman.columna - 14; columna <= celda_batman.columna + 14; columna++){

            if(fila < 0 || fila >= GRID_ROWS || columna < 0 || columna >= GRID_COLS)
                continue;

            NACelda celda;
            celda.fila = fila;
            celda.columna = columna;
            Vector3 centro = na_centro_celda(&nivel->mapa, celda);

            Color color_celda = Fade(RED, 0.22f);
            if(navGrid[fila][columna] == 1)
                color_celda = Fade(LIME, 0.30f);

            Vector3 origen = { 0.0f, 0.0f, 0.0f };

            rlPushMatrix();
                rlTranslatef(centro.x, NA_SUELO_Y + 0.06f, centro.z);
                rlRotatef(nivel->mapa.giro_grados, 0.0f, 1.0f, 0.0f);
                DrawCube(origen, lado_celda, 0.02f, lado_celda, color_celda);
            rlPopMatrix();
        }
    }

    return 0;
}
int na_dibujar_minimapa(const NivelA *nivel, int ancho_ventana){
    int pixeles_por_celda = 3;
    int ancho_minimapa = GRID_COLS * pixeles_por_celda;
    int alto_minimapa = GRID_ROWS * pixeles_por_celda;
    int x_minimapa = ancho_ventana - ancho_minimapa - 20;
    int y_minimapa = 20;

    DrawRectangle(x_minimapa - 4, y_minimapa - 4, ancho_minimapa + 8, alto_minimapa + 8, Fade(BLACK, 0.65f));
    DrawRectangleLines(x_minimapa - 4, y_minimapa - 4, ancho_minimapa + 8, alto_minimapa + 8, GOLD);

    // Celdas caminables: verde si Batman puede llegar, cafe si es una zona aislada
    Color color_alcanzable = { 30, 90, 55, 255 };
    Color color_aislada = { 110, 70, 30, 255 };

    for(int fila = 0; fila < GRID_ROWS; fila++)
        for(int columna = 0; columna < GRID_COLS; columna++)
            if(navGrid[fila][columna] == 1){
                Color color_celda = color_aislada;
                if(nivel->celda_alcanzable[fila][columna])
                    color_celda = color_alcanzable;

                DrawRectangle(x_minimapa + columna * pixeles_por_celda, y_minimapa + fila * pixeles_por_celda, pixeles_por_celda, pixeles_por_celda, color_celda);
            }

    // Ladrones en rojo
    float columna_en_grid, fila_en_grid;
    for(int i = 0; i < NA_NUM_LADRONES; i++){
        const NALadron *ladron = &nivel->ladrones[i];

        if(!ladron->activo || ladron->estado == LADRON_MUERTO)
            continue;

        na_posicion_en_grid(&nivel->mapa, ladron->posicion, &columna_en_grid, &fila_en_grid);
        DrawRectangle(x_minimapa + (int)(columna_en_grid * pixeles_por_celda) - 1, y_minimapa + (int)(fila_en_grid * pixeles_por_celda) - 1, 4, 4, RED);
    }

    // Batman en dorado
    na_posicion_en_grid(&nivel->mapa, nivel->posicion_batman, &columna_en_grid, &fila_en_grid);
    DrawCircle(x_minimapa + (int)(columna_en_grid * pixeles_por_celda), y_minimapa + (int)(fila_en_grid * pixeles_por_celda), 3.0f, GOLD);

    return 0;
}
int na_dibujar_intro(const NivelA *nivel, int ancho_ventana, int alto_ventana){
    DrawRectangle(0, 0, ancho_ventana, alto_ventana, Fade(BLACK, 0.75f));

    int ancho_cuadro = 820;
    int alto_cuadro = 400;
    int x = (ancho_ventana - ancho_cuadro) / 2;
    int y = (alto_ventana - alto_cuadro) / 2;

    Color color_fondo_cuadro = { 20, 22, 34, 245 };
    DrawRectangle(x, y, ancho_cuadro, alto_cuadro, color_fondo_cuadro);
    DrawRectangleLines(x, y, ancho_cuadro, alto_cuadro, GOLD);

    DrawText("COMBATE EN LAS CALLES", x + 30, y + 22, 30, GOLD);
    DrawText("- WASD o Flechas (teclado) / joystick (control): moverse", x + 30, y + 75, 20, RAYWHITE);
    DrawText("- ESPACIO o J (teclado) / boton (control): golpear (3 golpes por ladron)", x + 30, y + 108, 20, RAYWHITE);
    DrawText("- Derrota a los 5 ladrones sin perder toda tu vida", x + 30, y + 141, 20, RAYWHITE);
    DrawText("- P o ESC: pausa", x + 30, y + 190, 18, SKYBLUE);

    DrawText("Control: 1 Teclado | 2 Control (joystick y boton)", x + 30, y + 250, 18, SKYBLUE);
    DrawText(TextFormat("Fuente actual: %s", entrada_nombre_fuente(nivel->entrada)), x + 30, y + 277, 18, SKYBLUE);

    // Texto parpadeante
    if(((int)(GetTime() * 2.0)) % 2 == 0)
        DrawText("Presiona ENTER para comenzar", x + 30, y + 335, 26, LIME);

    return 0;
}

// Linea naranja que muestra la ruta de A* de un ladron (tecla B)
int na_dibujar_ruta_ladron(const NivelA *nivel, const NALadron *ladron){
    Vector3 punto_anterior = ladron->posicion;
    punto_anterior.y += 0.15f;

    for(int i = ladron->celda_actual_ruta; i < ladron->cantidad_celdas_ruta; i++){
        Vector3 punto_siguiente = na_centro_celda(&nivel->mapa, ladron->ruta[i]);
        punto_siguiente.y += 0.15f;

        DrawLine3D(punto_anterior, punto_siguiente, ORANGE);
        punto_anterior = punto_siguiente;
    }

    return 0;
}
int na_dibujar_ladron(NivelA *nivel, NALadron *ladron){
    if(!ladron->activo)
        return 0;

    Color color_golpeado = { 255, 110, 110, 255 };

    Vector3 posicion_dibujo = ladron->posicion;
    float escala = NA_ESCALA_LADRON;
    Color tinte = WHITE;

    if(ladron->estado == LADRON_MUERTO){
        // Se va encogiendo y hundiendo hasta desaparecer
        float avance = fminf(ladron->tiempo_en_estado / NA_TIEMPO_DESAPARECER_LADRON, 1.0f);
        escala = escala * (1.0f - avance);
        posicion_dibujo.y -= avance * 0.4f;
        tinte = color_golpeado;
        tinte.g = 120;
        tinte.b = 120;
    }
    else{
        na_dibujar_sombra(ladron->posicion, 0.55f);

        if(ladron->segundos_destello > 0.0f)
            tinte = color_golpeado;
        else if(ladron->estado == LADRON_ATACA && !ladron->golpe_ya_aplicado){
            // Cargando el golpe: parpadea en naranja
            float pulso = 0.5f + 0.5f * sinf(nivel->tiempo_transcurrido * 30.0f);
            tinte.r = 255;
            tinte.g = (unsigned char)(200.0f - 90.0f * pulso);
            tinte.b = 70;
            tinte.a = 255;
        }
        else if(ladron->estado == LADRON_ATACA){
            // Golpe: da un pequeno salto hacia adelante
            float avance = sinf(PI * fminf((ladron->tiempo_en_estado - NA_TIEMPO_CARGA_LADRON) / 0.2f, 1.0f)) * 0.5f;
            posicion_dibujo.x += sinf(ladron->giro_grados * DEG2RAD) * avance;
            posicion_dibujo.z += cosf(ladron->giro_grados * DEG2RAD) * avance;
        }

        // Rebotito al caminar
        if(ladron->estado == LADRON_PERSIGUE)
            posicion_dibujo.y += fabsf(sinf(ladron->fase_caminata)) * 0.06f;
    }

    na_dibujar_personaje(&nivel->modelo_ladron, posicion_dibujo, ladron->giro_grados, escala, tinte);

    if(nivel->mostrar_rutas && ladron->cantidad_celdas_ruta > 0 && ladron->estado != LADRON_MUERTO)
        na_dibujar_ruta_ladron(nivel, ladron);

    return 0;
}
int na_dibujar_batman(NivelA *nivel){
    na_dibujar_sombra(nivel->posicion_batman, 0.55f);

    // Al golpear avanza un poco hacia donde mira
    Vector3 posicion_dibujo = nivel->posicion_batman;
    if(nivel->esta_golpeando){
        float avance = sinf(PI * fminf(nivel->tiempo_golpe / NA_DURACION_GOLPE_BATMAN, 1.0f)) * 0.4f;
        posicion_dibujo.x += sinf(nivel->giro_batman * DEG2RAD) * avance;
        posicion_dibujo.z += cosf(nivel->giro_batman * DEG2RAD) * avance;
    }

    Color tinte = WHITE;
    Color color_golpeado = { 255, 110, 110, 255 };
    Color color_invulnerable = { 140, 140, 160, 255 };

    if(nivel->segundos_destello > 0.0f)
        tinte = color_golpeado;
    else if(nivel->segundos_invulnerable > 0.0f && ((int)(nivel->tiempo_transcurrido * 20.0f)) % 2 == 0)
        tinte = color_invulnerable;   // parpadea mientras es invulnerable

    na_dibujar_personaje(&nivel->modelo_batman, posicion_dibujo, nivel->giro_batman, 1.0f, tinte);

    return 0;
}

// Barra de vida (y signo de exclamacion cuando carga un golpe) encima de cada ladron
int na_dibujar_barras_de_vida(const NivelA *nivel){
    for(int i = 0; i < NA_NUM_LADRONES; i++){
        const NALadron *ladron = &nivel->ladrones[i];

        if(!ladron->activo || ladron->estado == LADRON_MUERTO)
            continue;

        Vector3 posicion_sobre_cabeza = { ladron->posicion.x, ladron->posicion.y + 2.8f, ladron->posicion.z };
        Vector2 pantalla = GetWorldToScreen(posicion_sobre_cabeza, nivel->camara);

        int ancho_barra = 44;
        int alto_barra = 6;

        DrawRectangle((int)pantalla.x - ancho_barra / 2 - 1, (int)pantalla.y - 1, ancho_barra + 2, alto_barra + 2, Fade(BLACK, 0.7f));
        DrawRectangle((int)pantalla.x - ancho_barra / 2, (int)pantalla.y, ancho_barra * ladron->vida / NA_VIDA_LADRON, alto_barra, RED);

        if(ladron->estado == LADRON_ATACA && !ladron->golpe_ya_aplicado)
            DrawText("!", (int)pantalla.x - 4, (int)pantalla.y - 30, 30, ORANGE);
    }

    return 0;
}
int na_dibujar_interfaz(const NivelA *nivel, int alto_ventana){
    DrawText(TextFormat("Ladrones vivos: %d/%d | Derrotados: %d | Golpes: %d | Tiempo: %.0f s",
                        na_contar_ladrones_vivos(nivel), NA_NUM_LADRONES, nivel->ladrones_derrotados, nivel->golpes_dados, nivel->tiempo_transcurrido),
             20, 20, 18, GOLD);

    // Vida de Batman: un cuadro por cada vida
    DrawText("VIDA", 20, 50, 18, RAYWHITE);
    for(int i = 0; i < NA_VIDA_INICIAL_BATMAN; i++){
        Color color_cuadro = Fade(GRAY, 0.5f);
        if(i < nivel->vida_batman)
            color_cuadro = RED;

        DrawRectangle(80 + i * 30, 48, 24, 20, color_cuadro);
        DrawRectangleLines(80 + i * 30, 48, 24, 20, RAYWHITE);
    }

    DrawText(TextFormat("Fuente: %s", entrada_nombre_fuente(nivel->entrada)), 20, 76, 16, RAYWHITE);

    if(nivel->modo_ajuste){
        DrawText("AJUSTE: I/K: z  J/L: x  U/O: y camara | SHIFT + I/J/K/L: grid | F: imprimir | TAB: salir",
                 20, 98, 16, ORANGE);
        DrawText(TextFormat("Camara (%.2f, %.2f, %.2f) | Grid (%.2f, %.2f)",
                            nivel->camara_desplazamiento.x, nivel->camara_desplazamiento.y, nivel->camara_desplazamiento.z,
                            nivel->grid_desplazamiento.x, nivel->grid_desplazamiento.y),
                 20, 120, 16, ORANGE);
    }

    return 0;
}
int nivelA_dibujar(NivelA *nivel, int ancho_ventana, int alto_ventana){
    Color color_fondo = { 12, 14, 24, 255 };
    ClearBackground(color_fondo);

    BeginMode3D(nivel->camara);
        if(nivel->ciudad != NULL)
            dibujar_objeto_3d(nivel->ciudad);

        if(nivel->mostrar_grid)
            na_dibujar_grid(nivel);

        na_dibujar_batman(nivel);

        for(int i = 0; i < NA_NUM_LADRONES; i++)
            na_dibujar_ladron(nivel, &nivel->ladrones[i]);
    EndMode3D();

    na_dibujar_barras_de_vida(nivel);
    na_dibujar_interfaz(nivel, alto_ventana);
    na_dibujar_minimapa(nivel, ancho_ventana);

    if(nivel->intro)
        na_dibujar_intro(nivel, ancho_ventana, alto_ventana);

    return 0;
}

#endif