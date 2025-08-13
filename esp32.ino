#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>

//  CONFIGURACIÓN WIFI/MQTT 
const char* ssid = "INFINITUMB8AF";
const char* password = "Pzv9ZmmqhA";
const char* mqtt_server = "7cb9f18d3e9a47f5b431527eec8753a5.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_username = "tristan";
const char* mqtt_password = "Tris12345";

//  TÓPICOS MQTT  
const char* CONTROL_SERVO_TOPIC = "control-servo";
const char* CONTROL_BOMBA_TOPIC = "control-bomba";
const char* LLUVIA_TOPIC = "sensor-lluvia";
const char* HUMEDAD_TOPIC = "sensor-humedad";
const char* NIVEL_TOPIC = "sensor-nivel";
const char* ESTADO_BOMBA_TOPIC = "estado-bomba";
const char* MODO_SERVO_TOPIC = "modo-servo";
const char* MODO_BOMBA_TOPIC = "modo-bomba";

//  HARDWARE  
const int pinServo = 26;
const int pinBomba = 25;
const int pinHumedad = 34;
const int pinSensorLluvia = 35;
const int pinTrigger = 32;
const int pinEcho = 33;
    
//  PARÁMETROS AJUSTABLES  
#define UMBRAL_LLUVIA 1500   
#define UMBRAL_HUMEDAD 2300  
#define DISTANCIA_LLENO 2   
#define DISTANCIA_BLOQUEO 3   
#define DISTANCIA_VACIO 20   
#define TIEMPO_CIERRE 5000    

// Ángulos servo
const int anguloAbierto = 180;
const int anguloCerrado = 0;

//  CERTIFICADO SSL  
static const char* root_ca PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
)EOF";

//  VARIABLES GLOBALES 
Servo compuerta;
WiFiClientSecure espClient;
PubSubClient client(espClient);
unsigned long ultimaDeteccion = 0;
bool compuertaAbierta = false;
bool bombaActiva = false;
bool sistemaInicializado = false;

// Variables de control 
bool modoAutomaticoServo = true;    
bool modoManualServo = false;       
bool modoAutomaticoBomba = true;    
bool modoManualBomba = false;       

//  FUNCIONES HC-SR04  
float medirNivel() {
  digitalWrite(pinTrigger, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrigger, LOW);
  
  float distancia = pulseIn(pinEcho, HIGH) / 58.0; 
  return constrain(distancia, DISTANCIA_LLENO, DISTANCIA_VACIO);
}

//  CONTROL SERVO  
void controlarCompuerta(int angulo) {
  if (!compuerta.attached()) compuerta.attach(pinServo, 500, 2400);
  compuerta.write(angulo);
  compuertaAbierta = (angulo == anguloAbierto);
  delay(300);
}

//  CONTROL BOMBA  
void controlarBomba(bool estado) {
  digitalWrite(pinBomba, estado ? LOW : HIGH); 
  bombaActiva = estado;
  client.publish(ESTADO_BOMBA_TOPIC, estado ? "0" : "1");
  Serial.printf("Bomba %s | Relé: %s\n",   
                estado ? "ACTIVADA" : "DESACTIVADA",
                digitalRead(pinBomba) ? "Abierto" : "Cerrado");
}
//  PUBLICAR MODOS 
void publicarModos() {
  client.publish(MODO_SERVO_TOPIC, modoAutomaticoServo ? "auto" : "manual");
  client.publish(MODO_BOMBA_TOPIC, modoAutomaticoBomba ? "auto" : "manual");
}

//  RECONEXIÓN MQTT 
void reconnect() {
  while (!client.connected()) {
    if (client.connect("ESP32_Tanque", mqtt_username, mqtt_password)) {
      client.subscribe(CONTROL_SERVO_TOPIC);
      client.subscribe(CONTROL_BOMBA_TOPIC);
      publicarModos(); 
    } else {
      delay(5000);
    }
  }
}

void inicializarSistema() {
  controlarBomba(false);
  controlarCompuerta(anguloCerrado);

  modoAutomaticoBomba = false;
  modoManualBomba = true;
  modoAutomaticoServo = false;
  modoManualServo = true;
  publicarModos();
  sistemaInicializado = true;
}


//  SETUP 
void setup() {
  Serial.begin(115200);
  
  pinMode(pinTrigger, OUTPUT);
  pinMode(pinEcho, INPUT);
  pinMode(pinBomba, OUTPUT);
  digitalWrite(pinBomba, LOW);
  pinMode(pinHumedad, INPUT);
  
  controlarCompuerta(anguloCerrado);
  
  // Conexión WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  
  // Configura MQTT
  espClient.setCACert(root_ca);
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  
  inicializarSistema();

  reconnect();
}

//  LOOP PRINCIPAL  
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  int valorLluvia = analogRead(pinSensorLluvia);
  float distancia = medirNivel();
  int valorHumedad = analogRead(pinHumedad);
  bool tanqueLleno = (distancia <= DISTANCIA_BLOQUEO);

  client.publish(LLUVIA_TOPIC, String(valorLluvia).c_str());
  client.publish(NIVEL_TOPIC, String(distancia).c_str());
  client.publish(HUMEDAD_TOPIC, String(valorHumedad).c_str());

  Serial.printf("[LLUVIA: %d] [NIVEL: %.1fcm] [HUMEDAD: %d] [COMPUERTA: %s] [BOMBA: %s]\n",
                valorLluvia, distancia, valorHumedad,
                compuertaAbierta ? "ABIERTA" : "CERRADA",
                bombaActiva ? "OFF" : "ON");

  if (modoAutomaticoServo && !modoManualServo) {
    if (valorLluvia <= UMBRAL_LLUVIA && !tanqueLleno) {
      if (!compuertaAbierta) {
        controlarCompuerta(anguloAbierto);
      }
      ultimaDeteccion = millis();
    }
    else if ((millis() - ultimaDeteccion >= TIEMPO_CIERRE) && compuertaAbierta) {
      controlarCompuerta(anguloCerrado);
    }
  }

  if (modoAutomaticoBomba && !modoManualBomba) { 
    if (valorHumedad <= UMBRAL_HUMEDAD && !bombaActiva) {
      controlarBomba(true);
    } 
    else if (valorHumedad > UMBRAL_HUMEDAD && bombaActiva) {
      controlarBomba(false);
    }
  }
  
  delay(150);
}

//  CALLBACK MQTT 
void callback(char* topic, byte* payload, unsigned int length) {
  String mensaje;
  for (int i = 0; i < length; i++) mensaje += (char)payload[i];
  mensaje.trim();

  if (strcmp(topic, CONTROL_SERVO_TOPIC) == 0) {
    if (mensaje == "1") {
      controlarCompuerta(anguloAbierto);
      modoManualServo = true;
      modoAutomaticoServo = false;
    } 
    else if (mensaje == "0") {
      controlarCompuerta(anguloCerrado);
      modoManualServo = true;
      modoAutomaticoServo = false;
    }
    else if (mensaje.equalsIgnoreCase("auto")) {
      modoAutomaticoServo = true;
      modoManualServo = false;
    }
    publicarModos();
  }
  else if (strcmp(topic, CONTROL_BOMBA_TOPIC) == 0) {
    if (mensaje == "0") {
      controlarBomba(true);
      modoManualBomba = true;
      modoAutomaticoBomba = false;
    } 
    else if (mensaje == "1") {
      controlarBomba(false);
      modoManualBomba = true;
      modoAutomaticoBomba = false;
    }
    else if (mensaje.equalsIgnoreCase("auto")) {
      modoAutomaticoBomba = true;
      modoManualBomba = false;
    }
    publicarModos();
  }
}