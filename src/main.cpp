#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define I2C_ADDRESS 0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const int irSensorPin = 2;
const int modeBtnPin = 3;  // বাটন ২ (নিচের বাটন): মোড চেঞ্জ (Live <-> 30s Graph)
const int powerBtnPin = 4; // বাটন ১ (উপরের বাটন): স্টার্ট / রিসেট ও স্ট্যান্ডবাই
const int greenLedPin = 5;
const int redLedPin = 6;
const int buzzerPin = 7;

volatile unsigned long pulseCount = 0;
volatile unsigned long lastPulseMicros = 0;
const unsigned long minPulseInterval = 25000;

unsigned long rpm = 0;
unsigned long maxRpm = 0;
const int bladeCount = 1;

// Safe Speed Range (প্রয়োজনমতো মান পরিবর্তন করতে পারবে)
const unsigned long minSafeRpm = 500;
const unsigned long maxSafeRpm = 1500;

bool isRunning = false;
bool isGraphMode = false;

const int historySize = 30;
unsigned long rpmHistory[historySize];
int sampleCount = 0;

unsigned long lastMeasureTime = 0;
unsigned long lastPowerPress = 0;
unsigned long lastModePress = 0;

// স্পিড স্ট্যাটাস: 0 = Normal/Idle, 1 = Slow Speed, 2 = Overspeed
int getSpeedStatus(unsigned long currentRpm);
void countPulse();
void resetGraph();
void enterStandbyMode();
void startLiveMode();
void updateDisplay(int speedStatus);
void drawLiveScreen(int speedStatus);
void drawGraphScreen();

int getSpeedStatus(unsigned long currentRpm) {
  if (currentRpm > maxSafeRpm) {
    return 2; // Overspeed
  } else if (currentRpm > 0 && currentRpm < minSafeRpm) {
    return 1; // Slow Speed
  }
  return 0; // Normal বা 0 RPM
}

void countPulse() {
  if (!isRunning) return;
  unsigned long now = micros();
  if (now - lastPulseMicros >= minPulseInterval) {
    pulseCount++;
    lastPulseMicros = now;
  }
}

void resetGraph() {
  for (int i = 0; i < historySize; i++) {
    rpmHistory[i] = 0;
  }
  sampleCount = 0;
}

void enterStandbyMode() {
  isRunning = false;
  isGraphMode = false;

  noInterrupts();
  pulseCount = 0;
  interrupts();

  rpm = 0;
  maxRpm = 0;
  resetGraph();

  digitalWrite(redLedPin, LOW);
  digitalWrite(greenLedPin, LOW);
  digitalWrite(buzzerPin, LOW);

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(16, 10);
  display.println("SMART TACHOMETER");
  display.setCursor(25, 25);
  display.println("Dual-Mode Pro");
  display.drawLine(10, 38, 118, 38, SH110X_WHITE);
  display.setCursor(10, 46);
  display.println("Tap Again to Start");
  display.display();
}

void startLiveMode() {
  isRunning = true;
  isGraphMode = false;

  noInterrupts();
  pulseCount = 0;
  interrupts();

  rpm = 0;
  maxRpm = 0;
  resetGraph();

  digitalWrite(redLedPin, LOW);
  digitalWrite(greenLedPin, HIGH);
  digitalWrite(buzzerPin, LOW);

  lastMeasureTime = millis();
  updateDisplay(0);
}

void setup() {
  delay(400);
  Wire.begin();

  pinMode(irSensorPin, INPUT_PULLUP);
  pinMode(powerBtnPin, INPUT_PULLUP);
  pinMode(modeBtnPin, INPUT_PULLUP);
  pinMode(greenLedPin, OUTPUT);
  pinMode(redLedPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);

  display.begin(I2C_ADDRESS, true);
  attachInterrupt(digitalPinToInterrupt(irSensorPin), countPulse, FALLING);

  enterStandbyMode();
}

void loop() {
  if (digitalRead(powerBtnPin) == LOW && (millis() - lastPowerPress > 350)) {
    lastPowerPress = millis();
    if (!isRunning) {
      startLiveMode();
    } else {
      enterStandbyMode();
    }
  }

  if (!isRunning) {
    return;
  }

  if (digitalRead(modeBtnPin) == LOW && (millis() - lastModePress > 350)) {
    lastModePress = millis();
    isGraphMode = !isGraphMode;
    updateDisplay(getSpeedStatus(rpm));
  }

  if (millis() - lastMeasureTime >= 1000) {
    noInterrupts();
    unsigned long currentPulses = pulseCount;
    pulseCount = 0;
    interrupts();

    rpm = (currentPulses * 60UL) / bladeCount;

    if (rpm > maxRpm) {
      maxRpm = rpm;
    }

    if (sampleCount < historySize) {
      rpmHistory[sampleCount] = rpm;
      sampleCount++;
    } else {
      for (int i = 0; i < historySize - 1; i++) {
        rpmHistory[i] = rpmHistory[i + 1];
      }
      rpmHistory[historySize - 1] = rpm;
    }

    int speedStatus = getSpeedStatus(rpm);

    // Slow Speed (1) অথবা Overspeed (2) হলে অ্যালার্ট চালু
    if (speedStatus == 1 || speedStatus == 2) {
      digitalWrite(redLedPin, HIGH);
      digitalWrite(greenLedPin, LOW);
      digitalWrite(buzzerPin, HIGH);
    } else {
      digitalWrite(redLedPin, LOW);
      digitalWrite(greenLedPin, HIGH);
      digitalWrite(buzzerPin, LOW);
    }

    updateDisplay(speedStatus);
    lastMeasureTime = millis();
  }
}

void updateDisplay(int speedStatus) {
  display.clearDisplay();
  if (isGraphMode) {
    drawGraphScreen();
  } else {
    drawLiveScreen(speedStatus);
  }
  display.display();
}

void drawLiveScreen(int speedStatus) {
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("LIVE MODE");
  display.setCursor(68, 0);
  display.print("Max:");
  display.print(maxRpm);

  display.setTextSize(2);
  display.setCursor(0, 18);
  display.print(rpm);
  display.setTextSize(1);
  display.print(" RPM");

  if (speedStatus == 2) {
    display.setTextSize(1);
    display.setCursor(2, 48);
    display.print("! WARNING: OVERSPEED!");
  } else if (speedStatus == 1) {
    display.setTextSize(1);
    display.setCursor(2, 48);
    display.print("! WARNING: SLOW SPEED!");
  } else {
    display.drawRect(0, 46, 128, 12, SH110X_WHITE);
    int barWidth = map(constrain(rpm, 0, maxSafeRpm), 0, maxSafeRpm, 0, 124);
    display.fillRect(2, 48, barWidth, 8, SH110X_WHITE);
  }
}

void drawGraphScreen() {
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("30s GRAPH");
  display.setCursor(70, 0);
  display.print("RPM:");
  display.print(rpm);

  display.drawRect(0, 12, 128, 52, SH110X_WHITE);

  unsigned long graphMax = maxSafeRpm;
  for (int i = 0; i < sampleCount; i++) {
    if (rpmHistory[i] > graphMax) {
      graphMax = rpmHistory[i];
    }
  }

  for (int i = 0; i < sampleCount - 1; i++) {
    int x1 = 4 + (i * 4);
    int x2 = 4 + ((i + 1) * 4);
    int y1 = map(rpmHistory[i], 0, graphMax, 61, 15);
    int y2 = map(rpmHistory[i + 1], 0, graphMax, 61, 15);
    display.drawLine(x1, y1, x2, y2, SH110X_WHITE);
  }
}