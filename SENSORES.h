#ifndef SENSORES_H
#define SENSORES_H

#include <Arduino.h>
#include <BH1750.h> // Librería para el Sensor de Luz

// ==========================================================
// --- ¡PINES CAMBIADOS! ---
// Como el Buzzer se movió a 25 (DAC), el Ultrasónico
// se mueve a los pines 32 y 33.
// ==========================================================
#define TRIGGER_PIN 32
#define ECHO_PIN 33
#define TOUCH_PIN 13 // Pin Táctil (GPIO 13)

#define VELOCIDAD_SONIDO 0.034

// --- OBJETOS DE SENSORES ---
BH1750 lightMeter;
bool luzSensorOK = false; // Flag para saber si el sensor se conectó

class sensors {
  public: 
    // --- FUNCIONES PÚBLICAS ---
    void sensconfi(void);         // Configura los pines
    float getDistanciaPlato(void); // Mide el ultrasónico
    bool leerPulsador(void);      // Lee el táctil
    float getNivelDeLuz(void);    // Lee el BH1750
};

/*
 * sensconfi()
 * Configura los pines de los sensores.
 */
void sensors::sensconfi(void){
  // 1. Ultrasónico (Pines nuevos)
  pinMode ( TRIGGER_PIN, OUTPUT ); 
  pinMode ( ECHO_PIN, INPUT ); 
  
  // 2. Sensor Táctil (con PULLDOWN anti-ruido)
  pinMode ( TOUCH_PIN, INPUT_PULLDOWN ); 
  
  // 3. Sensor de Luz (BH1750)
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    Serial.println("   -> Sensor de Luz (BH1750)... OK.");
    luzSensorOK = true;
  } else {
    Serial.println("   -> ADVERTENCIA: Sensor de Luz (BH1750) no encontrado.");
    luzSensorOK = false;
  }
}

/*
 * getDistanciaPlato()
 * Mide el sensor ultrasónico.
 */
float sensors::getDistanciaPlato(){
  digitalWrite ( TRIGGER_PIN, LOW );
  delayMicroseconds ( 2 );
  digitalWrite ( TRIGGER_PIN, HIGH );
  delayMicroseconds ( 10 );
  digitalWrite ( TRIGGER_PIN, LOW );
  
  long duracion = pulseIn ( ECHO_PIN, HIGH, 25000 ); // Timeout de 25ms
  
  if (duracion == 0) return 999.0; // 999.0 significa "fuera de rango"
  
  float distancia = duracion * VELOCIDAD_SONIDO / 2;
  return distancia;
}

/*
 * leerPulsador()
 * Lee el sensor táctil.
 */
bool sensors::leerPulsador() {
  // Usa digitalRead() (simple) y el PULLDOWN para evitar falsos positivos
  return (digitalRead(TOUCH_PIN) == HIGH);
}

/*
 * getNivelDeLuz()
 * Lee el sensor BH1750.
 */
float sensors::getNivelDeLuz() {
  if (!luzSensorOK) return -1.0; 
  if (lightMeter.measurementReady()) {
    return lightMeter.readLightLevel();
  }
  return -1.0; // Devuelve -1 si no hay lectura lista
}

#endif