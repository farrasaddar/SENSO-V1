#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "RoboEyesManager.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Hardware Pins
#define PIN_SDA 21
#define PIN_SCL 22
#define BUZZER_PIN 25

// Key Switch Pins
#define BTN_YELLOW 18
#define BTN_BLUE 19
#define BTN_RED 23
#define BTN_GREEN 5

// Sensor Pins
#define DHTPIN 4
#define DHTTYPE DHT11
#define LIGHT_SENSOR_PIN 34
#define TRIG_PIN 12
#define ECHO_PIN 14

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
RoboEyesManager pet(display);
DHT dht(DHTPIN, DHTTYPE);

enum DisplayMode
{
  ANIMATION,
  SHOW_TEMP,
  SHOW_LIGHT,
  SHOW_DIST,
  SHOW_ABOUT
};
DisplayMode currentMode = ANIMATION;

int aboutPage = 1; // 1 = Display 1, 2 = Display 2

const unsigned long DEBOUNCE_DELAY = 50;
unsigned long lastDebounceTime = 0;
bool lastBtnY = HIGH, lastBtnB = HIGH, lastBtnR = HIGH, lastBtnG = HIGH;

// Flags Combo Key
bool comboTriggered = false;
bool isLightSensorEnabled = true;

// Notifikasi Layar Sementara
String overlayMessage = "SENSO | V1.2.7";
unsigned long overlayTimer = 0;
const unsigned long OVERLAY_DURATION = 1500;

unsigned long lastBlinkTime = 0;
unsigned long lastDHTRead = 0;
unsigned long lastLightRead = 0;
unsigned long lastDistanceRead = 0;

const unsigned long DHT_INTERVAL = 2000;
const unsigned long LIGHT_INTERVAL = 300;
const unsigned long DISTANCE_INTERVAL = 250;

unsigned long emotionTimer = 0;
const unsigned long EMOTION_DURATION = 3000;
bool isTemporaryEmotion = false;

float temp = 0.0, hum = 0.0;
int lightValue = 0;
long distanceCm = 999;

enum SensorState { STATE_NORMAL, STATE_SLEEPY, STATE_ASLEEP, STATE_SCARED };
SensorState lastSensorState = STATE_NORMAL;

int zzOffsetY = 0;
bool zzDirectionUp = true;
unsigned long lastZzAnimTime = 0;

long readDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 20000);
  if (duration == 0) return 999;
  return duration * 0.034 / 2;
}

void showOverlayMessage(String msg)
{
  overlayMessage = msg;
  overlayTimer = millis();
}

void triggerRandomMood()
{
  int r = random(0, 4);

  if (r == 0) pet.setMoodHappy();
  else if (r == 1) pet.setMoodAngry();
  else if (r == 2) pet.setMoodWink();
  else if (r == 3) pet.lookAround();

  emotionTimer = millis();
  isTemporaryEmotion = true;
}

void setup()
{
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);

  analogSetAttenuation(ADC_11db);

  pinMode(BTN_YELLOW, INPUT_PULLUP);
  pinMode(BTN_BLUE, INPUT_PULLUP);
  pinMode(BTN_RED, INPUT_PULLUP);
  pinMode(BTN_GREEN, INPUT_PULLUP);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    for (;;);
  }

  pet.begin(SCREEN_WIDTH, SCREEN_HEIGHT, 100, BUZZER_PIN);
  randomSeed(analogRead(36));
}

void loop()
{
  // 1. Pembacaan Sensor Non-Blocking
  if (millis() - lastDHTRead >= DHT_INTERVAL)
  {
    lastDHTRead = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    temp = isnan(t) ? 0.0 : t;
    hum = isnan(h) ? 0.0 : h;
  }

  if (millis() - lastLightRead >= LIGHT_INTERVAL)
  {
    lastLightRead = millis();
    lightValue = analogRead(LIGHT_SENSOR_PIN);
  }

  if (millis() - lastDistanceRead >= DISTANCE_INTERVAL)
  {
    lastDistanceRead = millis();
    distanceCm = readDistance();
  }

  // 2. Evaluasi Reaksi Sensor
  if (currentMode == ANIMATION && !isTemporaryEmotion && (millis() - overlayTimer >= OVERLAY_DURATION))
  {
    SensorState currentState = STATE_NORMAL;

    if (distanceCm > 0 && distanceCm < 10)
    {
      currentState = STATE_SCARED;
    }
    else if (isLightSensorEnabled && lightValue < 300)
    {
      currentState = STATE_ASLEEP;
    }
    else if (isLightSensorEnabled && lightValue < 800)
    {
      currentState = STATE_SLEEPY;
    }

    if (currentState != lastSensorState)
    {
      lastSensorState = currentState;

      if (currentState == STATE_SCARED) pet.setMoodScared();
      else if (currentState == STATE_ASLEEP) pet.setMoodAsleep();
      else if (currentState == STATE_SLEEPY) pet.setMoodSleepy();
      else pet.setMoodDefault();
    }
  }

  // 3. Logic Input Tombol & Combo Key
  bool currY = digitalRead(BTN_YELLOW);
  bool currB = digitalRead(BTN_BLUE);
  bool currR = digitalRead(BTN_RED);
  bool currG = digitalRead(BTN_GREEN);

  if (millis() - lastDebounceTime > DEBOUNCE_DELAY)
  {
    if (lastBtnY == HIGH && currY == LOW)
    {
      comboTriggered = false;
      lastDebounceTime = millis();
    }

    // Tombol Kuning Sedang Ditahan (HOLD) -> Cek Kombinasi
    if (currY == LOW)
    {
      // TAHAN KUNING + TEKAN BIRU: Volume Buzzer
      if (lastBtnB == HIGH && currB == LOW)
      {
        int nextVol = (pet.getVolumeLevel() + 1) % 4;
        pet.setVolumeLevel(nextVol);
        comboTriggered = true;
        showOverlayMessage("VOL BUZZER: " + String(nextVol));
        lastDebounceTime = millis();
      }
      // TAHAN KUNING + TEKAN MERAH: Toggle Auto Sleep Sensor Cahaya
      else if (lastBtnR == HIGH && currR == LOW)
      {
        isLightSensorEnabled = !isLightSensorEnabled;
        comboTriggered = true;
        if (!isLightSensorEnabled) {
          lastSensorState = STATE_NORMAL;
          pet.setMoodDefault();
        }
        showOverlayMessage(isLightSensorEnabled ? "SENSOR SLEEP: ON" : "SENSOR SLEEP: OFF");
        lastDebounceTime = millis();
      }
      // TAHAN KUNING + TEKAN HIJAU: About Developer
      else if (lastBtnG == HIGH && currG == LOW)
      {
        currentMode = SHOW_ABOUT;
        aboutPage = 1;
        comboTriggered = true;
        isTemporaryEmotion = false;
        lastDebounceTime = millis();
      }
    }
    // Tombol Kuning Dilepas -> Random Mood jika tidak ada Combo
    else if (lastBtnY == LOW && currY == HIGH)
    {
      if (!comboTriggered)
      {
        currentMode = ANIMATION;
        if (lastSensorState == STATE_NORMAL)
        {
          triggerRandomMood();
        }
      }
      lastDebounceTime = millis();
    }
    // Penekanan Normal (Tanpa Tahan Tombol Kuning)
    else
    {
      if (lastBtnB == HIGH && currB == LOW)
      {
        currentMode = SHOW_TEMP;
        isTemporaryEmotion = false;
        // pet.setMoodDefault();
        lastDebounceTime = millis();
      }
      else if (lastBtnR == HIGH && currR == LOW)
      {
        currentMode = SHOW_LIGHT;
        isTemporaryEmotion = false;
        // pet.setMoodDefault();
        lastDebounceTime = millis();
      }
      else if (lastBtnG == HIGH && currG == LOW)
      {
        if (currentMode == SHOW_ABOUT)
        {
          // Toggle halaman Display 1 / Display 2
          aboutPage = (aboutPage == 1) ? 2 : 1;
        }
        else
        {
          currentMode = SHOW_DIST;
          isTemporaryEmotion = false;
          // pet.setMoodDefault();
        }
        lastDebounceTime = millis();
      }
    }
  }

  lastBtnY = currY;
  lastBtnB = currB;
  lastBtnR = currR;
  lastBtnG = currG;

  // 4. Reset Emosi Sementara
  if (currentMode == ANIMATION && isTemporaryEmotion)
  {
    if (millis() - emotionTimer >= EMOTION_DURATION)
    {
      isTemporaryEmotion = false;
      lastSensorState = STATE_NORMAL;
      pet.setMoodDefault();
    }
  }

  // 5. Render Engine (Dipilih secara Eksklusif)
  bool isOverlayActive = (millis() - overlayTimer < OVERLAY_DURATION);

  // A. Jika Notifikasi Overlay Aktif, Tampilkan Banner Pop-up
  if (isOverlayActive)
  {
    display.clearDisplay();
    display.fillRect(0, 16, 128, 32, SSD1306_BLACK);
    display.drawRect(0, 16, 128, 32, SSD1306_WHITE);
    display.drawRect(2, 18, 124, 28, SSD1306_WHITE);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 28);
    display.print(overlayMessage);
    display.display();
  }
  // B. Mode Animasi Wajah RoboEyes
  else if (currentMode == ANIMATION)
  {
    pet.update();

    if (lastSensorState == STATE_ASLEEP && isLightSensorEnabled)
    {
      if (millis() - lastZzAnimTime > 400)
      {
        lastZzAnimTime = millis();
        if (zzDirectionUp) {
          zzOffsetY--;
          if (zzOffsetY <= -4) zzDirectionUp = false;
        } else {
          zzOffsetY++;
          if (zzOffsetY >= 2) zzDirectionUp = true;
        }
      }

      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(102, 8 + zzOffsetY);
      display.print("Zz..");
      display.display();
    }

    if (millis() - lastBlinkTime >= 3500)
    {
      pet.triggerBlink();
      lastBlinkTime = millis();
    }
  }
  // C. Mode Teks Menu & About Developer
  else
  {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);

    if (currentMode == SHOW_TEMP)
    {
      display.println("--- SENSOR SUHU ---");
      display.setTextSize(2);
      display.setCursor(0, 20);
      display.printf("%.1f C\n", temp);
      display.setTextSize(1);
      display.setCursor(0, 48);
      display.printf("Kelembaban: %.1f %%", hum);
    }
    else if (currentMode == SHOW_LIGHT)
    {
      display.println("--- SENSOR CAHAYA ---");
      display.setTextSize(2);
      display.setCursor(0, 22);
      display.printf("Raw: %d\n", lightValue);
      display.setTextSize(1);
      display.setCursor(0, 48);
      display.print(lightValue < 800 ? "Status: Redup / Gelap" : "Status: Terang");
    }
    else if (currentMode == SHOW_DIST)
    {
      display.println("--- SENSOR JARAK ---");
      display.setTextSize(2);
      display.setCursor(0, 22);
      display.printf("%ld cm\n", distanceCm);
      display.setTextSize(1);
      display.setCursor(0, 48);
      display.print(distanceCm < 15 ? "Status: Objek Dekat" : "Status: Aman");
    }
    else if (currentMode == SHOW_ABOUT)
    {
      if (aboutPage == 1)
      {
        display.println("=== SENSO DEV [1/2]");
        display.setCursor(0, 16);
        display.println("Developer:");
        display.println("- Farras");
        display.setCursor(0, 54);
        display.println("SMAN 4 Banda Aceh");
      }
      else
      {
        display.println("=== SENSO DEV [2/2]");
        display.setCursor(0, 18);
        display.println("Project Name:");
        display.setTextSize(1);
        display.println("SENSO");
        display.setTextSize(1);
        display.setCursor(0, 42);
        display.println("System: ESP32");
      }
    }

    display.display();
  }
}