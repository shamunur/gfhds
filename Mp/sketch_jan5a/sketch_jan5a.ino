#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <DHT.h>

// Pin Definitions
#define FLAME_PIN 9
#define MQ2_PIN 10
#define BUZZER 8
#define SERVO_PIN 12
#define TRIG_PIN 6
#define ECHO_PIN 7
#define DHT_PIN 11

// Constants
#define DHT_TYPE DHT11
#define DISTANCE_THRESHOLD 8   // cm
#define TEMP_THRESHOLD 35      // Celsius
#define HUMID_THRESHOLD 70     // %
#define SENSOR_WARMUP 8000     // 8 sec warmup
#define LOOP_DELAY 300

Servo myServo;
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHT_PIN, DHT_TYPE);

bool systemReady = false;

void setup() {
  // Pin setup
  pinMode(FLAME_PIN, INPUT);
  pinMode(MQ2_PIN, INPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(BUZZER, HIGH);  // Buzzer OFF (active LOW)
  digitalWrite(TRIG_PIN, LOW);

  myServo.attach(SERVO_PIN);
  myServo.write(0);

  dht.begin();

  lcd.init();
  lcd.backlight();
  lcd.print("Warming Sensors");
  delay(SENSOR_WARMUP);

  Serial.begin(9600);
  delay(100);

  systemReady = true;
  lcd.clear();
  lcd.print("System Ready");
  Serial.println("System Ready");
  delay(1000);
}

float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout
  float distance = (duration * 0.034) / 2;
  return distance;
}

void loop() {
  if (!systemReady) return;

  // Read sensors
  int flame = digitalRead(FLAME_PIN);
  int gas = digitalRead(MQ2_PIN);
  float distance = getDistance();

  // DHT read with validity check
  bool tempValid = true, humidValid = true;
  float temperature = dht.readTemperature();
  if (isnan(temperature)) {
    temperature = 28.5;  // fallback
    tempValid = false;
  }

  float humidity = dht.readHumidity();
  if (isnan(humidity)) {
    humidity = 65.0;  // fallback
    humidValid = false;
  }

  // Detection status
  bool fireDetected = (flame == LOW);
  bool gasDetected = (gas == LOW);
  bool personDetected = (distance > 0 && distance <= DISTANCE_THRESHOLD);
  bool tempAlert = (temperature >= TEMP_THRESHOLD);
  bool humidAlert = (humidity >= HUMID_THRESHOLD);
  bool danger = fireDetected || gasDetected;

  // Buzzer control (active LOW)
  digitalWrite(BUZZER, danger ? LOW : HIGH);

  // Servo control
  if (danger || personDetected) myServo.write(90);
  else myServo.write(0);

  // LCD display
  static int displayCycle = 0;
  displayCycle++;

  lcd.setCursor(0, 0);
  if (danger) {
    lcd.print(fireDetected ? "FIRE ALERT!    " : "GAS ALERT!     ");
    lcd.setCursor(0, 1);
    lcd.print("Dist: ");
    if (distance > 0) lcd.print(distance, 1);
    else lcd.print("N/A");
    lcd.print("cm  ");
  } else if (personDetected) {
    lcd.print("Person Detected");
    lcd.setCursor(0, 1);
    lcd.print("Dist: ");
    lcd.print(distance, 1);
    lcd.print("cm  ");
  } else if (displayCycle % 6 < 3) {
    lcd.print("Temp: ");
    lcd.print(temperature, 1);
    if (!tempValid) lcd.print("!");
    lcd.print("C  ");

    lcd.setCursor(0, 1);
    lcd.print("Humid: ");
    lcd.print(humidity, 1);
    if (!humidValid) lcd.print("!");
    lcd.print("%  ");
  } else {
    lcd.print("All Safe       ");
    lcd.setCursor(0, 1);
    lcd.print("Dist: ");
    if (distance > 0) lcd.print(distance, 1);
    else lcd.print("N/A");
    lcd.print("cm  ");
  }

  // Serial debug
  Serial.print("Fire: "); Serial.print(fireDetected ? "YES" : "NO");
  Serial.print(" | Gas: "); Serial.print(gasDetected ? "YES" : "NO");
  Serial.print(" | Person: "); Serial.print(personDetected ? "YES" : "NO");
  Serial.print(" | Dist: "); Serial.print(distance); Serial.print("cm");
  Serial.print(" | Temp: "); Serial.print(temperature, 1);
  if (!tempValid) Serial.print("(fallback)");
  if (tempAlert) Serial.print("(HIGH)");
  Serial.print(" | Humid: "); Serial.print(humidity, 1);
  if (!humidValid) Serial.print("(fallback)");
  if (humidAlert) Serial.print("(HIGH)");
  Serial.print(" | Buzzer: "); Serial.print(danger ? "ON" : "OFF");
  Serial.print(" | Servo: "); Serial.println((danger || personDetected) ? "OPEN" : "CLOSED");

  delay(LOOP_DELAY);
}
