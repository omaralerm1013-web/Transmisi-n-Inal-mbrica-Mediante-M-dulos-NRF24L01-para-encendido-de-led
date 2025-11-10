RECEPTOR:

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

// Declaremos los pines CE y el CSN
#define CE_PIN 9
#define CSN_PIN 10
#define LED_PIN 3        // LED que se controla con el botón remoto

// Variable con la dirección del canal (debe ser igual al emisor)
byte direccion[5] = {'c','a','n','a','l'};

// Creamos el objeto radio (NRF24L01)
RF24 radio(CE_PIN, CSN_PIN);

// Estructura para los datos a recibir (debe ser idéntica al emisor)
struct DatosRecibir {
  bool botonPresionado;
  float dato1;
  float dato2;
} datos;

// Variables de control
bool nrfConectado = false;
unsigned long ultimaRecepcion = 0;
unsigned long tiempoSinSenal = 0;
const unsigned long timeoutSenal = 1000; // 1 segundo sin señal = timeout

void setup()
{
  // Configuramos el pin de salida para el LED
  pinMode(LED_PIN, OUTPUT);
  
  // Inicializamos el puerto serie
  Serial.begin(9600);
  Serial.println("===================================");
  Serial.println("Receptor NRF24L01 - LED Pin 3");
  Serial.println("===================================");
  
  // Verificamos la conexión del NRF24L01
  verificarNRF24();
  
  // Si está conectado, configuramos
  if (nrfConectado) {
    configurarNRF24();
  }
  
  Serial.println("\n--- ESTADO INICIAL ---");
  mostrarEstado();
  Serial.println("======================\n");
  
  // Apagamos el LED al inicio
  digitalWrite(LED_PIN, LOW);
  
  if (nrfConectado) {
    Serial.println("✓ Esperando datos del emisor...\n");
  }
}

void loop()
{
  if (!nrfConectado) {
    // Si no está conectado, apagamos el LED
    digitalWrite(LED_PIN, LOW);
    Serial.println("✗ NRF24L01 no conectado - verifica las conexiones");
    delay(500);
    return;
  }
  
  // Verificamos si hay datos disponibles
  if (radio.available()) {
    // Leemos los datos
    radio.read(&datos, sizeof(datos));
    
    // Limpiamos buffer inmediatamente
    radio.flush_rx();
    
    // Actualizamos el tiempo de última recepción
    ultimaRecepcion = millis();
    tiempoSinSenal = 0;
    
    // Controlamos el LED según el estado del botón remoto
    if (datos.botonPresionado) {
      digitalWrite(LED_PIN, HIGH);  // LED ENCENDIDO
    } else {
      digitalWrite(LED_PIN, LOW);   // LED APAGADO
    }
    
    // Mostramos los datos recibidos
    Serial.print("✓ Recibido - Botón: ");
    Serial.print(datos.botonPresionado ? "PRESIONADO" : "Suelto    ");
    Serial.print(" | LED Pin 3: ");
    Serial.print(datos.botonPresionado ? "ON " : "OFF");
    Serial.print(" | T: ");
    Serial.print(datos.dato1, 2);
    Serial.print("s | A0: ");
    Serial.println(datos.dato2, 0);
    
  } else {
    // No hay datos disponibles
    tiempoSinSenal = millis() - ultimaRecepcion;
    
    // Si pasa mucho tiempo sin señal, apagamos el LED
    if (tiempoSinSenal > timeoutSenal && ultimaRecepcion > 0) {
      digitalWrite(LED_PIN, LOW);
      
      // Mostramos advertencia cada 2 segundos
      static unsigned long ultimaAdvertencia = 0;
      if (millis() - ultimaAdvertencia > 2000) {
        ultimaAdvertencia = millis();
        Serial.print("⚠ Sin señal durante ");
        Serial.print(tiempoSinSenal / 1000.0, 1);
        Serial.println(" segundos - LED apagado");
      }
    }
  }
  
  delay(10); // Pequeño delay
}

// Función para verificar conexión del NRF24L01
void verificarNRF24() {
  Serial.print("Verificando NRF24L01... ");
  
  // Pequeño delay para estabilización
  delay(100);
  
  if (radio.begin()) {
    // Intentamos una configuración básica
    delay(50);
    
    // Test de escritura/lectura de registro
    radio.setChannel(76);
    delay(10);
    
    if (radio.getChannel() == 76) {
      Serial.println("✓ CONECTADO Y FUNCIONANDO");
      nrfConectado = true;
    } else {
      Serial.println("✗ ERROR - Módulo no responde correctamente");
      nrfConectado = false;
    }
  } else {
    Serial.println("✗ ERROR - No se puede inicializar");
    Serial.println("  Verifica las conexiones:");
    Serial.println("  - CE  -> Pin 9");
    Serial.println("  - CSN -> Pin 10");
    Serial.println("  - SCK -> Pin 13");
    Serial.println("  - MOSI -> Pin 11");
    Serial.println("  - MISO -> Pin 12");
    Serial.println("  - VCC -> 3.3V ⚠");
    Serial.println("  - GND -> GND");
    nrfConectado = false;
  }
}

// Función para configurar el NRF24L01
void configurarNRF24() {
  Serial.println("\nConfigurando NRF24L01...");
  
  // Configuración paso a paso con delays
  delay(50);
  
  // Configuraciones (deben coincidir con el emisor)
  radio.setPALevel(RF24_PA_LOW);
  delay(10);
  
  radio.setDataRate(RF24_250KBPS);
  delay(10);
  
  radio.setChannel(76);
  delay(10);
  
  // Auto-ACK desactivado para evitar bloqueos
  radio.setAutoAck(false);
  radio.setRetries(5, 5);
  delay(10);
  
  // Entramos en modo de recepción
  radio.openReadingPipe(1, direccion);
  delay(10);
  
  // Iniciamos la escucha
  radio.startListening();
  delay(50);
  
  Serial.println("✓ Configuración completada");
  Serial.println("  - Modo: RECEPCIÓN");
  Serial.println("  - Canal: 76");
  Serial.println("  - LED: Pin 3");
  
  // Limpiamos cualquier dato residual
  radio.flush_rx();
}

// Función para mostrar el estado del sistema
void mostrarEstado() {
  Serial.println("\nNRF24L01: " + String(nrfConectado ? "✓ OK" : "✗ FALLO"));
  Serial.println("LED:      Pin 3");
  Serial.println("\nSistema:  " + String(nrfConectado ? "✓ LISTO PARA RECIBIR" : "✗ NO LISTO"));
}
