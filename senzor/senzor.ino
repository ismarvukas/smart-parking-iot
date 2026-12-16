#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

const char* ssid = "UG1335";
const char* password = "BE8766A4";

const char* serverUrl = "http://192.168.0.6/api/parking";

#define SIRINA_EKRANA 128
#define VISINA_EKRANA 64
#define OLED_SDA 3
#define OLED_SCL 15

Adafruit_SSD1306 ekran(SIRINA_EKRANA, VISINA_EKRANA, &Wire, -1);
bool ekranRadi = false;

const int trigPin1 = 13, echoPin1 = 12;
const int trigPin2 = 14, echoPin2 = 27;
const int trigPin3 = 26, echoPin3 = 25;
const int trigPin4 = 33, echoPin4 = 32;

const int zelena1 = 23, crvena1 = 22;
const int zelena2 = 21, crvena2 = 19;
const int zelena3 = 18, crvena3 = 5;
const int zelena4 = 4,  crvena4 = 2;

const int servoPin    = 17;
const int gumbPin     = 16;
const int irSenzorPin = 34;

Servo rampa;

const int ugaoZatvoreno   = 50;
const int ugaoOtvoreno    = 150;
const int pragUdaljenosti = 5;

int trenutniUgao = ugaoZatvoreno;
unsigned long zadnjaProvjeraRampe = 0;

bool stanja[4]           = {false, false, false, false};
bool poznatoStanje[4]    = {false, false, false, false};
bool prethodnoPoslano[4] = {false, false, false, false};
bool poslanoStanje[4]    = {false, false, false, false};

void poveziWiFi() {
  Serial.println("Povezivanje na WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  WiFi.setSleep(false);

  int pokusaji = 0;
  while (WiFi.status() != WL_CONNECTED && pokusaji < 12) {
    delay(500);
    Serial.print(".");
    pokusaji++;
  }

  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi uspjesno povezan!");
    Serial.print("ESP32 IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi nije dostupan - nastavljam rad lokalno bez blokiranja!");
  }
}

bool posaljiStatus(int parkingId, bool zauzeto) {
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  WiFiClient client;
  HTTPClient http;

  String adresa = String(serverUrl) + "/" + String(parkingId) + "/status";

  http.begin(client, adresa);
  http.setTimeout(800);
  http.addHeader("Content-Type", "application/json");

  String podaci = zauzeto ? "true" : "false";
  int odgovor = http.PUT(podaci);

  Serial.print("Parking ");
  Serial.print(parkingId);
  Serial.print(" - HTTP odgovor: ");
  Serial.println(odgovor);

  http.end();
  return odgovor >= 200 && odgovor < 300;
}

void provjeriSlanje(int indeks) {
  if (!poznatoStanje[indeks] || WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (!prethodnoPoslano[indeks] || poslanoStanje[indeks] != stanja[indeks]) {
    if (posaljiStatus(indeks + 1, stanja[indeks])) {
      prethodnoPoslano[indeks] = true;
      poslanoStanje[indeks] = stanja[indeks];
    }
  }
}

void pomjeriRampuGlatko(int ciljniUgao) {
  int startUs = map(trenutniUgao, 0, 180, 500, 2400);
  int ciljUs  = map(ciljniUgao,   0, 180, 500, 2400);

  if (!rampa.attached()) {
    rampa.attach(servoPin, 500, 2400);
  }

  if (startUs < ciljUs) {
    for (int us = startUs; us <= ciljUs; us += 20) {
      rampa.writeMicroseconds(us);
      delay(12);
    }
  } else {
    for (int us = startUs; us >= ciljUs; us -= 20) {
      rampa.writeMicroseconds(us);
      delay(12);
    }
  }

  rampa.writeMicroseconds(ciljUs);
  delay(150);
  rampa.detach();

  trenutniUgao = ciljniUgao;
}

void osvjeziEkran(int slobodno, bool dobrodosli) {
  if (!ekranRadi) return;

  ekran.clearDisplay();
  ekran.setTextColor(SSD1306_WHITE);

  if (dobrodosli) {
    ekran.setTextSize(3);
    ekran.setCursor(19, 6);
    ekran.println("DOBRO");
    ekran.setCursor(10, 36);
    ekran.println("DOSLI!");
  } else if (slobodno == 0) {
    ekran.setTextSize(3);
    ekran.setCursor(1, 20);
    ekran.println("ZAUZETO");
  } else {
    ekran.setTextSize(2);
    ekran.setCursor(16, 24);
    ekran.println("SLOBODNO");
  }

  ekran.display();
}

void otvoriRampuCiklus(int slobodnoUkupno) {
  osvjeziEkran(slobodnoUkupno, true);
  pomjeriRampuGlatko(ugaoOtvoreno);
  delay(3000);

  while (digitalRead(irSenzorPin) == LOW) {
    Serial.println("Auto je ispod rampe - cekam...");
    delay(100);
  }

  delay(1000);
  pomjeriRampuGlatko(ugaoZatvoreno);
  delay(300);
}

int izmjeriUdaljenost(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(5);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  long trajanje = pulseIn(echoPin, HIGH, 35000);

  if (trajanje == 0) {
    return -1;
  }

  return trajanje * 0.034 / 2;
}

bool obradiMjesto(int broj, int indeks, int udaljenost, int pinZelena, int pinCrvena) {
  Serial.print("M");
  Serial.print(broj);
  Serial.print(": ");

  if (udaljenost <= 0) {
    Serial.print("NEMA OCITANJA | ");
    if (!poznatoStanje[indeks]) {
      digitalWrite(pinZelena, HIGH);
      digitalWrite(pinCrvena, LOW);
    }
    return stanja[indeks];
  }

  Serial.print(udaljenost);
  Serial.print(" cm ");

  poznatoStanje[indeks] = true;

  if (udaljenost < pragUdaljenosti) {
    stanja[indeks] = true;
    digitalWrite(pinZelena, LOW);
    digitalWrite(pinCrvena, HIGH);
    Serial.print("[ZAUZETO] | ");
  } else {
    stanja[indeks] = false;
    digitalWrite(pinZelena, HIGH);
    digitalWrite(pinCrvena, LOW);
    Serial.print("[SLOBODNO] | ");
  }

  provjeriSlanje(indeks);
  return stanja[indeks];
}

void setup() {
  Serial.begin(115200);

  // OLED
  Wire.begin(OLED_SDA, OLED_SCL);

  if (ekran.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    ekranRadi = true;
    ekran.clearDisplay();
    ekran.setTextSize(1);
    ekran.setTextColor(SSD1306_WHITE);
    ekran.setCursor(15, 28);
    ekran.println("Pokretanje...");
    ekran.display();
  } else {
    Serial.println("OLED ekran nije pronadjen!");
  }

  int trigovi[] = {trigPin1, trigPin2, trigPin3, trigPin4};
  int echovi[]  = {echoPin1, echoPin2, echoPin3, echoPin4};

  for (int i = 0; i < 4; i++) {
    pinMode(trigovi[i], OUTPUT);
    digitalWrite(trigovi[i], LOW);
    pinMode(echovi[i], INPUT);
  }

  int zelene[] = {zelena1, zelena2, zelena3, zelena4};
  int crvene[] = {crvena1, crvena2, crvena3, crvena4};

  for (int i = 0; i < 4; i++) {
    pinMode(zelene[i], OUTPUT);
    pinMode(crvene[i], OUTPUT);
    digitalWrite(zelene[i], HIGH);
    digitalWrite(crvene[i], LOW);
  }

  pinMode(gumbPin, INPUT_PULLUP);
  pinMode(irSenzorPin, INPUT);

  ESP32PWM::allocateTimer(2);
  rampa.setPeriodHertz(50);
  rampa.attach(servoPin, 500, 2400);
  rampa.writeMicroseconds(map(ugaoZatvoreno, 0, 180, 500, 2400));
  delay(300);
  rampa.detach();
  trenutniUgao = ugaoZatvoreno;

  poveziWiFi();
}

void loop() {
  int d1 = izmjeriUdaljenost(trigPin1, echoPin1);
  delay(20);
  int d2 = izmjeriUdaljenost(trigPin2, echoPin2);
  delay(20);
  int d3 = izmjeriUdaljenost(trigPin3, echoPin3);
  delay(20);
  int d4 = izmjeriUdaljenost(trigPin4, echoPin4);
  delay(20);

  bool z1 = obradiMjesto(1, 0, d1, zelena1, crvena1);
  bool z2 = obradiMjesto(2, 1, d2, zelena2, crvena2);
  bool z3 = obradiMjesto(3, 2, d3, zelena3, crvena3);
  bool z4 = obradiMjesto(4, 3, d4, zelena4, crvena4);

  int zauzetoUkupno = z1 + z2 + z3 + z4;
  int slobodnoUkupno = 4 - zauzetoUkupno;

  Serial.print("Slobodno: ");
  Serial.println(slobodnoUkupno);

  osvjeziEkran(slobodnoUkupno, false);

  if (digitalRead(gumbPin) == LOW) {
    if (slobodnoUkupno > 0) {
      Serial.println("GUMB PRITISNUT: OTVARAM RAMPU!");
      otvoriRampuCiklus(slobodnoUkupno);
    } else {
      Serial.println("PARKING JE PUN!");
      osvjeziEkran(0, false);
      delay(1500);
    }
  }

  if (WiFi.status() == WL_CONNECTED && millis() - zadnjaProvjeraRampe > 500) {
    zadnjaProvjeraRampe = millis();

    WiFiClient clientRampa;
    HTTPClient httpRampa;
    httpRampa.begin(clientRampa, String(serverUrl) + "/rampa/status");
    httpRampa.setTimeout(300);
    int code = httpRampa.GET();

    if (code == 200) {
      String odgovor = httpRampa.getString();
      if (odgovor.indexOf("true") != -1) {
        Serial.println("WEB KOMANDA: OTVARAM RAMPU!");
        otvoriRampuCiklus(slobodnoUkupno);
      }
    }
    httpRampa.end();
  }
  delay(20);
}