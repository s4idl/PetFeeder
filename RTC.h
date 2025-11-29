#ifndef RTC_H
#define RTC_H

#include "RTClib.h"
#include <Arduino.h>
#include <Wire.h>
#include <SD.h>
#include <ArduinoJson.h>
#include <time.h> // Necesario para la sincronización NTP

// ==========================================================
// --- CONFIGURACIÓN NTP (ZONA CENTRO DE MÉXICO) ---
// ==========================================================
#define NTP_SERVER "pool.ntp.org"
#define GMT_OFFSET_SEC 	-21600 // -6 horas (México Central)
#define DAYLIGHT_OFFSET_SEC 0    // Horario de verano ya NO se usa en México
// ==========================================================

// --- OBJETOS ---
RTC_DS1307 rtc;
#define HORARIOS_JSON_PATH "/horarios.json" // Ruta en la SD

// Hacemos "visible" el interruptor global de la SD
// ==========================================================
// --- ¡BUG DE TIPOGRAFÍA CORREGIDO! ---
// Se cambió 'sdCargadaOaK' por 'sdCargadaOK'
extern bool sdCargadaOK; 
// ==========================================================
extern bool skipProximaComidaFlag; // Flag para "Cancelar Comida"

class reloj {
  public:
    // --- Variables de Estado del Reloj ---
    String hora = "00:00:00";
    String fecha = "00:00:00";
    String horarios[10];
    int numHorarios = 0;
    String proximaHora = "N/A";

    // Arreglo Bug "Metralleta"
    String ultimoMinutoDispensado = "";
    
    // --- Funciones del Reloj ---
    void configRTC();
    void actualizarHoraYFecha();
    void cargarHorariosSD();
    bool guardarHorariosSD(String jsonString); 
    void calcularProximaHora(); 
    bool esHoraDeDispensar();
    
    // ==========================================================
    // --- ¡NUEVA FUNCIÓN! ---
    // Sincroniza el RTC usando el Servidor de Tiempo de Internet
    // ==========================================================
    void sincronizarHoraNTP(); 
};

/*
 * configRTC()
 */
void reloj::configRTC() {
  if (!rtc.begin()) {
    Serial.println("   -> FATAL: No se detecta el modulo RTC. Revisa conexiones.");
    while (1);
  }
  
  if (!rtc.isrunning()) {
    Serial.println("   -> RTC no estaba corriendo. AJUSTANDO A TIEMPO DE COMPILACION (TEMPORAL)...");
    // Esto es un respaldo si no hay Internet
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__))); 
  } else {
    Serial.println("   -> RTC OK.");
  }

  // Comprueba la hora que está usando (para verificar la batería)
  DateTime now = rtc.now();
  Serial.print("   -> HORA INICIAL DEL RTC: ");
  Serial.print(now.day()); Serial.print("/");
  Serial.print(now.month()); Serial.print("/");
  Serial.print(now.year()); Serial.print(" ");
  Serial.print(now.hour()); Serial.print(":");
  Serial.print(now.minute()); Serial.print(":");
  Serial.println(now.second());
}

// ==========================================================
// --- FUNCIÓN NTP (MODIFICADA) ---
// ==========================================================
void reloj::sincronizarHoraNTP() {
    Serial.println("[NTP] Intentando sincronizar hora...");
    
    // 1. Configura la conexión al servidor NTP
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    
    struct tm timeinfo;
    // 2. Espera hasta obtener la hora (máximo 10 segundos)
    if (!getLocalTime(&timeinfo, 10000)) { 
        Serial.println("[NTP] ERROR: No se pudo obtener la hora NTP. Saltando ajuste.");
        return;
    }
    
    // 3. Convierte la hora de Internet a un objeto DateTime
    DateTime ntpTime(
        timeinfo.tm_year + 1900, 
        timeinfo.tm_mon + 1, 
        timeinfo.tm_mday, 
        timeinfo.tm_hour, 
        timeinfo.tm_min, 
        timeinfo.tm_sec
    );

    // 4. Ajusta el RTC con la hora de Internet
    rtc.adjust(ntpTime);
    
    // 5. Verifica el ajuste
    Serial.print("[NTP] RTC ajustado a la hora de Internet: ");
    Serial.print(ntpTime.hour()); Serial.print(":");
    Serial.println(ntpTime.minute());
}
// ==========================================================

/*
 * actualizarHoraYFecha()
 */
void reloj::actualizarHoraYFecha() {
  DateTime now = rtc.now();
  hora = (now.hour() < 10 ? "0" + String(now.hour()) : String(now.hour()));
  hora += ":";
  hora += (now.minute() < 10 ? "0" + String(now.minute()) : String(now.minute()));
  hora += ":";
  hora += (now.second() < 10 ? "0" + String(now.second()) : String(now.second()));
  fecha = (now.day() < 10 ? "0" + String(now.day()) : String(now.day()));
  fecha += "/";
  fecha += (now.month() < 10 ? "0" + String(now.month()) : String(now.month()));
  fecha += "/";
  fecha += String(now.year());
}

/*
 * cargarHorariosSD()
 */
void reloj::cargarHorariosSD() {
  if (!sdCargadaOK) {
    Serial.println("   -> ADVERTENCIA: No se pueden cargar horarios (SD falló).");
    numHorarios = 0;
    proximaHora = "N/A";
    return;
  }
  File file = SD.open(HORARIOS_JSON_PATH);
  if (!file) {
    Serial.println("   -> ADVERTENCIA: No se encontró 'horarios.json'.");
    numHorarios = 0;
    proximaHora = "N/A";
    return;
  }
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, file);
  if (error) {
    Serial.println("   -> ERROR: No se pudo leer 'horarios.json'.");
    file.close();
    return;
  }
  JsonArray array = doc.as<JsonArray>();
  numHorarios = 0;
  for (JsonVariant v : array) {
    if (numHorarios < 10) { 
      horarios[numHorarios] = v.as<String>();
      numHorarios++;
    }
  }
  file.close();
  Serial.print("   -> Horarios cargados desde SD: ");
  Serial.println(numHorarios);
  
  skipProximaComidaFlag = false; 
  calcularProximaHora();
}


/*
 * guardarHorariosSD()
 */
bool reloj::guardarHorariosSD(String jsonString) {

  // --- PASO 1: Intentamos guardar en la SD (si funciona) ---
  if (sdCargadaOK) {
    SD.remove(HORARIOS_JSON_PATH);
    File file = SD.open(HORARIOS_JSON_PATH, FILE_WRITE);
    if (!file) {
      Serial.println("   -> ERROR: No se pudo escribir 'horarios.json'.");
    } else {
      file.print(jsonString);
      file.close();
      Serial.println("   -> ¡Nuevos horarios guardados en SD!");
    }
  } else {
    Serial.println("   -> ADVERTENCIA: SD falló. Guardando horarios solo en RAM.");
  }
  
  // --- PASO 2: Parsear el JSON y actualizar la RAM (SIEMPRE) ---
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, jsonString);
  if (error) {
    Serial.println("   -> ERROR: JSON de horarios inválido. No se actualizó la RAM.");
    return false;
  }
  
  JsonArray array = doc.as<JsonArray>();
  numHorarios = 0;
  for (JsonVariant v : array) {
    if (numHorarios < 10) { 
      horarios[numHorarios] = v.as<String>();
      numHorarios++;
    }
  }
  
  Serial.print("   -> Horarios actualizados en RAM: ");
  Serial.println(numHorarios);
  
  // --- PASO 3: Calcular la próxima hora ---
  skipProximaComidaFlag = false; 
  calcularProximaHora(); 
  return true;
}


/*
 * esHoraDeDispensar()
 */
bool reloj::esHoraDeDispensar() {
  if (numHorarios == 0) return false; 
  
  String horaMinutoActual = hora.substring(0, 5); // Ej: "09:15"

  // Arreglo "Metralleta"
  if (horaMinutoActual == ultimoMinutoDispensado) {
    return false;
  }
  
  // El trigger programado SOLO se activa si la hora actual
  // es la misma que la próxima hora mostrada en el LCD.
  if (horaMinutoActual == proximaHora) {
      
    // Revisa si el usuario canceló esta comida
    if (skipProximaComidaFlag) {
      Serial.println("[HORARIO] Coincidencia encontrada, pero fue cancelada por el usuario.");
      skipProximaComidaFlag = false; 
      return false;
    }
    
    Serial.print("[HORARIO] ¡Coincidencia de horario encontrada!: ");
    Serial.println(horaMinutoActual);
    
    ultimoMinutoDispensado = horaMinutoActual; // Guarda este minuto
    return true;
  }
  
  return false;
}

/*
 * calcularProximaHora()
 */
void reloj::calcularProximaHora() {
  if (numHorarios == 0) {
    proximaHora = "N/A";
    return;
  }

  // Define el "punto de partida" para la búsqueda.
  String horaDePartida;
  
  if (skipProximaComidaFlag) {
    // Si estamos "saltando" (SKIP_MEAL), nuestro punto de partida es la hora que está en el LCD.
    horaDePartida = proximaHora; 
    Serial.print("[RELOJ] Flag SKIP detectado. Buscando después de: ");
    Serial.println(horaDePartida);
  } else {
    // Si no estamos saltando (arranque/post-dispensa), usamos la hora actual.
    horaDePartida = hora.substring(0, 5);
  }

  // --- Lógica de "Carrusel" ---
  String proximaHoraEncontrada = "N/A"; 
  
  // 1. Buscamos la próxima hora *después* de nuestra horaDePartida
  for (int i = 0; i < numHorarios; i++) {
    // Busca la primera hora que sea MAYOR que nuestro punto de partida
    if (horarios[i] > horaDePartida) {
      proximaHoraEncontrada = horarios[i]; 
      break; // Encontramos la primera, salimos.
    }
  }

  // 2. Si no encontramos ninguna, es la primera de mañana.
  if (proximaHoraEncontrada == "N/A") {
    proximaHoraEncontrada = horarios[0]; // La primera hora del array
  }
  
  // 3. Reseteamos el flag de "SKIP" porque ya lo usamos.
  skipProximaComidaFlag = false;

  // 4. Actualizamos la variable global
  proximaHora = proximaHoraEncontrada;
  Serial.print("[RELOJ] Próxima hora programada actualizada a: ");
  Serial.println(proximaHora);
}

#endif