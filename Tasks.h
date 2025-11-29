#ifndef Tasks_h
#define Tasks_h

#include <Arduino.h> // Necesario para millis()

// --- Tiempos de ejecución (Timers) ---
#define TIEMPO_LEER_DATOS_LENTOS 2000
#define TIEMPO_LEER_DATOS_RAPIDOS 250  // Leemos el botón rápido
#define TIEMPO_LCD 1000 // Actualiza el LCD cada segundo
#define TIEMPO_MQTT_ENVIAR 3000
#define TIEMPO_REVISAR_HORARIOS 30000

// --- Lógica del Dispensador ---
#define COOLDOWN_DISPENSACION 10000 // Cooldown de 10 seg
#define UMBRAL_LUZ_NOCHE 50.0

// ==========================================================
// --- ¡UMBRAL DE MAQUETA FINAL! ---
// Plato Vacío (Base del plato): 15 cm.
// Se considera VACÍO si la lectura es > 14.5 cm (margen de 0.5cm).
// ==========================================================
#define UMBRAL_PLATO_VACIO 14.5 
// --- Lógica de Confirmación (Doble Clic) ---
#define TIEMPO_LIMITE_CONFIRMACION 5000 // 5 segundos para confirmar

// --- Variables Globales (extern) ---
extern String horaGlobal;
extern String fechaGlobal;
extern float distanciaGlobal;
extern float luzGlobal;
extern String ultimaHoraDispensionGlobal;
extern uint64_t tiempoUltimaDispensionGlobal;
extern uint64_t tiempoInicioLoop;
extern bool sdCargadaOK;
extern bool dispensadoManualFlag; 
extern bool dispensadoMQTTFlag; 
extern bool skipProximaComidaFlag;
extern String estadoPlato;
extern bool modoNoche; 


// --- Objetos Globales (extern) ---
extern reloj miReloj;
extern sensors miSensor;
extern actuadores misActuadores;
extern PantallaLCD miDisplay;
extern MicroSD miSD;
extern jsonFactory miJson;
extern MQTT miMqtt;

// --- Contador de Gracia (para estabilizar el sensor) ---
int contadorLecturasSensor = 0;
#define LECTURAS_DE_GRACIA 5 // Ignoramos las primeras 5 lecturas


class millis_tasks {
  public:
    uint64_t tiempo_actual = 0; 
    
    // Timers
    uint64_t tiempo_anterior_DatosLentos = 0;
    uint64_t tiempo_anterior_DatosRapidos = 0;
    uint64_t tiempo_anterior_LCD = 0;
    uint64_t tiempo_anterior_MQTT_Enviar = 0;
    uint64_t tiempo_anterior_Logica = 0; 
    uint64_t tiempo_anterior_Estado = 0;

    // Variables de Estado (DENTRO de la clase)
    bool esperandoConfirmacionManual = false; 
    uint64_t tiempoInicioConfirmacion = 0;
    bool estaDispensando = false;
    uint64_t tiempoInicioDispensado = 0;
    #define DURACION_CICLO_DISPENSAR 2000 // 2.0 segundos

    // Declaraciones de funciones de la clase
    void actualizar_tiempo();
    void tarea_leer_datos();
    void tarea_actualizar_estado();
    void tarea_logica_dispensador();
    void tarea_LCD();
    void tarea_enviar_MQTT();
    void llamarAccionDispensar(String tipoDeAccion);
    void tarea_MSD();
};

/*
 * actualizar_tiempo()
 */
void millis_tasks::actualizar_tiempo() {
  tiempo_actual = millis();
}

/*
 * tarea_leer_datos()
 * Lee los sensores. Arreglado para que SÍ registre el 2do clic.
 */
void millis_tasks::tarea_leer_datos() {
  if ((tiempo_actual - tiempo_anterior_DatosRapidos) >= TIEMPO_LEER_DATOS_RAPIDOS) {
    tiempo_anterior_DatosRapidos = tiempo_actual;
    
    float lecturaActual = miSensor.getDistanciaPlato();
    bool tactoActual = miSensor.leerPulsador();

    if (contadorLecturasSensor < LECTURAS_DE_GRACIA) {
      contadorLecturasSensor++; 
    } else {
      distanciaGlobal = lecturaActual;
      // Registramos el clic SIEMPRE que se toque.
      if (tactoActual) {
        dispensadoManualFlag = true;
      }
    }
  }

  // --- Tarea de Sensores Lentos (cada 2000ms) ---
  if ((tiempo_actual - tiempo_anterior_DatosLentos) >= TIEMPO_LEER_DATOS_LENTOS) {
    tiempo_anterior_DatosLentos = tiempo_actual;
    miReloj.actualizarHoraYFecha();
    horaGlobal = miReloj.hora;
    fechaGlobal = miReloj.fecha;
    
    // DEBUG: Muestra la hora, distancia y ESTADO DEL PLATO.
    Serial.print("[DEBUG] Hora: ");
    Serial.print(horaGlobal);
    Serial.print(" | Distancia: ");
    Serial.print(distanciaGlobal);
    Serial.print(" cm | Estado Plato: ");
    Serial.println(estadoPlato); // Usamos la variable ya actualizada
  }
}

/*
 * tarea_actualizar_estado()
 */
void millis_tasks::tarea_actualizar_estado() {
  if ((tiempo_actual - tiempo_anterior_Estado) >= TIEMPO_LEER_DATOS_LENTOS) {
    tiempo_anterior_Estado = tiempo_actual;
    
    luzGlobal = miSensor.getNivelDeLuz();
    
    if (luzGlobal == -1.0) { 
      // Sensor ausente: Forzamos MODO DÍA.
      modoNoche = false; 
    } else { 
      if (luzGlobal < UMBRAL_LUZ_NOCHE) {
        modoNoche = true;
      } else {
        modoNoche = false;
      }
    }
    misActuadores.modoNoche = modoNoche;
    
    if(contadorLecturasSensor >= LECTURAS_DE_GRACIA) {
      String estadoAnterior = estadoPlato;
      
      // ==========================================================
      // --- ¡LÓGICA DE PLATO ROBUSCIA CON UMBRAL AJUSTADO! ---
      // Si la lectura supera el umbral de 14.5 cm, o si hay un 
      // error de rango (999.0), se considera VACÍO.
      // ==========================================================
      if (distanciaGlobal > UMBRAL_PLATO_VACIO || distanciaGlobal >= 999.0) { 
        estadoPlato = "Vacio";
        if (estadoAnterior != "Vacio") { 
          Serial.println("[ESTADO] El plato está vacío. Tocando alerta.");
          misActuadores.playMelodiaAlertaVacio();
        }
      } else {
        estadoPlato = "Lleno";
      }
      // ==========================================================
    }
  }
}

/*
 * tarea_logica_dispensador()
 * EL CEREBRO. Lógica Clic-1-2-3 (Tu checklist).
 */
void millis_tasks::tarea_logica_dispensador() {
  if ((tiempo_actual - tiempo_anterior_Logica) >= TIEMPO_LEER_DATOS_RAPIDOS) {
    tiempo_anterior_Logica = tiempo_actual;
    
    if (contadorLecturasSensor < LECTURAS_DE_GRACIA) return;
    
    // ESTADO 1: ¿Estamos en medio de un ciclo de dispensado?
    if (estaDispensando) {
      if (tiempo_actual - tiempoInicioDispensado >= DURACION_CICLO_DISPENSAR) {
        estaDispensando = false; 
        Serial.println("[LOGICA] Dispensado completado.");
      }
      return; 
    }
      
    // ESTADO 2: ¿Estamos en Cooldown?
    if ((tiempo_actual - tiempoUltimaDispensionGlobal) < COOLDOWN_DISPENSACION && tiempoUltimaDispensionGlobal != 0) {
      
      // --- LÓGICA DE DOBLE-CLIC (COOLDOWN) - ¡LA QUE PEDIISTE! ---
      
      // 2a. Si el usuario toca el botón (Clic 2)
      if (dispensadoManualFlag && !esperandoConfirmacionManual) {
        Serial.println("[LOGICA] Clic en Cooldown. Esperando confirmación...");
        esperandoConfirmacionManual = true;
        tiempoInicioConfirmacion = tiempo_actual;
        dispensadoManualFlag = false; // Consumimos el Clic 2
      }
      
      // 2b. Si el usuario toca el botón OTRA VEZ (Clic 3)
      else if (dispensadoManualFlag && esperandoConfirmacionManual) {
        Serial.println("[LOGICA] ¡Confirmado! Dispensando en Cooldown.");
        llamarAccionDispensar("Manual (Forzado)"); 
        esperandoConfirmacionManual = false;
        dispensadoManualFlag = false; // Consumimos el Clic 3
      }
      
      // 2c. Si se acaba el tiempo de espera (5 segundos)
      if (esperandoConfirmacionManual && (tiempo_actual - tiempoInicioConfirmacion > TIEMPO_LIMITE_CONFIRMACION)) {
        Serial.println("[LOGICA] Tiempo de confirmación expirado.");
        esperandoConfirmacionManual = false;
      }
      
      dispensadoMQTTFlag = false;
      return; 
    }

    // ESTADO 3: Reposo (Listos para un Trigger)
    
    // 3a. ¿Trigger por Horario?
    if (miReloj.esHoraDeDispensar()) {
      llamarAccionDispensar("Programado");
      miReloj.calcularProximaHora();
      return;
    }
    
    // 3b. ¿Trigger por MQTT ('FEED')?
    if (dispensadoMQTTFlag) {
      llamarAccionDispensar("MQTT");
      dispensadoMQTTFlag = false; 
      esperandoConfirmacionManual = false;
      return; 
    }

    // 3c. ¿Trigger Táctil? (Clic 1)
    if (dispensadoManualFlag) {
      Serial.println("[LOGICA] Primer clic (sin cooldown). Dispensando.");
      llamarAccionDispensar("Manual"); 
      
      dispensadoManualFlag = false;
      esperandoConfirmacionManual = false;
    }
  }
}

/*
 * Función "Helper" que maneja la acción de dispensar.
 */
void millis_tasks::llamarAccionDispensar(String tipoDeAccion) {
  Serial.print("[ACCION] ¡Activado por ");
  Serial.print(tipoDeAccion);
  Serial.println("! Iniciando dispensado.");
  
  estaDispensando = true; 
  tiempoInicioDispensado = tiempo_actual;
  
  misActuadores.dispensarComida(); // Llama a la función "atómica"
  
  tiempoUltimaDispensionGlobal = tiempo_actual; 
  ultimaHoraDispensionGlobal = horaGlobal;    
  
  String log = tipoDeAccion + " - " + fechaGlobal + " " + horaGlobal + " - Plato: " + estadoPlato;
  miSD.SaveFile(log);
  
  miReloj.calcularProximaHora(); // Recalcula la próxima hora para el LCD
  
  Serial.println("[ACCION] Ciclo en ACTUADORES terminado.");
}

/*
 * tarea_LCD()
 * Actualiza la pantalla LCD
 */
void millis_tasks::tarea_LCD() {
  if ((tiempo_actual - tiempo_anterior_LCD) >= TIEMPO_LCD) {
    tiempo_anterior_LCD = tiempo_actual;

    // Prioridad 1: ¿Esperando confirmación (Clic 2)?
    if (esperandoConfirmacionManual) {
      miDisplay.mostrarTexto("¿Seguro?", "Toca otra vez...");
    }
    
    // Prioridad 2: ¿Dispensando ahora mismo?
    else if (estaDispensando) {
      miDisplay.mostrarTexto("Dispensando...", "¡Buen provecho!");
    }

    // Prioridad 3: (Default) Estado de Reposo
    else {
      if (contadorLecturasSensor < LECTURAS_DE_GRACIA) {
        miDisplay.mostrarTexto("PetFeeder v3.0", "Estabilizando...");
      } else {
        // Muestra la hora actual (en vivo) y el modo (Día/Noche)
        // Muestra la próxima hora programada
        miDisplay.mostrarTexto(
          horaGlobal + " " + (modoNoche ? "Noche" : "Dia"), // Línea 1
          "Prox:" + miReloj.proximaHora                   // Línea 2
        );
      }
    }
  }
}

/*
 * tarea_enviar_MQTT()
 * Envía el estado (sensores) a la nube
 */
void millis_tasks::tarea_enviar_MQTT() {
  if ((tiempo_actual - tiempo_anterior_MQTT_Enviar) >= TIEMPO_MQTT_ENVIAR) {
    tiempo_anterior_MQTT_Enviar = tiempo_actual;
    
    if (WiFi.status() == WL_CONNECTED && client.connected()) {
      String mensaje = miJson.jsonmake(
        horaGlobal, 
        fechaGlobal, 
        estadoPlato, 
        luzGlobal, 
        modoNoche, 
        miReloj.proximaHora
      ); 
      
      Serial.print("[MQTT] Enviando estado...");
      if (miMqtt.publish_MQTT(TOPIC_ESTADO, mensaje)) {
        Serial.println("¡Éxito!");
      } else {
        Serial.println("¡Fallo!");
      }
    }
  }
}

/*
 * tarea_MSD()
 * (Placeholder)
 */
void millis_tasks::tarea_MSD() {
  // (Vacía por ahora)
}

#endif