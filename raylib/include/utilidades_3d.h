#ifndef UTILIDADES_3D_H
#define UTILIDADES_3D_H

#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>
#include <stdio.h>

typedef struct {
    Model modelo;
    Vector3 ajuste_base;
    float escala_auto;
    Vector3 posicion;
    float rotacion_y;
    float escala;
    bool cargado;
} Objeto3D;

static inline BoundingBox calcular_caja_total(Model modelo) {
    BoundingBox caja = { 0 };
    if (modelo.meshCount <= 0 || modelo.meshes == NULL) return caja;

    caja = GetMeshBoundingBox(modelo.meshes[0]);
    for (int i = 1; i < modelo.meshCount; i++) {
        BoundingBox actual = GetMeshBoundingBox(modelo.meshes[i]);
        if (actual.min.x < caja.min.x) caja.min.x = actual.min.x;
        if (actual.min.y < caja.min.y) caja.min.y = actual.min.y;
        if (actual.min.z < caja.min.z) caja.min.z = actual.min.z;
        if (actual.max.x > caja.max.x) caja.max.x = actual.max.x;
        if (actual.max.y > caja.max.y) caja.max.y = actual.max.y;
        if (actual.max.z > caja.max.z) caja.max.z = actual.max.z;
    }
    return caja;
}

// Raylib da a los materiales sin textura una textura por defecto de 1x1 (id != 0),
// asi que hay que revisar tambien el ancho.
static inline bool albedo_sin_textura(const MaterialMap *m) {
    return (m->texture.id == 0 || m->texture.width <= 1);
}
static inline bool color_casi_blanco(Color c, int umbral) {
    return (c.r > umbral && c.g > umbral && c.b > umbral);
}

// Una textura "casi blanca" (promedio de una muestra de pixeles) no aporta color:
// pasa con modelos cuya textura real no se pudo leer o que son solo blancos.
static inline bool textura_casi_blanca(Texture2D tex) {
    if (tex.id == 0 || tex.width <= 1) return false;

    Image img = LoadImageFromTexture(tex);
    if (img.data == NULL || img.width <= 0 || img.height <= 0) {
        if (img.data != NULL) UnloadImage(img);
        return false;   // formato comprimido o ilegible: no se toca
    }

    const int pasos = 16;
    long r = 0, g = 0, b = 0;
    for (int j = 0; j < pasos; j++) {
        for (int i = 0; i < pasos; i++) {
            Color c = GetImageColor(img, (img.width - 1) * i / (pasos - 1), (img.height - 1) * j / (pasos - 1));
            r += c.r; g += c.g; b += c.b;
        }
    }
    UnloadImage(img);

    int n = pasos * pasos;
    return (r / n > 235 && g / n > 235 && b / n > 235);
}

// Arregla materiales que se ven blancos o sin su color original:
static inline void preparar_colores_sin_textura(Model modelo, Color color_respaldo) {
    if (modelo.materialCount <= 0 || modelo.materials == NULL) return;

    for (int i = 0; i < modelo.materialCount; i++) {
        MaterialMap *albedo = &modelo.materials[i].maps[MATERIAL_MAP_ALBEDO];
        MaterialMap *emision = &modelo.materials[i].maps[MATERIAL_MAP_EMISSION];

        if (albedo_sin_textura(albedo)) {
            if (emision->texture.id != 0 && emision->texture.width > 1) {
                albedo->texture = emision->texture;
                albedo->color = WHITE;
            } else if (emision->color.r + emision->color.g + emision->color.b > 30) {
                albedo->color = emision->color;
                albedo->color.a = 255;
            } else if (color_casi_blanco(albedo->color, 235)) {
                albedo->color = color_respaldo;
            }
        } else if (color_casi_blanco(albedo->color, 235) && textura_casi_blanca(albedo->texture)) {
            albedo->color = color_respaldo;
        }
    }
}

// Diagnostico: lista los materiales de un modelo en consola.
static inline void imprimir_materiales(const char *nombre, Model modelo) {
    if (modelo.materialCount <= 0 || modelo.materials == NULL) return;

    printf("\n===== MATERIALES %s (%d) =====\n", nombre, modelo.materialCount);
    for (int i = 0; i < modelo.materialCount; i++) {
        MaterialMap a = modelo.materials[i].maps[MATERIAL_MAP_ALBEDO];
        printf("Mat %d | tex id: %u (%dx%d) | color: %d,%d,%d,%d | metal: %.2f | rough: %.2f\n",
               i, a.texture.id, a.texture.width, a.texture.height,
               a.color.r, a.color.g, a.color.b, a.color.a,
               modelo.materials[i].maps[MATERIAL_MAP_METALNESS].value,
               modelo.materials[i].maps[MATERIAL_MAP_ROUGHNESS].value);
    }
    printf("===============================\n\n");
}

// Shader de iluminacion simple (ambiente y 2 luces direccionales).
// Raylib no trae iluminacion por defecto, esto da volumen a los modelos.
static const char *SHADER_LUZ_VS =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec3 vertexNormal;\n"
    "in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matNormal;\n"
    "out vec2 fragTexCoord;\n"
    "out vec4 fragColor;\n"
    "out vec3 fragNormal;\n"
    "void main() {\n"
    "    fragTexCoord = vertexTexCoord;\n"
    "    fragColor = vertexColor;\n"
    "    fragNormal = vec3(matNormal*vec4(vertexNormal, 0.0));\n"
    "    gl_Position = mvp*vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char *SHADER_LUZ_FS =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "in vec3 fragNormal;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "out vec4 finalColor;\n"
    "void main() {\n"
    "    vec4 base = texture(texture0, fragTexCoord)*colDiffuse*fragColor;\n"
    "    float len = length(fragNormal);\n"
    "    vec3 n = (len > 0.001) ? fragNormal/len : vec3(0.0, 1.0, 0.0);\n"
    "    vec3 l1 = normalize(vec3(-0.4, 0.8, 0.5));\n"
    "    vec3 l2 = normalize(vec3(0.6, 0.3, -0.7));\n"
    "    float luz = 0.40 + max(dot(n, l1), 0.0)*0.50 + max(dot(n, l2), 0.0)*0.20;\n"
    "    finalColor = vec4(base.rgb*luz, base.a);\n"
    "}\n";

static inline Shader crear_shader_luz(void) {
    return LoadShaderFromMemory(SHADER_LUZ_VS, SHADER_LUZ_FS);
}

// Shader "por zonas" para modelos sin colores ni texturas (Gordon).
// Pinta por altura y distancia al eje del cuerpo: zapatos, pantalon, gabardina,
// manos, cara y sombrero. Los limites estan en proporciones de la altura (0 = pies, 1 = cabeza)
// y se ajustan en las constantes de abajo.

static const char *SHADER_ZONAS_VS =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec3 vertexNormal;\n"
    "in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matNormal;\n"
    "out vec3 fragPos;\n"
    "out vec3 fragNormal;\n"
    "void main() {\n"
    "    fragPos = vertexPosition;\n"
    "    fragNormal = vec3(matNormal*vec4(vertexNormal, 0.0));\n"
    "    gl_Position = mvp*vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char *SHADER_ZONAS_FS =
    "#version 330\n"
    "in vec3 fragPos;\n"
    "in vec3 fragNormal;\n"
    "uniform vec3 cajaMin;\n"
    "uniform vec3 cajaMax;\n"
    "out vec4 finalColor;\n"
    "void main() {\n"
    "    float alto = max(cajaMax.y - cajaMin.y, 0.0001);\n"
    "    vec3 c = (cajaMin + cajaMax)*0.5;\n"
    "    float h = (fragPos.y - cajaMin.y)/alto;\n"
    "    float r = max(abs(fragPos.x - c.x), abs(fragPos.z - c.z))/alto;\n"   // distancia al eje, relativa a la altura
    "    vec3 piel = vec3(0.80, 0.62, 0.50);\n"
    "    vec3 base;\n"
    "    if (h < 0.06)       base = vec3(0.08, 0.08, 0.09);\n"      // zapatos
    "    else if (h < 0.38)  base = vec3(0.17, 0.17, 0.21);\n"      // pantalon
    "    else if (h < 0.86)  base = (r > 0.40) ? piel : vec3(0.50, 0.40, 0.28);\n"   // gabardina (manos al final de los brazos)
    "    else if (h < 0.925 && r < 0.09) base = piel;\n"            // cara y cuello
    "    else                base = vec3(0.26, 0.23, 0.20);\n"      // sombrero
    "    float len = length(fragNormal);\n"
    "    vec3 n = (len > 0.001) ? fragNormal/len : vec3(0.0, 1.0, 0.0);\n"
    "    vec3 l1 = normalize(vec3(-0.4, 0.8, 0.5));\n"
    "    vec3 l2 = normalize(vec3(0.6, 0.3, -0.7));\n"
    "    float luz = 0.40 + max(dot(n, l1), 0.0)*0.50 + max(dot(n, l2), 0.0)*0.20;\n"
    "    finalColor = vec4(base*luz, 1.0);\n"
    "}\n";

static inline Shader crear_shader_zonas(Model modelo) {
    Shader sh = LoadShaderFromMemory(SHADER_ZONAS_VS, SHADER_ZONAS_FS);
    BoundingBox caja = calcular_caja_total(modelo);
    SetShaderValue(sh, GetShaderLocation(sh, "cajaMin"), &caja.min, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, GetShaderLocation(sh, "cajaMax"), &caja.max, SHADER_UNIFORM_VEC3);
    return sh;
}
static inline void aplicar_shader_objeto(Objeto3D *obj, Shader shader){
    if (!obj->cargado || obj->modelo.materials == NULL) return;
    for (int i = 0; i < obj->modelo.materialCount; i++) {
        obj->modelo.materials[i].shader = shader;
    }
}

static inline Objeto3D cargar_objeto_3d(const char *ruta, float tamano_objetivo, bool usar_ancho, Color color_respaldo){
    Objeto3D obj = { 0 };
    obj.modelo = LoadModel(ruta);
    obj.escala_auto = 1.0f;
    obj.escala = 1.0f;
    obj.cargado = (obj.modelo.meshCount > 0 && obj.modelo.meshes != NULL);

    if (!obj.cargado){
        printf("No se pudo cargar: %s\n", ruta);
        return obj;
    }

    preparar_colores_sin_textura(obj.modelo, color_respaldo);

    BoundingBox caja = calcular_caja_total(obj.modelo);
    float medida = 1.0f;

    if (usar_ancho){
        float ancho_x = caja.max.x - caja.min.x;
        float ancho_z = caja.max.z - caja.min.z;
        medida = (ancho_x > ancho_z) ? ancho_x : ancho_z;
    }else 
        medida = caja.max.y - caja.min.y;
    
    if (medida > 0.0001f) 
        obj.escala_auto = tamano_objetivo / medida;
    
    obj.ajuste_base = (Vector3){-(caja.min.x + caja.max.x) * 0.5f,-caja.min.y,-(caja.min.z + caja.max.z) * 0.5f};

    printf("[3D] %s -> mallas: %d | mats: %d | escala_auto: %.4f\n", ruta, obj.modelo.meshCount, obj.modelo.materialCount, obj.escala_auto);

    return obj;
}
static inline void dibujar_objeto_3d(Objeto3D *obj) {
    if (!obj->cargado) return;

    float escala_final = obj->escala_auto * obj->escala;

    Matrix m_base = MatrixTranslate(obj->ajuste_base.x, obj->ajuste_base.y, obj->ajuste_base.z);
    Matrix m_escala = MatrixScale(escala_final, escala_final, escala_final);
    Matrix m_rot = MatrixRotateY(obj->rotacion_y * DEG2RAD);
    Matrix m_pos = MatrixTranslate(obj->posicion.x, obj->posicion.y, obj->posicion.z);

    obj->modelo.transform = MatrixMultiply( MatrixMultiply(MatrixMultiply(m_base, m_escala), m_rot), m_pos);

    DrawModel(obj->modelo, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
}
static inline void descargar_objeto_3d(Objeto3D *obj) {
    if (obj->cargado) {
        // El shader de luz es compartido y se libera una sola vez aparte:
        // se quita de los materiales para que UnloadModel no lo toque.
        for (int i = 0; i < obj->modelo.materialCount; i++)
            obj->modelo.materials[i].shader = (Shader){ 0 };
        
        UnloadModel(obj->modelo);
        obj->cargado = false;
    }
}

#endif