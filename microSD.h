#ifndef MicroSD_h
#define MicroSD_h

#include <Arduino.h>
#include <SD.h>
#include <SPI.h>

#define MICROSD_PIN 5 // Pin CS
File MicroSD_File;

// Hacemos "visible" el interruptor global
extern bool sdCargadaOK; 

class MicroSD  {
  public:
    String filename = "/datalog.txt"; // Archivo de registro
    
  public:
    void MicroSD_init ( void );
    void SaveFile ( String );
};

/*
 * MicroSD_init()
 * ¡MODIFICADO CON BYPASS!
 * Intenta iniciar la SD, pero si falla, solo
 * actualiza el flag 'sdCargadaOK' y continúa.
 * ¡YA NO BLOQUEA EL ARRANQUE!
 */
void MicroSD::MicroSD_init ( void ){
    if ( !SD.begin ( MICROSD_PIN ) ) {
        Serial.println ( F ( "   -> ADVERTENCIA: Falló MicroSD. (Modo sin SD)"  ));
        sdCargadaOK = false; // <-- El Bypass
    } else {
        Serial.println ( F ( "   -> MicroSD OK." ) );
        sdCargadaOK = true; // <-- La SD SÍ funciona
    }
}

/*
 * SaveFile()
 * Guarda una línea de texto en el 'datalog.txt'
 */
void MicroSD :: SaveFile ( String msg ) {
    // Si la SD no funciona, no intentes guardar.
    if (!sdCargadaOK) return; 
    
    MicroSD_File = SD.open ( filename, FILE_APPEND );
    if ( MicroSD_File ) {
        MicroSD_File.println ( msg );
        MicroSD_File.close ( );
        Serial.println ( "   -> [SD] Log guardado." );
    } else {
        Serial.print ( F ( "   -> [SD] ¡Fallo al abrir el archivo! " ) );
        Serial.println ( filename );
    }
}

#endif