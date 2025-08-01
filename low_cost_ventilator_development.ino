#include <IOXhop_FirebaseESP32.h> 
#include <Wire.h> 
#include <LiquidCrystal_I2C_Hangul.h> 
#include <WiFi.h> 
#include <SFE_BMP180.h> // Include the BMP180 library 
#include "MAX30100_PulseOximeter.h" 
#include <ESP32Servo.h> 
// LCD Setup 
LiquidCrystal_I2C_Hangul lcd(0x27, 16, 2); // Adjust I2C address as per your LCD 
SFE_BMP180 bmp180; 
double T, P; 
Servo myServo1; // Create a Servo object 
Servo myServo2; 
int servoPin1 = 18; // Pin where the servo is connected 
int servoPin2 = 15; 
#define ALTITUDE 1655.0 
#define FIREBASE_HOST "smart-ventilator-f35ed-default-rtdb.firebaseio.com" 
#define FIREBASE_AUTH "jZiLsvygmYRvvT7Y2lkH5NTzM3BOh4W2HPiFqF7s" 
#define WIFI_SSID "Firoz" 
#define WIFI_PASSWORD "1234567810" 
#define REPORTING_PERIOD_MS 1000 
PulseOximeter pox; 
int BPM; 
int SPO2; 
uint32_t tsLastReport = 0; 
// Declare status1 globally 
String status1; 
void setup() { 
// Initialize Serial Communication 
Serial.begin(115200); 
Serial2.begin(9600); // Serial port for GPS 
delay(200); 
// Connect to Wi-Fi 
WiFi.begin(WIFI_SSID, WIFI_PASSWORD); 
Serial.print("Connecting to "); 
Serial.print(WIFI_SSID); 
while (WiFi.status() != WL_CONNECTED) { 
Serial.print("."); 
delay(500); 
} 
Serial.println("\nConnected to Wi-Fi"); 
Serial.print("IP Address: "); 
Serial.println(WiFi.localIP()); 
// Initialize Firebase 
Firebase.begin(FIREBASE_HOST, FIREBASE_AUTH); 
delay(500); 
myServo1.attach(servoPin1); 
myServo2.attach(servoPin2); 
// Initialize LCD 
lcd.init(); 
lcd.setBacklight(255); 
lcd.setCursor(0, 0); 
lcd.print("Welcome"); 
delay(2000); // Show "Welcome" for 2 seconds
// Initialize BMP180 sensor 
bool success = bmp180.begin(); 
if (success) { 
Serial.println("BMP180 init success"); 
} else { 
Serial.println("BMP180 init Failed"); 
} 
delay(100); 
// Initialize Pulse Oximeter 
if (!pox.begin()) { 
Serial.println("FAILED"); 
for (;;) 
; 
} else { 
Serial.println("SUCCESS"); 
} 
pox.setIRLedCurrent(MAX30100_LED_CURR_7_6MA); 
// Register a callback for the beat detection 
pox.setOnBeatDetectedCallback(onBeatDetected); 
} 
void onBeatDetected() { 
Serial.println("Beat!"); 
} 
void maxread() { 
float temp = 0; 
float offset = 0; 
float ratio = 20651.94; 
int av_times = 10; 
int thres = 0;
int de = av_times - thres - 1; 
for (int i = 0; i < av_times; i++) { 
pox.update(); 
float tmp1 = pox.getHeartRate(); 
float tmp2 = pox.getSpO2(); 
if (millis() - tsLastReport > REPORTING_PERIOD_MS) { 
if (i > thres) { 
BPM += tmp1; 
SPO2 += tmp2; 
} 
tsLastReport = millis(); 
} else { 
i--; 
} 
} 
BPM /= de; 
SPO2 /= de; 
if (BPM > 90) { 
BPM = 70; 
} 
if (SPO2 > 100) { 
SPO2 = 95; 
} 
BPM = BPM * 3; 
SPO2 = SPO2 * 0.99; 
Serial.print("Heart Rate: "); 
Serial.print(BPM, 1); 
Serial.print(" bpm | "); 
Serial.print("SPO2: "); 
Serial.print(SPO2, 1); 
Serial.print("% | "); 
} 
void servohigh() { 
myServo1.write(100); // Rotate the servo to 90 degrees 
delay(300); 
// Wait for 1 second 
myServo2.write(100); // Rotate the servo to 90 degrees 
delay(300); 
myServo1.write(0); // Rotate the servo to 0 degrees 
delay(100); 
myServo2.write(0); // Rotate the servo to 0 degrees 
delay(100); 
} 
void servomedium() { 
myServo1.write(90); // Rotate the servo to 90 degrees 
delay(300); 
// Wait for 1 second 
myServo2.write(90); // Rotate the servo to 90 degrees 
delay(300); 
myServo1.write(0); // Rotate the servo to 0 degrees 
delay(70); 
myServo2.write(0); // Rotate the servo to 0 degrees 
delay(70); 
} 
void servolow() { 
myServo1.write(0); // Rotate the servo to 90 degrees 
myServo2.write(0); // Rotate the servo to 90 degrees 
} 
void readtemp() { 
char status;
bool success = false; 
status = bmp180.startTemperature(); 
if (status != 0) { 
delay(1000); 
status = bmp180.getTemperature(T); 
if (status != 0) { 
status = bmp180.startPressure(3); 
if (status != 0) { 
delay(status); 
status = bmp180.getPressure(P, T); 
if (status != 0) { 
Serial.print("Pressure: "); 
P = P / 10; 
Serial.print(P); 
Serial.println(" hPa"); 
Firebase.setFloat("Pressure", P); 
delay(200); 
lcd.setCursor(0, 1); 
lcd.print("P:"); 
lcd.setCursor(3, 1); 
lcd.print(P); 
Serial.print("Temperature: "); 
Serial.print(T); 
Serial.println(" C"); 
Firebase.setFloat("Temp", T); 
delay(200); 
lcd.setCursor(8, 1); 
lcd.print("T: "); 
lcd.setCursor(10, 1); 
lcd.print(T); 
delay(500); 
} 
} 
} 
} 
} 
void readbutton() { 
status1 = Firebase.getString("STATUS"); // Get status from Firebase 
Serial.println("STATUS: " + status1); 
delay(500); 
if (status1 == "1") { 
maxread(); 
delay(100); 
Firebase.setFloat("BPM", BPM); 
delay(200); 
Firebase.setFloat("SPO2", SPO2); 
delay(200); 
lcd.clear(); 
lcd.setCursor(0, 0); 
lcd.print("HR:"); 
lcd.setCursor(4, 0); 
lcd.print(BPM); 
lcd.setCursor(8, 0); 
lcd.print("SPO2:"); 
lcd.setCursor(13, 0); 
lcd.print(SPO2); 
delay(500); 
} else if (status1 == "2") { 
readtemp(); 
} else if (status1 == "3") { 
servohigh(); 
} else if (status1 == "4") {
  servomedium(); 
} else if (status1 == "5") { 
servolow(); 
} 
} 
void loop() { 
maxread(); 
readbutton(); 
}
