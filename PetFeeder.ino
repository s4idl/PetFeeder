/**
 * PetFeeder v3.0 - Archivo Principal
 * Autor: Said
 *
 * Propósito:
 * 1. Incluir todas las librerías y archivos .h del proyecto.
 * 2. Crear una "instancia" (objeto) global de cada componente
 * (ej. miDisplay, miSensor, misActuadores).
 * 3. Declarar las variables "globales" que compartirán todos
 * los archivos (ej. horaGlobal, dispensadoManualFlag).
 * 4. Ejecutar el 'setup()' para inicializar todo en orden.
 * 5. Ejecutar el 'loop()' que llama a las tareas de 'Tasks.h'.
 */

// --- LIBRERÍAS DE HARDWARE ---
#include <Arduino.h> // Necesaria para todos los archivos .h
#include <Wire.h>    // Para el bus I2C (LCD, RTC, Sensor de Luz)

// --- NUESTROS ARCHIVOS DE LÓGICA (.h) ---
#include "LCD.h"
#include "RTC.h"
#include "JSON.h"
#include "MQTT.h"
#include "microSD.h"
#include "SENSORES.h"
#include "ACTUADORES.h"    
#include "Tasks.h" // El cerebro

// --- 1. CREACIÓN DE OBJETOS GLOBALES ---
PantallaLCD miDisplay;
reloj miReloj;
jsonFactory miJson;
MQTT miMqtt;
MicroSD miSD;
sensors miSensor;
actuadores misActuadores;
millis_tasks misTareas;

// --- 2. VARIABLES GLOBALES DE ESTADO ---
bool dispensadoManualFlag = false;
bool dispensadoMQTTFlag = false;
bool skipProximaComidaFlag = false;
bool sdCargadaOK = false;
String horaGlobal = "00:00:00";
String fechaGlobal = "00/00/00";
String ultimaHoraDispensionGlobal = "N/A";
uint64_t tiempoUltimaDispensionGlobal = 0;
uint64_t tiempoInicioLoop = 0;
bool modoNoche = false;
String estadoPlato = "Lleno";

// ==========================================================
// --- ¡ARREGLO DEL BUG DE COORDINACIÓN! ---
// Estas dos variables faltaban en el archivo principal.
// Tasks.h las declaraba (extern) pero no existían aquí.
// ==========================================================
float distanciaGlobal = 0.0;
float luzGlobal = 0.0;
// ==========================================================


// --- 3. FUNCIÓN DE INICIO (SETUP) ---
void setup() {
  Serial.begin(115200);
  delay(1000); // Espera a que el Monitor Serial se estabilice
  Serial.println("\n--- [SISTEMA] INICIALIZANDO PETFEEDER v3.0 ---");
  
  Wire.begin(21, 22);
  
  miDisplay.init();
  miDisplay.mostrarTexto("Iniciando...", "PetFeeder v3.0");
  Serial.println("   [Paso 1] Pantalla LCD... OK.");

  miSD.MicroSD_init(); // Ya no bloquea
  Serial.println("   [Paso 2] MicroSD... " + String(sdCargadaOK ? "OK." : "FALLO. (Modo sin SD)"));

  miSensor.sensconfi();
  Serial.println("   [Paso 3] Sensores... OK.");

  misActuadores.init();
  Serial.println("   [Paso 4] Actuadores... OK.");

  miMqtt.setup_WiFi(); 
  Serial.println("   [Paso 5] WiFi... Configurado.");

  miReloj.configRTC();
  miReloj.cargarHorariosSD(); // Carga el 'horarios.json'
  Serial.println("   [Paso 6] RTC y Horarios... OK.");

  miMqtt.set_MQTT_server();
  miMqtt.set_MQTT_callback();
  Serial.println("   [Paso 7] Cliente MQTT... Configurado.");
  
  Serial.println("\n--- [SISTEMA] INICIALIZACION COMPLETA ---");
  
  tiempoInicioLoop = millis(); 
}

// --- 4. BUCLE PRINCIPAL (LOOP) ---
void loop() {
  misTareas.actualizar_tiempo();
  miMqtt.reconnect_MQTT();
  
  // Ejecuta todas las tareas del cerebro (Tasks.h)
  misTareas.tarea_leer_datos();
  misTareas.tarea_actualizar_estado();
  misTareas.tarea_logica_dispensador(); // ¡El Cerebro ahora lo hace todo!
  misTareas.tarea_LCD();
  misTareas.tarea_enviar_MQTT();
  misTareas.tarea_MSD();
}