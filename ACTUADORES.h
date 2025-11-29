#ifndef ACTUADORES_H
#define ACTUADORES_H

#include <Arduino.h> 
#include <ESP32Servo.h> 
#include <math.h> // Para la onda 'sin' del DAC

// --- PINES DEFINITIVOS ---
#define SERVO_PIN 14
// ==========================================================
// --- ¡PIN CAMBIADO! ---
// Usamos GPIO 25, que es un pin DAC (Digital-Analógico).
// Esto genera una señal "limpia" y NO interfiere con el servo.
// ==========================================================
#define BUZZER_PIN 25 

// --- Configuración del Servo ---
#define SERVO_CERRADO 0
#define SERVO_ABIERTO 90
#define TIEMPO_DISPENSADO 750 // 1 segundo abierto

// --- Objeto Servo ---
Servo miServo; 

class actuadores {
  public:
    bool modoNoche = false;

    /*
     * init()
     * Configura los pines de salida
     */
    void init() {
      // Configura el Buzzer (Pin DAC)
      pinMode(BUZZER_PIN, OUTPUT);
      dacWrite(BUZZER_PIN, 0); // Lo apaga (0V)
      
      // Configura el Servo
      miServo.attach(SERVO_PIN);
      miServo.write(SERVO_CERRADO); 
      Serial.println("   -> Actuadores (Servo y Buzzer) OK.");
    }

    /*
     * playDacMelody()
     * Toca una melodía simple usando dacWrite() (señal limpia)
     */
    void playDacMelody(int noteFreq, int duration) {
      if (modoNoche) return; // Modo No Molestar

      int period = 1000000 / noteFreq; // Período en microsegundos
      int cycles = (duration * 1000) / period;
      
      for (int i = 0; i < cycles; i++) {
        // Genera una onda cuadrada "limpia" en el DAC
        dacWrite(BUZZER_PIN, 128); // Sube el voltaje
        delayMicroseconds(period / 2);
        dacWrite(BUZZER_PIN, 0);   // Baja el voltaje
        delayMicroseconds(period / 2);
      }
    }

    /*
     * playMelodiaAlertaVacio()
     * Melodía para cuando el plato está vacío.
     */
    void playMelodiaAlertaVacio() {
      if (modoNoche) return; 
      Serial.println("   -> (Melodía: Plato Vacío!)");
      playDacMelody(2000, 100);
      delay(50);
      playDacMelody(2000, 100);
    }

    /*
     * dispensarComida()
     * ¡FUNCIÓN "ATÓMICA" Y ANTI-COLAPSO!
     * Toca la melodía (limpia) PRIMERO, y LUEGO mueve el servo.
     */
    void dispensarComida() {
      
      // --- PASO 1: LA MELODÍA (con DAC) ---
      if (!modoNoche) {
        Serial.println("   -> (Melodía: Dispensando...)");
        playDacMelody(1200, 150);
        delay(50);
        playDacMelody(1500, 150);
        delay(100); // Pausa para que la energía se estabilice
      }
      
      // --- PASO 2: EL MOVIMIENTO ---
      Serial.println("   -> Abriendo servo...");
      miServo.write(SERVO_ABIERTO); 
      delay(TIEMPO_DISPENSADO); 
      
      Serial.println("   -> Cerrando servo...");
      miServo.write(SERVO_CERRADO); 
      delay(500); // Dale tiempo al servo para que regrese
    }
};

#endif