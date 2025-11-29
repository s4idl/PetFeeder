#ifndef JSON_H
#define JSON_H
#include <ArduinoJson.h>

// El tamaño del documento JSON que enviaremos
DynamicJsonDocument docJson(1024);

class jsonFactory {
  public:
    // ==========================================================
    // --- ¡FUNCIÓN ACTUALIZADA! ---
    // Ahora incluye todos los datos de estado para la App Web
    // ==========================================================
    String jsonmake(String hora, String fecha, String plato, float lux, bool noche, String prox);
};
 

String jsonFactory::jsonmake(String hora, String fecha, String plato, float lux, bool noche, String prox) { 
  // Limpia el documento anterior
  docJson.clear();
  
  // Añade los datos
  docJson["hora"] = hora;
  docJson["fecha"] = fecha;
  docJson["estadoPlato"] = plato; // "Lleno" o "Vacio"
  docJson["luz_lux"] = lux;
  docJson["modoNoche"] = noche; // true o false
  docJson["proximaHora"] = prox; // "08:00" o "N/A"
  
  String jsonGenerado = "";
  serializeJsonPretty(docJson, jsonGenerado);
  
  return jsonGenerado;
}

#endif