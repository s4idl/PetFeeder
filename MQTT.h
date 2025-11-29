#ifndef MQTT_H
#define MQTT_H

#include <Arduino.h>
#include <WiFi.h>
WiFiClient ESP32_WIFI;

#include "PubSubClient.h"
PubSubClient client ( ESP32_WIFI );

// --- Credenciales y Topics (Canales) ---
#define HOTSPOT_WIFI   "said"
#define HOTSPOT_PWD    "holasoyyo"
#define MQTT_SERVER    "broker.hivemq.com"
#define MQTT_PORT      1883

// Canales MQTT (Nombres de los "chats")
#define TOPIC_ESTADO   "/petfeeder/IOTeam/estado"
#define TOPIC_COMANDOS "/petfeeder/IOTeam/comandos"
#define TOPIC_HORARIOS "/petfeeder/IOTeam/horarios"

// Timer para la reconexión "amable"
unsigned long tiempoAnteriorMQTT = 0;
#define INTERVALO_RECONEXION_MQTT 3000 // Intentar reconectar cada 3 seg

// Hacemos "visibles" los objetos y flags globales que necesitamos
extern PantallaLCD miDisplay; 
extern bool dispensadoMQTTFlag; 
extern bool skipProximaComidaFlag;
extern reloj miReloj; // Para guardar los horarios


class MQTT {
  public:
    void subscribe_MQTT ( void );
    bool publish_MQTT ( String topic, String mensaje );
    void reconnect_MQTT ( void ); // Lógica "amable" anti-colapso
    void setup_WiFi ( void );     // Con "timeout" y feedback en LCD
    void set_MQTT_server ( void );
    void set_MQTT_callback ( void );
    static void callback ( char* , byte* , unsigned int );
};

/*
 * set_MQTT_server() / set_MQTT_callback()
 */
void MQTT :: set_MQTT_server ( void ) {
  client.setServer ( MQTT_SERVER, MQTT_PORT );
}
void MQTT :: set_MQTT_callback ( void ) {
  client.setCallback(callback);
}

/*
 * subscribe_MQTT()
 */
void MQTT :: subscribe_MQTT ( void ) {
  client.subscribe(TOPIC_COMANDOS);
  client.subscribe(TOPIC_HORARIOS);
  Serial.println("   -> Suscrito a los topics de comandos y horarios.");
}

/*
 * publish_MQTT()
 */
bool MQTT :: publish_MQTT(String topic, String mensaje) {
  if (client.connected()) {
    return client.publish(topic.c_str(), mensaje.c_str());
  }
  return false;
}

/*
 * reconnect_MQTT()
 */
void MQTT :: reconnect_MQTT ( void ) {
  if ( client.connected ( ) ) {
    client.loop ( );
    return;
  }
  if (millis() - tiempoAnteriorMQTT < INTERVALO_RECONEXION_MQTT) {
    return;
  }
  tiempoAnteriorMQTT = millis();
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[MQTT] WiFi desconectado. Reintentando...");
    WiFi.begin(HOTSPOT_WIFI, HOTSPOT_PWD);
    int intentosWifi = 0;
    while(WiFi.status() != WL_CONNECTED && intentosWifi < 4) {
      delay(500);
      intentosWifi++;
    }
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[MQTT] Reintento de WiFi falló.");
      return; 
    }
    Serial.println("[MQTT] ¡WiFi reconectado!");
  }

  Serial.print ( F ( "[MQTT] Conectando al servidor..." ) );
  if ( client.connect ( "ESP32_PetFeeder_Said" ) ) { 
    Serial.println ( F ( "¡Éxito!" ) );
    subscribe_MQTT ( );
  } else {
    Serial.print ( F ( "Fallo, tipo de error: " ) );
    Serial.println ( client.state ( ) );
  }
}

/*
 * setup_WiFi()
 */
void MQTT :: setup_WiFi ( void ) {
  delay ( 10 );
  Serial.print ( F ( "   -> Configurando WiFi y conectando a: " ) );
  Serial.println(HOTSPOT_WIFI);
  miDisplay.mostrarTexto("Conectando WiFi", HOTSPOT_WIFI);
  
  WiFi.begin ( HOTSPOT_WIFI, HOTSPOT_PWD );
  
  Serial.print("   -> Intentando conectar (20s max)");
  int intentos = 0;
  while ( WiFi.status ( ) != WL_CONNECTED && intentos < 40) { 
    delay ( 500 );
    Serial.print ( F ( "." ) );
    intentos++;
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\n   -> ADVERTENCIA: No se pudo conectar al WiFi. (Modo Offline)");
    miDisplay.mostrarTexto("ERROR: No WiFi", "Modo Offline");
    delay(2000);
  } else {
    Serial.println("\n   -> WiFi conectado!");
    Serial.print("   -> IP: ");
    Serial.println(WiFi.localIP());
    miDisplay.mostrarTexto("WiFi Conectado!", WiFi.localIP().toString());
    delay(2000);
  }
}

/*
 * callback()
 * ¡El receptor de comandos!
 */
void MQTT :: callback(char* topic, byte* message, unsigned int length) {
  String messageTemp;
  for ( int i = 0; i < length; i++ ) {
    messageTemp += (char)message[i];
  }
  String topicStr = String(topic);
  
  Serial.print("[MQTT] Mensaje recibido en topic: ");
  Serial.println(topicStr);
  Serial.print("[MQTT] Payload: ");
  Serial.println(messageTemp);

  // --- LÓGICA DE COMANDOS ---
  
  // 1. ¿Es un comando (FEED o SKIP_MEAL)?
  if (topicStr == TOPIC_COMANDOS) {
    if (messageTemp == "FEED") {
      Serial.println("[MQTT] Comando 'FEED' recibido. Activando flag.");
      dispensadoMQTTFlag = true;
    }
    else if (messageTemp == "SKIP_MEAL") {
      Serial.println("[MQTT] Comando 'SKIP_MEAL' recibido. Saltando próxima comida.");
      skipProximaComidaFlag = true;
      
      // ==========================================================
      // --- ¡ARREGLO DEL BUG DEL LCD! ---
      // Le decimos al reloj que recalcule la próxima hora AHORA.
      miReloj.calcularProximaHora();
      // ==========================================================
    }
  }
  // 2. ¿Es una nueva lista de horarios?
  else if (topicStr == TOPIC_HORARIOS) {
    Serial.println("[MQTT] Nuevos horarios recibidos. Guardando...");
    miReloj.guardarHorariosSD(messageTemp);
  }
}

#endif