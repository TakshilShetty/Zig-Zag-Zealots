// Zig Zag Zealots
// Author: TAKSHIL
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_system.h>
#include <esp_arduino_version.h>

const char* ssid = "LightSeekingRobot";
const char* password = "YOUR_PASSWORD";
WebServer server(80);

const int LDR_PIN = 34, TRIG_PIN = 18, ECHO_PIN = 19;
const int ENA = 25, IN1 = 26, IN2 = 27;
const int ENB = 13, IN3 = 33, IN4 = 32;
const int CH_A = 0, CH_B = 1;
const int RUN_SPEED = 200, TURN_SPEED = 200, REVERSE_SPEED = 200;
const bool INVERT_LDR = true;
const int DEADBAND = 40;
const unsigned long RUN_MS = 500, CONSTANT_MS = 3000;
const float OBSTACLE_DISTANCE = 5.0;
const unsigned long ULTRASONIC_MS = 100, REVERSE_MS = 400, STOP_MS = 100;
const int TURN_MIN_MS = 250, TURN_MAX_MS = 900;

enum RobotState { STOPPED, FORWARD, TUMBLING, OBSTACLE_STOP, REVERSING, OBSTACLE_TURN, CHECK_PATH };
RobotState state = STOPPED;
bool running = false, constantLight = false, obstacleDetected = false;
int currentLight = 0, prevLight = 0, difference = 0;
float distanceCM = -1;
unsigned long lastSample = 0, lastUltrasonic = 0, constantStart = 0;
unsigned long stateStart = 0, turnDuration = 0;
String action = "Stopped";

void pwmSetup(int pin, int channel) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(pin, 1000, 8);
#else
    ledcSetup(channel, 1000, 8);
    ledcAttachPin(pin, channel);
#endif
}
void pwmWrite(int pin, int channel, int speed) {
    speed = constrain(speed, 0, 255);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(pin, speed);
#else
    ledcWrite(channel, speed);
#endif
}
void setMotors(int left, int right) {
    pwmWrite(ENA, CH_A, 0);
    pwmWrite(ENB, CH_B, 0);
    digitalWrite(IN1, left > 0 ? HIGH : LOW);
    digitalWrite(IN2, left < 0 ? HIGH : LOW);
    digitalWrite(IN3, right > 0 ? HIGH : LOW);
    digitalWrite(IN4, right < 0 ? HIGH : LOW);
    pwmWrite(ENA, CH_A, abs(left));
    pwmWrite(ENB, CH_B, abs(right));
}
void moveForward() { setMotors(RUN_SPEED, RUN_SPEED); }
void moveBackward() { setMotors(-REVERSE_SPEED, -REVERSE_SPEED); }
void stopMotors() { setMotors(0, 0); }

int readLight() {
    long sum = 0;
    for (int i = 0; i < 10; i++) sum += analogRead(LDR_PIN);
    int value = sum / 10;
    if (INVERT_LDR) value = 4095 - value;
    return value;
}
float readDistance() {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    unsigned long duration = pulseIn(ECHO_PIN, HIGH, 25000UL);
    if (duration == 0) return -1;
    return duration * 0.0343 / 2.0;
}
void updateUltrasonic() {
    unsigned long now = millis();
    if (now - lastUltrasonic < ULTRASONIC_MS) return;
    lastUltrasonic = now;
    distanceCM = readDistance();
    obstacleDetected = distanceCM > 0 && distanceCM <= OBSTACLE_DISTANCE;
}
void resetConstantTimer() {
    constantLight = false;
    constantStart = 0;
}
void startForward() {
    state = FORWARD;
    resetConstantTimer();
    currentLight = readLight();
    prevLight = currentLight;
    difference = 0;
    lastSample = millis();
    action = "Moving Forward";
    moveForward();
}
void startTumble(bool avoidingObstacle) {
    resetConstantTimer();
    turnDuration = random(TURN_MIN_MS, TURN_MAX_MS + 1);
    stateStart = millis();
    state = avoidingObstacle ? OBSTACLE_TURN : TUMBLING;
    if (random(0, 2) == 0) {
        setMotors(-TURN_SPEED, TURN_SPEED);
        action = avoidingObstacle ? "Avoiding Obstacle - Left" : "Tumbling Left";
    } else {
        setMotors(TURN_SPEED, -TURN_SPEED);
        action = avoidingObstacle ? "Avoiding Obstacle - Right" : "Tumbling Right";
    }
    Serial.println(action);
}
void startObstacleAvoidance() {
    stopMotors();
    resetConstantTimer();
    state = OBSTACLE_STOP;
    stateStart = millis();
    action = "Obstacle Detected - Stopping";
    Serial.print("Obstacle detected at ");
    Serial.print(distanceCM);
    Serial.println(" cm");
}
void startRobot() {
    if (running) return;
    running = true;
    difference = 0;
    distanceCM = readDistance();
    obstacleDetected = distanceCM > 0 && distanceCM <= OBSTACLE_DISTANCE;
    lastUltrasonic = millis();
    if (obstacleDetected) startObstacleAvoidance();
    else startForward();
    Serial.println("Robot Started");
}
void stopRobot() {
    running = false;
    state = STOPPED;
    stopMotors();
    resetConstantTimer();
    difference = 0;
    action = "Stopped";
    Serial.println("Robot Stopped");
}
void runAlgorithm() {
    updateUltrasonic();
    unsigned long now = millis();
    if (now - lastSample >= RUN_MS && state != FORWARD) {
        currentLight = readLight();
        lastSample = now;
    }
    if (!running) return;
    if (state == FORWARD && obstacleDetected) {
        startObstacleAvoidance();
        return;
    }
    switch (state) {
        case STOPPED:
            stopMotors();
            break;
        case OBSTACLE_STOP:
            if (now - stateStart >= STOP_MS) {
                state = REVERSING;
                stateStart = millis();
                action = "Obstacle Detected - Reversing";
                moveBackward();
            }
            break;
        case REVERSING:
            if (now - stateStart >= REVERSE_MS) startTumble(true);
            break;
        case TUMBLING:
        case OBSTACLE_TURN:
            if (now - stateStart >= turnDuration) {
                stopMotors();
                state = CHECK_PATH;
                stateStart = millis();
                action = "Checking Path";
            }
            break;
        case CHECK_PATH:
            if (now - stateStart >= 100) {
                distanceCM = readDistance();
                obstacleDetected = distanceCM > 0 && distanceCM <= OBSTACLE_DISTANCE;
                lastUltrasonic = millis();
                if (obstacleDetected) startObstacleAvoidance();
                else startForward();
            }
            break;
        case FORWARD:
            if (now - lastSample < RUN_MS) break;
            {
                unsigned long previousSample = lastSample;
                lastSample = now;
                currentLight = readLight();
                difference = currentLight - prevLight;
                Serial.print("Light: ");
                Serial.print(currentLight);
                Serial.print(" | Difference: ");
                Serial.print(difference);
                Serial.print(" | Distance: ");
                Serial.println(distanceCM);
                if (difference > DEADBAND) {
                    resetConstantTimer();
                    action = "Brighter - Moving Forward";
                } else if (difference < -DEADBAND) {
                    startTumble(false);
                } else {
                    if (!constantLight) {
                        constantLight = true;
                        constantStart = previousSample;
                    }
                    action = "Constant Light - Exploring";
                    if (now - constantStart >= CONSTANT_MS) startTumble(false);
                }
                prevLight = currentLight;
            }
            break;
    }
}

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Light Seeking Robot</title>
<style>
* { box-sizing: border-box; }
body { background: #0f172a; color: white; font-family: Arial, sans-serif; text-align: center; margin: 0; padding: 20px; }
.container { max-width: 650px; margin: auto; }
h1 { font-size: 28px; }
.subtitle { color: #94a3b8; margin-bottom: 25px; }
.card { background: #1e293b; padding: 22px; margin: 15px 0; border-radius: 15px; }
.label { color: #94a3b8; font-size: 15px; }
.value { font-size: 30px; font-weight: bold; margin-top: 12px; }
button { width: 46%; padding: 20px; border: none; border-radius: 12px; color: white; font-size: 20px; font-weight: bold; cursor: pointer; margin: 5px; }
.start { background: #16a34a; }
.stop { background: #dc2626; }
.progress { background: #334155; height: 18px; border-radius: 10px; overflow: hidden; margin-top: 18px; }
.bar { background: #facc15; height: 100%; width: 0%; transition: width 0.2s; }
#action { font-size: 20px; }
#connection { color: #94a3b8; margin-top: 20px; }
</style>
</head>
<body>
<div class="container">
<h1>Light Seeking Robot</h1>
<p class="subtitle">Bacteria Inspired Run-and-Tumble Algorithm<br>With Obstacle Avoidance</p>
<div class="card"><div class="label">Robot Control</div><br>
<button class="start" onclick="control('start')">START</button>
<button class="stop" onclick="control('stop')">STOP</button></div>
<div class="card"><div class="label">Robot Status</div><div class="value" id="status">STOPPED</div></div>
<div class="card"><div class="label">Live Light Intensity</div><div class="value" id="light">0</div><div class="progress"><div class="bar" id="bar"></div></div></div>
<div class="card"><div class="label">Intensity Difference</div><div class="value" id="difference">0</div></div>
<div class="card"><div class="label">Obstacle Distance</div><div class="value" id="distance">-- cm</div></div>
<div class="card"><div class="label">Obstacle Status</div><div class="value" id="obstacle">UNKNOWN</div></div>
<div class="card"><div class="label">Current Action</div><div class="value" id="action">Stopped</div></div>
<div id="connection">Connecting...</div>
</div>
<script>
async function control(command) {
    try {
        const response = await fetch("/" + command, {method: "POST"});
        if (!response.ok) throw new Error("Command failed");
        await updateDashboard();
    } catch (error) {
        document.getElementById("connection").innerText = "Command failed";
    }
}
async function updateDashboard() {
    try {
        const response = await fetch("/data", {cache: "no-store"});
        if (!response.ok) throw new Error("Connection failed");
        const data = await response.json();
        document.getElementById("light").innerText = data.light;
        document.getElementById("difference").innerText = data.difference;
        document.getElementById("action").innerText = data.action;
        const status = document.getElementById("status");
        status.innerText = data.running ? "RUNNING" : "STOPPED";
        status.style.color = data.running ? "#22c55e" : "#ef4444";
        document.getElementById("bar").style.width = (data.light / 4095 * 100) + "%";
        document.getElementById("distance").innerText = data.distance < 0 ? "No Echo" : data.distance.toFixed(1) + " cm";
        const obstacle = document.getElementById("obstacle");
        if (data.distance < 0) {
            obstacle.innerText = "UNKNOWN";
            obstacle.style.color = "#facc15";
        } else if (data.obstacle) {
            obstacle.innerText = "DETECTED";
            obstacle.style.color = "#ef4444";
        } else {
            obstacle.innerText = "CLEAR";
            obstacle.style.color = "#22c55e";
        }
        document.getElementById("connection").innerText = "Connected to ESP32";
    } catch (error) {
        document.getElementById("connection").innerText = "Connection Lost";
    }
}
setInterval(updateDashboard, 500);
updateDashboard();
</script>
</body>
</html>
)rawliteral";

void handleRoot() { server.send_P(200, "text/html", webpage); }
void handleStart() { startRobot(); server.send(200, "text/plain", "Started"); }
void handleStop() { stopRobot(); server.send(200, "text/plain", "Stopped"); }
void handleData() {
    String json = "{";
    json += "\"light\":";
    json += currentLight;
    json += ",\"difference\":";
    json += difference;
    json += ",\"distance\":";
    json += String(distanceCM, 1);
    json += ",\"obstacle\":";
    json += (obstacleDetected ? "true" : "false");
    json += ",\"running\":";
    json += (running ? "true" : "false");
    json += ",\"action\":\"";
    json += action;
    json += "\"}";
    server.send(200, "application/json", json);
}
void setup() {
    Serial.begin(115200);
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);
    pinMode(ENA, OUTPUT);
    pinMode(ENB, OUTPUT);
    digitalWrite(ENA, LOW);
    digitalWrite(ENB, LOW);
    pwmSetup(ENA, CH_A);
    pwmSetup(ENB, CH_B);
    stopMotors();
    pinMode(LDR_PIN, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(LDR_PIN, ADC_11db);
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    digitalWrite(TRIG_PIN, LOW);
    randomSeed(esp_random());
    currentLight = readLight();
    prevLight = currentLight;
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssid, password);
    Serial.println("Wi-Fi Access Point Started");
    Serial.print("Wi-Fi Name: ");
    Serial.println(ssid);
    Serial.print("Dashboard IP: ");
    Serial.println(WiFi.softAPIP());
    server.on("/", HTTP_GET, handleRoot);
    server.on("/start", HTTP_POST, handleStart);
    server.on("/stop", HTTP_POST, handleStop);
    server.on("/data", HTTP_GET, handleData);
    server.begin();
    Serial.println("Dashboard Ready");
    Serial.println("Waiting for START command");
}
void loop() {
    server.handleClient();
    runAlgorithm();
}
