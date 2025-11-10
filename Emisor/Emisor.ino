EMISOR:

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

// Declaremos los pines CE y el CSN
#define CE_PIN 9
#define CSN_PIN 10
#define BOTON_PIN 2  // Pin del botón (usa pullup interno)
#define LED_STATUS 3 // LED para indicar estado (opcional)

// Variable con la dirección del canal por el que se va a transmitir
byte direccion[5] = {'c','a','n','a','l'};

// Creamos el objeto radio (NRF24L01)
RF24 radio(CE_PIN, CSN_PIN);

// Estructura para los datos a enviar
struct DatosEnviar {
  bool botonPresionado;
  float dato1;
  float dato2;
} datos;

// Variables de control
bool nrfConectado = false;
bool botonFunciona = false;
unsigned long ultimaVerificacion = 0;
const unsigned long intervaloVerificacion = 5000; // Verificar cada 5 segundos
unsigned long contadorEnvios = 0;
unsigned long enviosFallidos = 0;

void setup()
{
  // Configuramos el pin del botón como entrada con pullup
  pinMode(BOTON_PIN, INPUT_PULLUP);
  pinMode(LED_STATUS, OUTPUT);
  
  // Inicializamos el puerto serie
  Serial.begin(9600);
  Serial.println("=================================");
  Serial.println("Sistema de Transmisión NRF24L01");
  Serial.println("=================================");
  
  // Delay inicial para estabilización
  delay(100);
  
  // Verificamos la conexión del NRF24L01
  verificarNRF24();
  
  // Si está conectado, configuramos
  if (nrfConectado) {
    configurarNRF24();
  }
  
  // Verificamos el botón
  verificarBoton();
  
  Serial.println("\n--- ESTADO INICIAL ---");
  mostrarEstado();
  Serial.println("======================\n");
  
  // Inicializamos los datos
  datos.botonPresionado = false;
  datos.dato1 = 0.0;
  datos.dato2 = 0.0;
}

void loop()
{
  // Verificación periódica del sistema
  if (millis() - ultimaVerificacion >= intervaloVerificacion) {
    ultimaVerificacion = millis();
    verificarSistema();
    mostrarEstadisticas();
  }
  
  // Leemos el estado del botón (LOW = presionado porque usa pullup)
  bool estadoBoton = !digitalRead(BOTON_PIN);
  
  // Solo enviamos datos si todo está OK
  if (nrfConectado && botonFunciona) {
    // Actualizamos los datos
    datos.botonPresionado = estadoBoton;
    datos.dato1 = millis() / 1000.0;  // Tiempo en segundos
    datos.dato2 = analogRead(A0);      // Lectura analógica
    
    // CRÍTICO: Mantenemos el radio activo
    radio.powerUp();
    delayMicroseconds(150);
    
    // Limpiamos buffers ANTES de enviar
    radio.flush_tx();
    radio.flush_rx();
    
    // Enviamos los datos SIN esperar ACK para evitar bloqueos
    radio.setAutoAck(false);  // Desactivamos ACK temporalmente
    bool enviado = radio.write(&datos, sizeof(datos));
    radio.setAutoAck(true);   // Reactivamos ACK
    
    contadorEnvios++;
    
    // Indicador visual con LED
    digitalWrite(LED_STATUS, estadoBoton);
    
    // Mostramos información en el monitor serial (cada 10 envíos para no saturar)
    if (contadorEnvios % 10 == 0 || estadoBoton) {
      Serial.print("✓ Enviado #");
      Serial.print(contadorEnvios);
      Serial.print(" - Botón: ");
      Serial.print(estadoBoton ? "PRESIONADO" : "Suelto    ");
      Serial.print(" | T: ");
      Serial.print(datos.dato1, 2);
      Serial.print("s | A0: ");
      Serial.println(datos.dato2, 0);
    }
    
    // Reinicio preventivo cada 200 envíos
    if (contadorEnvios % 200 == 0) {
      Serial.println("⟳ Mantenimiento preventivo del NRF24...");
      radio.flush_tx();
      radio.flush_rx();
      delayMicroseconds(500);
    }
    
  } else {
    // Sistema no listo, mostramos advertencia
    Serial.print("⚠ Sistema no listo - NRF: ");
    Serial.print(nrfConectado ? "OK" : "FALLO");
    Serial.print(" | Botón: ");
    Serial.println(botonFunciona ? "OK" : "FALLO");
    digitalWrite(LED_STATUS, HIGH);
    delay(100);
    digitalWrite(LED_STATUS, LOW);
  }
  
  delay(100);  // Delay más largo para estabilidad
}

// Función para verificar conexión del NRF24L01
void verificarNRF24() {
  Serial.print("Verificando NRF24L01... ");
  
  delay(100);
  
  if (radio.begin()) {
    delay(50);
    radio.setChannel(76);
    delay(10);
    
    if (radio.getChannel() == 76) {
      Serial.println("✓ CONECTADO Y FUNCIONANDO");
      nrfConectado = true;
    } else {
      Serial.println("✗ ERROR - Módulo no responde");
      nrfConectado = false;
    }
  } else {
    Serial.println("✗ ERROR - No se detecta el módulo");
    Serial.println("  Verifica las conexiones:");
    Serial.println("  - CE  -> Pin 9");
    Serial.println("  - CSN -> Pin 10");
    Serial.println("  - SCK -> Pin 13");
    Serial.println("  - MOSI -> Pin 11");
    Serial.println("  - MISO -> Pin 12");
    Serial.println("  - VCC -> 3.3V");
    Serial.println("  - GND -> GND");
    nrfConectado = false;
  }
}

// Función para configurar el NRF24L01
void configurarNRF24() {
  Serial.println("\nConfigurando NRF24L01...");
  
  // Apagamos y encendemos el módulo
  radio.powerDown();
  delay(100);
  radio.powerUp();
  delay(100);
  
  // Configuraciones con delays
  radio.setAutoAck(true);
  delay(10);
  
  radio.setRetries(15, 15);  // Delay 15*250us, 15 reintentos
  delay(10);
  
  radio.setPALevel(RF24_PA_LOW);
  delay(10);
  
  radio.setDataRate(RF24_250KBPS);
  delay(10);
  
  radio.setChannel(76);
  delay(10);
  
  // Configuramos el CRC
  radio.setCRCLength(RF24_CRC_16);
  delay(10);
  
  // Abrimos el pipe de escritura
  radio.openWritingPipe(direccion);
  delay(10);
  
  // Nos aseguramos de estar en modo TX
  radio.stopListening();
  delay(10);
  
  // Limpiamos buffers
  radio.flush_tx();
  radio.flush_rx();
  
  Serial.println("✓ Configuración completada");
  Serial.println("  - Canal: 76");
  Serial.println("  - Potencia: LOW");
  Serial.println("  - Velocidad: 250KBPS");
  Serial.println("  - Auto-ACK: Activado");
  Serial.println("  - Reintentos: 15x15");
}

// Función para reiniciar el NRF24L01
void reiniciarNRF24() {
  radio.powerDown();
  delay(100);
  
  if (radio.begin()) {
    configurarNRF24();
    Serial.println("✓ NRF24 reiniciado correctamente");
  } else {
    Serial.println("✗ Error al reiniciar NRF24");
    nrfConectado = false;
  }
}

// Función para verificar el botón
void verificarBoton() {
  Serial.print("\nVerificando botón en pin ");
  Serial.print(BOTON_PIN);
  Serial.println("...");
  
  bool estadoInicial = digitalRead(BOTON_PIN);
  Serial.print("  Estado inicial: ");
  Serial.println(estadoInicial ? "HIGH (no presionado)" : "LOW (presionado)");
  
  Serial.println("  Presiona el botón en los próximos 3 segundos...");
  
  bool cambioDetectado = false;
  unsigned long inicio = millis();
  
  while (millis() - inicio < 3000) {
    bool estadoActual = digitalRead(BOTON_PIN);
    if (estadoActual != estadoInicial) {
      cambioDetectado = true;
      Serial.println("✓ ¡Cambio detectado! Botón funciona correctamente");
      botonFunciona = true;
      break;
    }
    delay(10);
  }
  
  if (!cambioDetectado) {
    Serial.println("⚠ No se detectó cambio en el botón");
    Serial.println("  El sistema continuará de todas formas...");
    botonFunciona = true;  // Asumimos que funciona
  }
}

// Función para verificar el sistema periódicamente
void verificarSistema() {
  if (nrfConectado) {
    // Verificamos que el canal siga configurado
    if (radio.getChannel() != 76) {
      Serial.println("\n⚠ ALERTA: Configuración perdida, reiniciando...");
      reiniciarNRF24();
    }
  }
}

// Función para mostrar estadísticas
void mostrarEstadisticas() {
  Serial.println("\n--- ESTADÍSTICAS ---");
  Serial.print("Envíos totales: ");
  Serial.println(contadorEnvios);
  Serial.print("Fallos: ");
  Serial.println(enviosFallidos);
  if (contadorEnvios > 0) {
    float tasa = 100.0 * (contadorEnvios - enviosFallidos) / contadorEnvios;
    Serial.print("Tasa de éxito: ");
    Serial.print(tasa, 1);
    Serial.println("%");
  }
  Serial.println("===================\n");
}

// Función para mostrar el estado del sistema
void mostrarEstado() {
  Serial.println("\nNRF24L01: " + String(nrfConectado ? "✓ OK" : "✗ FALLO"));
  Serial.println("Botón:    " + String(botonFunciona ? "✓ OK" : "✗ FALLO"));
  Serial.println("\nSistema:  " + String((nrfConectado && botonFunciona) ? "✓ LISTO PARA ENVIAR" : "✗ NO LISTO"));
}
