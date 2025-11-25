#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Pines del sensor TCS3200
#define S0 2
#define S1 3
#define OE 4
#define OUT 5
#define S2 6
#define S3 7

// Otros componentes
#define BUZZER 8
#define THERMISTOR A0

// --- Constantes del termistor ---
const float BETA = 3950;       
const float R0 = 10000.0;      
const float T0 = 298.15;       
const float R_SERIE = 1000.0;  

// Variables globales
int R, G, B;
float temperature;

// --- FUNCIONES ---

void medirColor(int &r, int &g, int &b) {
  digitalWrite(S2, LOW); digitalWrite(S3, LOW);
  r = pulseIn(OUT, LOW);
  digitalWrite(S2, HIGH); digitalWrite(S3, HIGH);
  g = pulseIn(OUT, LOW);
  digitalWrite(S2, LOW); digitalWrite(S3, HIGH);
  b = pulseIn(OUT, LOW);
}

String detectarColor(int r, int g, int b) {
  if ((r >= 120 && r <= 180) && (g >= 300 && g <= 502) && (b >= 230 && b <= 390)) {
    return "ROJO";
  } else if (r > 303 && g < 252 && b < 380) {
    return "VERDE";
  } else {
    return "NINGUNO";
  }
}

void sonidoColor(String color) {
  if (color == "ROJO") {
    tone(BUZZER, 600, 250); 
    delay(300);
    noTone(BUZZER);
    delay(200);
  } else if (color == "VERDE") {
    tone(BUZZER, 950, 200);
    delay(250);
    noTone(BUZZER);
    delay(200);
  } else {
    noTone(BUZZER);
  }
}

float leerTemperatura() {
  int valor = analogRead(THERMISTOR);
  float Vout = valor * (5.0 / 1023.0);  
  float Rt = (Vout * R_SERIE) / (5.0 - Vout);
  float tempK = 1.0 / ((1.0 / BETA) * log(Rt / R0) + (1.0 / T0));
  float tempC = tempK - 273.15;
  return tempC;
}

void alarmaTemperatura(float temp) {
  if (temp >= 180.0) {
    tone(BUZZER, 400);  
    delay(200);
    noTone(BUZZER);
    delay(300);
  }
}

// --- SETUP ---
void setup() {
  Serial.begin(9600);  // Monitor serie Arduino
  // Si tu Arduino tiene Serial1 (como Mega), podrías usarlo para el ESP32:
  // Serial1.begin(9600); // Enviar al ESP32 por RX2/TX2

  pinMode(S0, OUTPUT);
  pinMode(S1, OUTPUT);
  pinMode(OE, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);
  pinMode(OUT, INPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(S0, HIGH);
  digitalWrite(S1, LOW);
  digitalWrite(OE, LOW);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Error OLED"));
    while (true);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Sistema Iniciado...");
  display.display();
  delay(1500);
}

// --- LOOP ---
void loop() {
  medirColor(R, G, B);
  String color = detectarColor(R, G, B);
  temperature = leerTemperatura();

  // Mostrar en OLED
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Color Detectado:");
  display.setTextSize(2);
  display.setCursor(0, 20);
  display.println(color);
  display.setTextSize(1);
  display.setCursor(0, 50);
  display.print("Temp: ");
  display.print(temperature, 1);
  display.println("C");
  display.display();

  // Enviar datos al ESP32
  // Si estás usando Serial1:
  // Serial1.print(color);
  // Serial1.print(",");
  // Serial1.println(temperature, 1);

  // Si no, se puede enviar por Serial normal:
  Serial.print(color);
  Serial.print(",");
  Serial.println(temperature, 1);

  // Mostrar en monitor serie del Arduino
  Serial.print("R="); Serial.print(R);
  Serial.print(" G="); Serial.print(G);
  Serial.print(" B="); Serial.print(B);
  Serial.print(" -> ");
  Serial.print(color);
  Serial.print(" | Temp: "); Serial.print(temperature, 1); Serial.println("C");

  // Sonido según color o temperatura
  if (temperature >= 180.0) {
    alarmaTemperatura(temperature);
  } else if (color == "ROJO" || color == "VERDE") {
    sonidoColor(color);
  } else {
    noTone(BUZZER);
    delay(300);
  }

  delay(200); // Pequeña pausa para estabilizar lecturas
}
