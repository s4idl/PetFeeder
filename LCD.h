#ifndef LCD_h
#define LCD_h

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

class PantallaLCD {
  public:
    // Dirección 0x27, 16 columnas, 2 filas
    LiquidCrystal_I2C lcd = LiquidCrystal_I2C(0x27, 16, 2);  

    /*
     * init()
     * Enciende el LCD y la luz de fondo
     */
    void init() {
      lcd.init();
      lcd.backlight();
      lcd.clear();
    }

    /*
     * mostrarTexto()
     * Función principal para escribir en el LCD.
     * Se asegura de que quepa en 16x2.
     */
    void mostrarTexto(String linea1, String linea2) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(linea1.substring(0, 16)); // Corta a 16 caracteres
      lcd.setCursor(0, 1);
      lcd.print(linea2.substring(0, 16)); // Corta a 16 caracteres
    }
};

#endif