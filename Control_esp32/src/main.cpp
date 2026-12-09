#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>

const char *NOMBRE_WIFI = "Red_Privada";
const char *CLAVE_WIFI = "Holaatodos";

const char *IP_DE_LA_PC = "";
const uint16_t PUERTO_UDP = 5005; // el mismo de ENTRADA_PUERTO en entrada.h

const int PIN_JOYSTICK_X = 34;
const int PIN_JOYSTICK_Y = 35;
const int PIN_BOTON = 27;
const int PIN_LED = 2;  // led azul de la placa para indicar que esta conectado al wifi

const bool INVERTIR_X = false;
const bool INVERTIR_Y = false;

const int ADC_MAXIMO = 4095;           
const int ZONA_MUERTA_ADC = 150;    // el joystick casi nunca queda exacto en el centro
const int MUESTRAS_CALIBRACION = 64;
const int MUESTRAS_POR_LECTURA = 4; // se promedian para quitar el ruido del ADC

const unsigned long INTERVALO_ENVIO_MS = 16; // 60 paquetes por segundo
const unsigned long TIEMPO_REBOTE_MS = 25;   // antirrebote del boton
const unsigned long INTERVALO_RECONEXION_MS = 5000;
const unsigned long INTERVALO_MONITOR_MS = 500;

WiFiUDP udp;

int centro_joystick_x = 2048;
int centro_joystick_y = 2048;

bool boton_estable = false;  // estado del boton ya sin rebotes
bool ultima_lectura_boton = false;
unsigned long momento_ultimo_cambio_boton = 0;

unsigned long momento_ultimo_envio = 0;
unsigned long momento_ultimo_intento_wifi = 0;
unsigned long momento_ultimo_monitor = 0;

// Lectura del joystick
int leer_eje_promedio(int pin){
    long suma = 0;

    for(int i = 0; i < MUESTRAS_POR_LECTURA; i++)
        suma += analogRead(pin);

    return (int)(suma / MUESTRAS_POR_LECTURA);

}
int medir_centro(int pin){
    long suma = 0;

    for(int i = 0; i < MUESTRAS_CALIBRACION; i++){
        suma += analogRead(pin);
        delay(5);
    }

    return (int)(suma / MUESTRAS_CALIBRACION);

}
float limitar_rango(float valor, float minimo, float maximo){

    if(valor < minimo) 
        return minimo;
    if(valor > maximo) 
        return maximo;

    return valor;

}

// Convierte la lectura del ADC (0..4095) a 0..1 con 0.5 en el centro calibrado.
// Cada lado se estira por separado, porque el centro real casi nunca es 2048 justo.
float convertir_eje(int lectura, int centro, bool invertir){
    int diferencia = lectura - centro;
    float posicion = 0.5f;

    if(diferencia > ZONA_MUERTA_ADC){
        int recorrido = ADC_MAXIMO - centro - ZONA_MUERTA_ADC;
        if(recorrido < 1) 
            recorrido = 1;

        posicion = 0.5f + 0.5f * (float)(diferencia - ZONA_MUERTA_ADC) / (float)recorrido;
    }
    else if(diferencia < -ZONA_MUERTA_ADC){
        int recorrido = centro - ZONA_MUERTA_ADC;
        if(recorrido < 1)   
            recorrido = 1;

        posicion = 0.5f - 0.5f * (float)(-diferencia - ZONA_MUERTA_ADC) / (float)recorrido;
    }

    posicion = limitar_rango(posicion, 0.0f, 1.0f);

    if(invertir)
        posicion = 1.0f - posicion;

    return posicion;

}

// Boton
bool leer_boton(){

    bool lectura = (digitalRead(PIN_BOTON) == LOW);

    if(lectura != ultima_lectura_boton){
        ultima_lectura_boton = lectura;
        momento_ultimo_cambio_boton = millis();
    }

    // Solo acepto el cambio si se mantuvo estable un momento
    if(millis() - momento_ultimo_cambio_boton >= TIEMPO_REBOTE_MS)
        boton_estable = lectura;

    return boton_estable;

}

// WiFi y envio
void conectar_wifi(){

    Serial.printf("Conectando a %s", NOMBRE_WIFI);

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);  // sin ahorro de energia,hay menos retraso en los paquetes
    WiFi.begin(NOMBRE_WIFI, CLAVE_WIFI);

    unsigned long momento_inicio = millis();
    while(WiFi.status() != WL_CONNECTED && millis() - momento_inicio < 15000){
        delay(300);
        Serial.print(".");
    }

    if(WiFi.status() == WL_CONNECTED){
        digitalWrite(PIN_LED, HIGH);
        Serial.printf("\nConectado. IP de la ESP32: %s\n", WiFi.localIP().toString().c_str());
    }
    else
        Serial.println("\nNo se pudo conectar, se reintenta cada 5 segundos");

}
void revisar_wifi(){

    if(WiFi.status() == WL_CONNECTED){
        digitalWrite(PIN_LED, HIGH);
        return;
    }

    digitalWrite(PIN_LED, LOW);

    if(millis() - momento_ultimo_intento_wifi >= INTERVALO_RECONEXION_MS){
        momento_ultimo_intento_wifi = millis();
        Serial.println("WiFi perdido, reconectando...");
        WiFi.disconnect();
        WiFi.begin(NOMBRE_WIFI, CLAVE_WIFI);
    }

}
void enviar_paquete(float x, bool boton, float y){
    if(WiFi.status() != WL_CONNECTED)
        return;

    IPAddress destino;
    if(strlen(IP_DE_LA_PC) > 0)
        destino.fromString(IP_DE_LA_PC);
    else
        destino = WiFi.broadcastIP();

    char paquete[48];
    int boton_como_numero = boton ? 1 : 0;
    snprintf(paquete, sizeof(paquete), "C,%.3f,%d,%.3f", x, boton_como_numero, y);

    udp.beginPacket(destino, PUERTO_UDP);
    udp.write((const uint8_t *)paquete, strlen(paquete));
    udp.endPacket();

}

void setup(){
    Serial.begin(115200);
    delay(300);

    pinMode(PIN_BOTON, INPUT_PULLUP);
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);

    analogReadResolution(12);
    analogSetPinAttenuation(PIN_JOYSTICK_X, ADC_11db);   // para leer todo el rango 0 a 3.3V
    analogSetPinAttenuation(PIN_JOYSTICK_Y, ADC_11db);

    Serial.println("Calibrando el centro del joystick, no lo muevas...");
    centro_joystick_x = medir_centro(PIN_JOYSTICK_X);
    centro_joystick_y = medir_centro(PIN_JOYSTICK_Y);
    Serial.printf("Centro: x=%d y=%d\n", centro_joystick_x, centro_joystick_y);

    conectar_wifi();

}
void loop(){
    revisar_wifi();

    float x = convertir_eje(leer_eje_promedio(PIN_JOYSTICK_X), centro_joystick_x, INVERTIR_X);
    float y = convertir_eje(leer_eje_promedio(PIN_JOYSTICK_Y), centro_joystick_y, INVERTIR_Y);
    bool boton = leer_boton();

    if(millis() - momento_ultimo_envio >= INTERVALO_ENVIO_MS){
        momento_ultimo_envio = millis();
        enviar_paquete(x, boton, y);
    }

    // Para ver los valores en el monitor serial y comprobar el joystick
    if(millis() - momento_ultimo_monitor >= INTERVALO_MONITOR_MS){
        momento_ultimo_monitor = millis();
        Serial.printf("x=%.2f y=%.2f boton=%d wifi=%s\n", x, y, boton ? 1 : 0, WiFi.status() == WL_CONNECTED ? "ok" : "no");
    }

}