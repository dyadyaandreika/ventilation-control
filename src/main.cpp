#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <LiquidCrystal.h>
#include <EventButton.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Preferences.h>
#include <esp_arduino_version.h>   // можно и в самый верх, к остальным include

// ======================================================
//  СОВМЕСТИМОСТЬ ШИМ: core 2.x и core 3.x
// ======================================================
#define FAN_PWM_CHANNEL 0

void fanPwmSetup() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(PWM_FAN_PIN, 5000, 8);            // core 3.x
#else
    ledcSetup(FAN_PWM_CHANNEL, 5000, 8);         // core 2.x
    ledcAttachPin(PWM_FAN_PIN, FAN_PWM_CHANNEL); // core 2.x
#endif
}

void fanPwmWrite(int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(PWM_FAN_PIN, duty);                // в 3.x пишем ПО ПИНУ
#else
    ledcWrite(FAN_PWM_CHANNEL, duty);            // в 2.x пишем ПО КАНАЛУ
#endif
}
// ======================================================
//  НАСТРОЙКИ
// ======================================================
const char* ssid = "REMOVED";
const char* password = "REMOVED";
const char* hostname = "ventilation-control";

// ======================================================
//  ПИНЫ
// ======================================================
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
const int LCD_BACKLIGHT = 10;

const int JOY_X_PIN = 2;
const int JOY_Y_PIN = 3;
const int JOY_SW_PIN = 1;

const int RELAY_PIN_1 = 10;
const int RELAY_PIN_2 = 11;
const int RELAY_PIN_3 = 12;
const int RELAY_PIN_4 = 13;

const int PWM_FAN_PIN = 14;
const int ONE_WIRE_BUS = 15;
int fanSpeed = 0;

bool relayStates[4] = {false, false, false, false};

// ======================================================
//  ХРАНЕНИЕ ИМЁН ДАТЧИКОВ
// ======================================================
Preferences preferences;
const int MAX_SENSORS = 2;
String sensorNames[MAX_SENSORS] = {"Датчик 1", "Датчик 2"};
String sensorAddresses[MAX_SENSORS] = {"", ""};
float sensorTemps[MAX_SENSORS] = {0.0, 0.0};
bool sensorFound[MAX_SENSORS] = {false, false};
int sensorCount = 0;

// ======================================================
//  ДАТЧИК ТЕМПЕРАТУРЫ
// ======================================================
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
unsigned long lastTempRead = 0;
const unsigned long TEMP_INTERVAL = 2000;

// ======================================================
//  ФИЛЬТР ДЖОЙСТИКА v3 — быстрый, но без дребезга
//  Медиана по 5 отсчётам: убирает одиночные выбросы,
//  но НЕ добавляет ощутимой задержки (~90 мс)
// ======================================================
#define JOY_MEDIAN_WIN    5    // окно медианы (3 = мин. задержка, 7 = сильнее сглаживание)
#define JOY_DEAD_ZONE     25   // процент мёртвой зоны (как в рабочей версии)
#define JOY_FILTER_ENABLE 1    // 0 = фильтр выключен совсем (чистый analogRead)

class JoystickFilter {
private:
    int buf[JOY_MEDIAN_WIN];
    int idx;
    bool ready;
public:
    JoystickFilter() : idx(0), ready(false) {
        for (int i = 0; i < JOY_MEDIAN_WIN; i++) buf[i] = 0;
    }

    void reset() { ready = false; }

    int read(int pin) {
#if JOY_FILTER_ENABLE == 0
        return analogRead(pin);   // режим отладки: без фильтра
#endif
        int raw = analogRead(pin);

        if (!ready) {             // первое чтение — заполнить буфер
            for (int i = 0; i < JOY_MEDIAN_WIN; i++) buf[i] = raw;
            ready = true;
            return raw;
        }

        buf[idx] = raw;
        idx = (idx + 1) % JOY_MEDIAN_WIN;

        // сортировка вставками 5 элементов + медиана
        int sorted[JOY_MEDIAN_WIN];
        memcpy(sorted, buf, sizeof(buf));
        for (int i = 1; i < JOY_MEDIAN_WIN; i++) {
            int v = sorted[i];
            int j = i - 1;
            while (j >= 0 && sorted[j] > v) { sorted[j + 1] = sorted[j]; j--; }
            sorted[j + 1] = v;
        }
        return sorted[JOY_MEDIAN_WIN / 2];
    }
};

JoystickFilter joyXFilter;
JoystickFilter joyYFilter;

int X_CENTER = 2100;
int Y_CENTER = 2060;

// ======================================================
//  КАЛИБРОВКА
// ======================================================
const int X_MIN = 100;
const int X_MAX = 4000;
const int Y_MIN = 100;
const int Y_MAX = 4000;
const int DEAD_ZONE = JOY_DEAD_ZONE;

// ======================================================
//  МЕНЮ
// ======================================================
const char* menuItems[] = {
  "Relay 2",
  "Relay 3",
  "Relay 4",
  "Fan Speed",
  "All ON",
  "All OFF"
};
const int ITEMS_COUNT = 6;
int currentItem = 0;

int lastXNav = 0;
int lastYNav = 0;
unsigned long lastMoveTime = 0;
const unsigned long DEBOUNCE_DELAY = 350;

EventButton joystickButton(JOY_SW_PIN);

WebServer server(80);

// ======================================================
//  ОБЩИЕ ДАННЫЕ
// ======================================================
volatile int webXPercent = 50;
volatile int webYPercent = 50;
volatile bool webSW = false;
volatile int webRawX = 0;
volatile int webRawY = 0;
volatile bool otaRunning = false;
volatile float webTemp1 = 0.0;
volatile float webTemp2 = 0.0;
volatile bool webSensor1Found = false;
volatile bool webSensor2Found = false;
String webSensorName1 = "Датчик 1";
String webSensorName2 = "Датчик 2";

TaskHandle_t taskCore0Handle = NULL;
TaskHandle_t taskCore1Handle = NULL;

// ======================================================
//  HTML (без изменений)
// ======================================================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset='UTF-8'>
    <meta name='viewport' content='width=device-width, initial-scale=1'>
    <title>ESP32-S3 - Управление вентиляцией</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: 'Segoe UI', Arial, sans-serif; background: #0a0a0a; color: #00ff88; display: flex; justify-content: center; align-items: center; min-height: 100vh; margin: 0; }
        .container { background: #1a1a2e; padding: 30px; border-radius: 20px; border: 2px solid #00ff88; box-shadow: 0 0 60px #00ff8833; max-width: 550px; width: 90%; text-align: center; }
        h1 { color: #00ff88; border-bottom: 2px solid #00ff8844; padding-bottom: 15px; margin-bottom: 20px; font-size: 22px; }
        .sensors-display { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin: 10px 0; }
        .sensor-item { background: #0a0a0a; padding: 10px; border-radius: 8px; border: 1px solid #00ff8844; font-size: 14px; }
        .sensor-item .name { color: #ffaa00; font-size: 12px; }
        .sensor-item .value { color: #00ff88; font-size: 20px; font-weight: bold; }
        .sensor-item .status { font-size: 10px; color: #8888aa; }
        .sensor-item.off { border-color: #ff444466; }
        .menu-display { background: #0a0a0a; padding: 15px; border-radius: 10px; margin: 10px 0; border: 1px solid #00ff8844; font-size: 18px; min-height: 60px; display: flex; align-items: center; justify-content: center; }
        .menu-display .selected { color: #00ff88; font-weight: bold; }
        .menu-display .arrow { color: #ffaa00; margin: 0 10px; }
        .joystick-container { position: relative; width: 200px; height: 200px; margin: 15px auto; background: #0a0a0a; border-radius: 50%; border: 3px solid #00ff88; box-shadow: inset 0 0 30px #00ff8822; }
        .joystick-base { position: absolute; width: 60px; height: 60px; background: #00ff8833; border-radius: 50%; top: 50%; left: 50%; transform: translate(-50%, -50%); border: 2px solid #00ff8866; }
        .joystick-stick { position: absolute; width: 40px; height: 40px; background: #00ff88; border-radius: 50%; top: 50%; left: 50%; transform: translate(-50%, -50%); box-shadow: 0 0 30px #00ff88; transition: none; }
        .relay-status { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; margin: 15px 0; }
        .relay-item { background: #0a0a0a; padding: 8px; border-radius: 8px; border: 1px solid #00ff8844; font-size: 13px; }
        .relay-item.on { border-color: #00ff88; background: #00ff8811; }
        .relay-item.off { border-color: #ff444466; background: #ff444411; }
        .relay-item .status-dot { display: inline-block; width: 10px; height: 10px; border-radius: 50%; margin-right: 5px; }
        .relay-item.on .status-dot { background: #00ff88; }
        .relay-item.off .status-dot { background: #ff4444; }
        .fan-control { background: #0a0a0a; padding: 10px; border-radius: 8px; margin: 10px 0; border: 1px solid #00ff8844; }
        .fan-control .fan-bar { width: 100%; height: 20px; background: #1a1a2e; border-radius: 10px; overflow: hidden; margin: 5px 0; }
        .fan-control .fan-bar-fill { height: 100%; background: #00ff88; transition: width 0.3s; border-radius: 10px; }
        .info-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin: 10px 0; }
        .info-item { background: #0a0a0a; padding: 8px; border-radius: 8px; border: 1px solid #00ff8844; }
        .info-label { font-size: 10px; color: #8888aa; text-transform: uppercase; }
        .info-value { font-size: 16px; font-weight: bold; color: #00ff88; }
        .status { padding: 10px; border-radius: 8px; margin: 10px 0; font-size: 16px; font-weight: bold; }
        .status-pressed { background: #00ff8822; border: 1px solid #00ff88; color: #00ff88; }
        .status-released { background: #ff444422; border: 1px solid #ff4444; color: #ff4444; }
        .footer { margin-top: 15px; font-size: 11px; color: #8888aa; }
        .nav-hint { color: #8888aa; font-size: 12px; margin: 8px 0; }
        .debug-info { font-size: 10px; color: #666; margin-top: 8px; padding: 6px; background: #0a0a0a; border-radius: 5px; font-family: monospace; }
        .ota-section { margin: 15px 0; padding: 15px; border: 1px solid #ffaa0044; border-radius: 10px; background: #0a0a0a; }
        .ota-section h3 { color: #ffaa00; font-size: 14px; margin-bottom: 10px; }
        .ota-btn { background: #ffaa00; color: #0a0a0a; border: none; padding: 10px 25px; border-radius: 8px; font-size: 16px; font-weight: bold; cursor: pointer; transition: all 0.3s; }
        .ota-btn:hover { background: #ffcc44; transform: scale(1.02); }
        .ota-btn:disabled { opacity: 0.5; cursor: not-allowed; transform: none; }
        .ota-file-input { display: none; }
        .ota-progress { width: 100%; height: 10px; background: #1a1a2e; border-radius: 5px; overflow: hidden; margin-top: 10px; display: none; }
        .ota-progress-bar { height: 100%; width: 0%; background: #ffaa00; border-radius: 5px; transition: width 0.5s; }
        .ota-message { font-size: 12px; color: #8888aa; margin-top: 5px; }
        .ota-status { font-size: 10px; color: #ffaa00; margin-top: 5px; }
        .name-edit { display: flex; gap: 5px; margin-top: 5px; }
        .name-edit input { background: #0a0a0a; border: 1px solid #00ff8844; color: #00ff88; padding: 3px 6px; border-radius: 4px; font-size: 12px; width: 80px; }
        .name-edit button { background: #00ff8844; border: none; color: #00ff88; padding: 3px 8px; border-radius: 4px; cursor: pointer; font-size: 12px; }
        .name-edit button:hover { background: #00ff8866; }
    </style>
</head>
<body>
    <div class="container">
        <h1>🌀 УПРАВЛЕНИЕ ВЕНТИЛЯЦИЕЙ</h1>
        
        <div class="sensors-display" id="sensorsDisplay">
            <div class="sensor-item off" id="sensor1">
                <div class="name" id="sensorName1">Датчик 1</div>
                <div class="value" id="sensorValue1">--.-</div>
                <div class="status" id="sensorStatus1">°C</div>
                <div class="name-edit">
                    <input type="text" id="nameInput1" placeholder="Имя" maxlength="12">
                    <button onclick="saveName(1)">Сохранить</button>
                </div>
            </div>
            <div class="sensor-item off" id="sensor2">
                <div class="name" id="sensorName2">Датчик 2</div>
                <div class="value" id="sensorValue2">--.-</div>
                <div class="status" id="sensorStatus2">°C</div>
                <div class="name-edit">
                    <input type="text" id="nameInput2" placeholder="Имя" maxlength="12">
                    <button onclick="saveName(2)">Сохранить</button>
                </div>
            </div>
        </div>
        
        <div class="menu-display" id="menuDisplay">
            <span class="arrow">▶</span>
            <span class="selected" id="menuItem">Relay 2</span>
        </div>
        <div class="nav-hint">⬆⬇ Навигация | ➡ Выбор | ⬅ Назад | SW Нажатие</div>
        <div class="relay-status" id="relayStatus">
            <div class="relay-item off" id="relay1"><span class="status-dot"></span>Реле 1 (Вент): ВЫКЛ</div>
            <div class="relay-item off" id="relay2"><span class="status-dot"></span>Реле 2: ВЫКЛ</div>
            <div class="relay-item off" id="relay3"><span class="status-dot"></span>Реле 3: ВЫКЛ</div>
            <div class="relay-item off" id="relay4"><span class="status-dot"></span>Реле 4: ВЫКЛ</div>
        </div>
        <div class="fan-control">
            <div style="display:flex;justify-content:space-between;">
                <span>Скорость вентилятора</span>
                <span id="fanSpeedText">0%</span>
            </div>
            <div class="fan-bar">
                <div class="fan-bar-fill" id="fanBar" style="width:0%"></div>
            </div>
        </div>
        <div class="joystick-container" id="joyContainer">
            <div class="joystick-base"></div>
            <div class="joystick-stick" id="joyStick"></div>
        </div>
        <div class="info-grid">
            <div class="info-item"><div class="info-label">X</div><div class="info-value" id="xValue">50%</div></div>
            <div class="info-item"><div class="info-label">Y</div><div class="info-value" id="yValue">50%</div></div>
        </div>
        <div id="statusDisplay" class="status status-released">⏹️ КНОПКА ОТПУЩЕНА</div>
        <div class="debug-info" id="debugInfo">Raw: X=0 Y=0</div>
        
        <div class="ota-section">
            <h3>📡 ОБНОВЛЕНИЕ ПРОШИВКИ (OTA)</h3>
            <button class="ota-btn" id="otaBtn" onclick="document.getElementById('otaFileInput').click()">
                📤 Выбрать файл прошивки (.bin)
            </button>
            <input type="file" class="ota-file-input" id="otaFileInput" accept=".bin">
            <div class="ota-progress" id="otaProgress">
                <div class="ota-progress-bar" id="otaProgressBar"></div>
            </div>
            <div class="ota-message" id="otaMessage">Выберите файл прошивки</div>
            <div class="ota-status" id="otaStatus">OTA: Готов</div>
        </div>
        
        <div class="footer">
            IP: <span id="ipAddress">REMOVED</span>
            <br>Обновление: <span id="updateTime">0</span> мс
        </div>
    </div>
    <script>
        const joyStick = document.getElementById('joyStick');
        const xValue = document.getElementById('xValue');
        const yValue = document.getElementById('yValue');
        const statusDisplay = document.getElementById('statusDisplay');
        const updateTime = document.getElementById('updateTime');
        const menuItem = document.getElementById('menuItem');
        const debugInfo = document.getElementById('debugInfo');
        const fanBar = document.getElementById('fanBar');
        const fanSpeedText = document.getElementById('fanSpeedText');
        const otaStatus = document.getElementById('otaStatus');
        const otaMessage = document.getElementById('otaMessage');
        const otaProgress = document.getElementById('otaProgress');
        const otaProgressBar = document.getElementById('otaProgressBar');
        const otaBtn = document.getElementById('otaBtn');
        const relayElements = [
            document.getElementById('relay1'),
            document.getElementById('relay2'),
            document.getElementById('relay3'),
            document.getElementById('relay4')
        ];
        const sensorElements = [
            { name: document.getElementById('sensorName1'), value: document.getElementById('sensorValue1'), status: document.getElementById('sensorStatus1'), el: document.getElementById('sensor1'), input: document.getElementById('nameInput1') },
            { name: document.getElementById('sensorName2'), value: document.getElementById('sensorValue2'), status: document.getElementById('sensorStatus2'), el: document.getElementById('sensor2'), input: document.getElementById('nameInput2') }
        ];

        function saveName(sensorId) {
            const input = document.getElementById('nameInput' + sensorId);
            const name = input.value.trim();
            if (name) {
                fetch('/api/setname?sensor=' + sensorId + '&name=' + encodeURIComponent(name))
                    .then(response => response.json())
                    .then(data => {
                        if (data.success) {
                            sensorElements[sensorId-1].name.textContent = name;
                            input.value = '';
                        }
                    })
                    .catch(error => console.error('Ошибка:', error));
            }
        }

        document.getElementById('otaFileInput').addEventListener('change', function(e) {
            const file = e.target.files[0];
            if (!file) return;
            
            otaBtn.disabled = true;
            otaMessage.textContent = 'Подготовка: ' + file.name;
            otaProgress.style.display = 'block';
            otaProgressBar.style.width = '0%';
            
            const formData = new FormData();
            formData.append('firmware', file, file.name);
            
            const xhr = new XMLHttpRequest();
            xhr.open('POST', '/ota/update', true);
            xhr.timeout = 120000;
            
            xhr.upload.onprogress = function(event) {
                if (event.lengthComputable) {
                    const percent = Math.round((event.loaded / event.total) * 100);
                    otaProgressBar.style.width = percent + '%';
                    otaMessage.textContent = 'Отправка: ' + percent + '%';
                }
            };
            
            xhr.onload = function() {
                try {
                    const data = JSON.parse(xhr.responseText);
                    otaMessage.textContent = data.message || 'Готово!';
                    otaProgressBar.style.width = '100%';
                    if (data.success) {
                        setTimeout(() => { location.reload(); }, 3000);
                    }
                } catch (e) {
                    otaMessage.textContent = 'Ошибка ответа сервера';
                }
                otaBtn.disabled = false;
            };
            
            xhr.onerror = function() {
                otaMessage.textContent = 'Ошибка сети!';
                otaBtn.disabled = false;
                otaProgress.style.display = 'none';
            };
            
            xhr.ontimeout = function() {
                otaMessage.textContent = 'Превышен таймаут!';
                otaBtn.disabled = false;
                otaProgress.style.display = 'none';
            };
            
            xhr.send(formData);
        });

        function updateJoystick() {
            fetch('/api/joystick')
                .then(response => response.json())
                .then(data => {
                    const x = data.xPercent - 50;
                    const y = data.yPercent - 50;
                    const maxMove = 65;
                    const moveX = (x / 50) * maxMove;
                    const moveY = (y / 50) * maxMove;
                    joyStick.style.transform = `translate(calc(-50% + ${moveX}px), calc(-50% + ${moveY}px))`;
                    joyStick.style.background = data.swPressed ? '#ff4444' : '#00ff88';
                    xValue.textContent = data.xPercent + '%';
                    yValue.textContent = data.yPercent + '%';
                    if (data.swPressed) {
                        statusDisplay.textContent = '🔴 НАЖАТА!';
                        statusDisplay.className = 'status status-pressed';
                    } else {
                        statusDisplay.textContent = '⏹️ ОТПУЩЕНА';
                        statusDisplay.className = 'status status-released';
                    }
                    menuItem.textContent = data.menuItem;
                    updateTime.textContent = data.updateTime;
                    if (data.rawX !== undefined) {
                        debugInfo.textContent = 'Raw: X=' + data.rawX + ' Y=' + data.rawY;
                    }
                    if (data.relays) {
                        for (let i = 0; i < 4; i++) {
                            const el = relayElements[i];
                            if (data.relays[i]) {
                                el.className = 'relay-item on';
                                el.innerHTML = '<span class="status-dot"></span>' + 
                                    (i === 0 ? 'Реле 1 (Вент): ВКЛ' : 'Реле ' + (i+1) + ': ВКЛ');
                            } else {
                                el.className = 'relay-item off';
                                el.innerHTML = '<span class="status-dot"></span>' + 
                                    (i === 0 ? 'Реле 1 (Вент): ВЫКЛ' : 'Реле ' + (i+1) + ': ВЫКЛ');
                            }
                        }
                    }
                    if (data.fanSpeed !== undefined) {
                        fanBar.style.width = data.fanSpeed + '%';
                        fanSpeedText.textContent = data.fanSpeed + '%';
                    }
                    if (data.otaStatus !== undefined) {
                        otaStatus.textContent = data.otaStatus;
                    }
                    if (data.sensorNames) {
                        for (let i = 0; i < 2; i++) {
                            sensorElements[i].name.textContent = data.sensorNames[i];
                        }
                    }
                    if (data.sensorTemps) {
                        for (let i = 0; i < 2; i++) {
                            if (data.sensorFound[i]) {
                                sensorElements[i].value.textContent = data.sensorTemps[i].toFixed(1);
                                sensorElements[i].status.textContent = '°C ✅';
                                sensorElements[i].el.className = 'sensor-item';
                            } else {
                                sensorElements[i].value.textContent = '--.-';
                                sensorElements[i].status.textContent = '❌ Нет датчика';
                                sensorElements[i].el.className = 'sensor-item off';
                            }
                        }
                    }
                })
                .catch(error => { console.error('Ошибка:', error); });
        }
        setInterval(updateJoystick, 100);
        updateJoystick();
    </script>
</body>
</html>
)rawliteral";

// ======================================================
//  ФУНКЦИИ
// ======================================================
int mapJoystick(int value, int center, int minVal, int maxVal) {
    int delta = value - center;
    int maxDelta = max(abs(center - minVal), abs(maxVal - center));
    if (maxDelta < 1) maxDelta = 1;
    int percent = (delta * 100) / maxDelta;
    percent = constrain(percent, -100, 100);
    if (abs(percent) < DEAD_ZONE) percent = 0;
    return map(percent, -100, 100, 0, 100);
}

// ======================================================
//  ⭐ АВТОКАЛИБРОВКА ДЖОЙСТИКА
// ======================================================
void calibrateJoystick() {
    Serial.println("Калибровка джойстика — НЕ ТРОГАЙТЕ РУЧКУ 1 сек...");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Calibrating...");
    lcd.setCursor(0, 1);
    lcd.print("Do not touch");

    long sumX = 0, sumY = 0;
    const int samples = 100;
    for (int i = 0; i < samples; i++) {
        sumX += analogRead(JOY_X_PIN);
        sumY += analogRead(JOY_Y_PIN);
        delay(10);
    }
    X_CENTER = sumX / samples;
    Y_CENTER = sumY / samples;

    joyXFilter.reset();   // сбрасываем буфер фильтра под новый центр
    joyYFilter.reset();

    Serial.printf("Готово. X_CENTER=%d, Y_CENTER=%d\n", X_CENTER, Y_CENTER);
}

// ======================================================
//  РАБОТА С ИМЕНАМИ ДАТЧИКОВ (Preferences)
// ======================================================
void loadSensorNames() {
    preferences.begin("sensors", false);
    for (int i = 0; i < MAX_SENSORS; i++) {
        String key = "name" + String(i);
        String name = preferences.getString(key.c_str(), "");
        if (name.length() > 0) {
            sensorNames[i] = name;
        }
    }
    preferences.end();
}

void saveSensorName(int index, String name) {
    if (index < 0 || index >= MAX_SENSORS) return;
    sensorNames[index] = name;
    preferences.begin("sensors", false);
    String key = "name" + String(index);
    preferences.putString(key.c_str(), name);
    preferences.end();
    Serial.print("Сохранено имя для датчика ");
    Serial.print(index);
    Serial.print(": ");
    Serial.println(name);
}

// ======================================================
//  УПРАВЛЕНИЕ РЕЛЕ
// ======================================================
void toggleRelay(int relayNumber) {
    if (relayNumber < 2 || relayNumber > 4) return;
    int pin;
    switch(relayNumber) {
        case 2: pin = RELAY_PIN_2; break;
        case 3: pin = RELAY_PIN_3; break;
        case 4: pin = RELAY_PIN_4; break;
    }
    relayStates[relayNumber - 1] = !relayStates[relayNumber - 1];
    digitalWrite(pin, relayStates[relayNumber - 1] ? LOW : HIGH);
    Serial.print("Реле ");
    Serial.print(relayNumber);
    Serial.println(relayStates[relayNumber - 1] ? " ВКЛ" : " ВЫКЛ");
}

void setAllRelays(bool state) {
    for (int i = 1; i < 4; i++) {
        relayStates[i] = state;
        int pin;
        switch(i) {
            case 1: pin = RELAY_PIN_2; break;
            case 2: pin = RELAY_PIN_3; break;
            case 3: pin = RELAY_PIN_4; break;
        }
        digitalWrite(pin, state ? LOW : HIGH);
    }
    Serial.println(state ? "Все реле (2-4) ВКЛ" : "Все реле (2-4) ВЫКЛ");
}

// ======================================================
//  УПРАВЛЕНИЕ ВЕНТИЛЯТОРОМ
// ======================================================
void controlFan(int speedPercent) {
    speedPercent = constrain(speedPercent, 0, 100);
    if (speedPercent > 0) {
        relayStates[0] = true;
        digitalWrite(RELAY_PIN_1, LOW);
        delay(100);
        fanSpeed = speedPercent;
        int pwmValue = map(fanSpeed, 0, 100, 0, 255);
        fanPwmWrite(pwmValue);
    } else {
        fanSpeed = 0;
        fanPwmWrite(0);
        delay(100);
        relayStates[0] = false;
        digitalWrite(RELAY_PIN_1, HIGH);
    }
}

// ======================================================
//  ПОДМЕНЮ FAN SPEED
// ======================================================
void fanSpeedMenu() {
    bool exitMenu = false;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("FAN SPEED");
    lcd.setCursor(0, 1);
    lcd.print("Speed: ");
    lcd.print(fanSpeed);
    lcd.print("% ");
    if (fanSpeed == 0) lcd.print("OFF");
    
    unsigned long lastBtn = 0;
    unsigned long enterTime = millis();
    
    while (!exitMenu) {
        // ⭐ Используем фильтрованные значения вместо raw analogRead
        int rawX = joyXFilter.read(JOY_X_PIN);
        int rawY = joyYFilter.read(JOY_Y_PIN);
        int xPos = mapJoystick(rawX, X_CENTER, X_MIN, X_MAX);
        int yPos = mapJoystick(rawY, Y_CENTER, Y_MIN, Y_MAX);
        
        webXPercent = xPos;
        webYPercent = yPos;
        webRawX = rawX;
        webRawY = rawY;
        
        int xNav = map(xPos, 0, 100, -2, 2);
        int yNav = map(yPos, 0, 100, -2, 2);
        
        if (millis() - enterTime < 500) {
            vTaskDelay(50 / portTICK_PERIOD_MS);
            continue;
        }
        
        if (millis() - lastBtn > 200) {
            if (yNav > 0) {
                int newSpeed = min(fanSpeed + 5, 100);
                controlFan(newSpeed);
                lcd.setCursor(0, 1);
                lcd.print("Speed: ");
                lcd.print(fanSpeed);
                lcd.print("% ");
                if (fanSpeed == 0) lcd.print("OFF");
                else lcd.print("   ");
                lastBtn = millis();
            } else if (yNav < 0) {
                int newSpeed = max(fanSpeed - 5, 0);
                controlFan(newSpeed);
                lcd.setCursor(0, 1);
                lcd.print("Speed: ");
                lcd.print(fanSpeed);
                lcd.print("% ");
                if (fanSpeed == 0) lcd.print("OFF");
                else lcd.print("   ");
                lastBtn = millis();
            }
            if (xNav > 1 || xNav < -1) {
                exitMenu = true;
            }
        }
        
        joystickButton.update();
        if (webSW) {
            webSW = false;
            if (fanSpeed > 0) {
                controlFan(0);
            } else {
                controlFan(50);
            }
            lcd.setCursor(0, 1);
            lcd.print("Speed: ");
            lcd.print(fanSpeed);
            lcd.print("% ");
            if (fanSpeed == 0) lcd.print("OFF");
            else lcd.print("   ");
            lastBtn = millis();
        }
        
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}

// ======================================================
//  ОБРАБОТЧИК КНОПКИ
// ======================================================
void onButtonCallback(InputEventType et, EventButton& eb) {
    if (et == InputEventType::CLICKED) {
        webSW = true;
        Serial.println("Кнопка нажата!");
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("CLICK!");
        delay(300);
        showMenu();
    }
}

// ======================================================
//  ЧТЕНИЕ ТЕМПЕРАТУРЫ (ДВА ДАТЧИКА)
// ======================================================
void readTemperatures() {
    sensors.requestTemperatures();
    int found = 0;
    
    for (int i = 0; i < sensorCount && i < MAX_SENSORS; i++) {
        float temp = sensors.getTempCByIndex(i);
        if (temp != DEVICE_DISCONNECTED_C) {
            sensorTemps[i] = temp;
            sensorFound[i] = true;
            found++;
        } else {
            sensorFound[i] = false;
            sensorTemps[i] = 0.0;
        }
    }
    
    if (sensorCount >= 1) {
        webTemp1 = sensorTemps[0];
        webSensor1Found = sensorFound[0];
        webSensorName1 = sensorNames[0];
    }
    if (sensorCount >= 2) {
        webTemp2 = sensorTemps[1];
        webSensor2Found = sensorFound[1];
        webSensorName2 = sensorNames[1];
    }
}

// ======================================================
//  ОБРАБОТЧИК ДЖОЙСТИКА (с фильтрацией)
// ======================================================
void processJoystick() {
    // ⭐ Используем фильтрованные значения
    int rawX = joyXFilter.read(JOY_X_PIN);
    int rawY = joyYFilter.read(JOY_Y_PIN);
    
    int xPos = mapJoystick(rawX, X_CENTER, X_MIN, X_MAX);
    int yPos = mapJoystick(rawY, Y_CENTER, Y_MIN, Y_MAX);
    
    webXPercent = xPos;
    webYPercent = yPos;
    webRawX = rawX;
    webRawY = rawY;
    
    int xNav = map(xPos, 0, 100, -2, 2);
    int yNav = map(yPos, 0, 100, -2, 2);
    
    if ((xNav != lastXNav || yNav != lastYNav) && 
        (millis() - lastMoveTime > DEBOUNCE_DELAY)) {
        
        if (abs(xNav) > 0 || abs(yNav) > 0) {
            lastMoveTime = millis();
            
            if (yNav > 0) {
                currentItem--;
                if (currentItem < 0) currentItem = ITEMS_COUNT - 1;
                showMenu();
            } else if (yNav < 0) {
                currentItem++;
                if (currentItem >= ITEMS_COUNT) currentItem = 0;
                showMenu();
            }
            
            if (xNav > 0) {
                lcd.clear();
                lcd.setCursor(0, 0);
                lcd.print("SELECTED:");
                lcd.setCursor(0, 1);
                lcd.print(menuItems[currentItem]);
                
                if (currentItem == 3) {
                    fanSpeedMenu();
                    showMenu();
                } else {
                    int relayNum = currentItem + 2;
                    toggleRelay(relayNum);
                    delay(800);
                    showMenu();
                }
            } else if (xNav < 0) {
                lcd.clear();
                lcd.setCursor(0, 0);
                lcd.print("BACK");
                delay(500);
                showMenu();
            }
        }
        
        lastXNav = xNav;
        lastYNav = yNav;
    }
}

// ======================================================
//  МЕНЮ
// ======================================================
void showMenu() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(">");
    lcd.print(menuItems[currentItem]);
    
    lcd.setCursor(0, 1);
    if (sensorCount >= 1 && sensorFound[0]) {
        lcd.print("T1=");
        lcd.print(sensorTemps[0], 1);
        lcd.print("C ");
    } else {
        lcd.print("T1=--- ");
    }
    
    if (sensorCount >= 2 && sensorFound[1]) {
        lcd.print("T2=");
        lcd.print(sensorTemps[1], 1);
        lcd.print("C");
    } else {
        lcd.print("T2=---");
    }
}

// ======================================================
//  ВЕБ-СЕРВЕР
// ======================================================
void handleSetName() {
    if (server.hasArg("sensor") && server.hasArg("name")) {
        int sensorId = server.arg("sensor").toInt();
        String name = server.arg("name");
        if (sensorId >= 1 && sensorId <= MAX_SENSORS) {
            saveSensorName(sensorId - 1, name);
            server.send(200, "application/json", "{\"success\":true}");
            return;
        }
    }
    server.send(400, "application/json", "{\"success\":false}");
}

void handleAPI() {
    int x = webXPercent;
    int y = webYPercent;
    bool sw = webSW;
    int rawX = webRawX;
    int rawY = webRawY;
    
    String direction = "ЦЕНТР";
    if (x < 40) direction = "ВЛЕВО";
    else if (x > 60) direction = "ВПРАВО";
    else if (y < 40) direction = "ВВЕРХ";
    else if (y > 60) direction = "ВНИЗ";
    
    String json = "{";
    json += "\"xPercent\":" + String(x) + ",";
    json += "\"yPercent\":" + String(y) + ",";
    json += "\"swPressed\":" + String(sw ? "true" : "false") + ",";
    json += "\"direction\":\"" + direction + "\",";
    json += "\"menuItem\":\"" + String(menuItems[currentItem]) + "\",";
    json += "\"rawX\":" + String(rawX) + ",";
    json += "\"rawY\":" + String(rawY) + ",";
    json += "\"relays\":[" + String(relayStates[0] ? "true" : "false") + ",";
    json += String(relayStates[1] ? "true" : "false") + ",";
    json += String(relayStates[2] ? "true" : "false") + ",";
    json += String(relayStates[3] ? "true" : "false") + "],";
    json += "\"fanSpeed\":" + String(fanSpeed) + ",";
    json += "\"sensorNames\":[\"" + sensorNames[0] + "\",\"" + sensorNames[1] + "\"],";
    json += "\"sensorTemps\":[" + String(sensorTemps[0]) + "," + String(sensorTemps[1]) + "],";
    json += "\"sensorFound\":[" + String(sensorFound[0] ? "true" : "false") + "," + String(sensorFound[1] ? "true" : "false") + "],";
    json += "\"otaStatus\":\"" + String(otaRunning ? "OTA выполняется..." : "OTA: Готов") + "\",";
    json += "\"updateTime\":" + String(millis() % 1000);
    json += "}";
    server.send(200, "application/json", json);
}

void handleRoot() {
    String html = FPSTR(index_html);
    html.replace("REMOVED", WiFi.localIP().toString());
    server.send(200, "text/html", html);
}

// ======================================================
//  ИСПРАВЛЕННЫЙ OTA (Web)
// ======================================================
void handleOTAUpdateComplete() {
    server.sendHeader("Connection", "close");
    server.send(200, "application/json", "{\"success\":true, \"message\":\"Обновление успешно! Перезагрузка...\"}");
    delay(1000);
    ESP.restart();
}

void handleOTAUpdateUpload() {
    HTTPUpload& upload = server.upload();
    
    if (upload.status == UPLOAD_FILE_START) {
        otaRunning = true;
        Serial.printf("OTA: Начало загрузки %s\n", upload.filename.c_str());
        size_t freeSpace = ESP.getFreeSketchSpace();
        Serial.printf("Свободно места во Flash: %u байт\n", freeSpace);
        
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Serial.printf("Ошибка Update.begin: %d\n", Update.getError());
        }
    } 
    else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Serial.printf("Ошибка записи: %d\n", Update.getError());
        }
    } 
    else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
            Serial.printf("OTA успешно: %u байт записано\n", upload.totalSize);
        } else {
            Serial.printf("Ошибка завершения OTA: %d\n", Update.getError());
        }
        otaRunning = false;
    } 
    else if (upload.status == UPLOAD_FILE_ABORTED) {
        Update.end();
        Serial.println("OTA прервана");
        otaRunning = false;
    }
}

// ======================================================
//  ЗАДАЧА CORE 0 (Wi-Fi, Web, OTA)
// ======================================================
void taskCore0(void *pvParameters) {
    Serial.println("Core 0: Wi-Fi, WebServer, OTA запущен");
    
    // ⭐ КРИТИЧЕСКИ ВАЖНО: объявляем сервис arduino на порту 3232
    if (!MDNS.begin(hostname)) {
        Serial.println("❌ Ошибка запуска mDNS!");
    } else {
        Serial.printf("✅ mDNS запущен, устройство доступно как %s.local\n", hostname);
        MDNS.addService("arduino", "tcp", 3232);  // ← ЭТО РЕШАЕТ ПРОБЛЕМУ СЕТЕВОГО ПОРТА
        Serial.println("✅ mDNS: объявлен сервис arduino:3232 для Arduino IDE");
    }
    
    ArduinoOTA.setHostname(hostname);
    ArduinoOTA.setPassword("REMOVED");
    
    ArduinoOTA.onStart([]() {
        String type;
        if (ArduinoOTA.getCommand() == U_FLASH) type = "прошивка";
        else type = "файловая система";
        Serial.print("OTA старт: ");
        Serial.println(type);
        otaRunning = true;
    });
    
    ArduinoOTA.onEnd([]() {
        Serial.println("OTA завершено");
        otaRunning = false;
    });
    
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        int percent = (progress / (total / 100));
        Serial.printf("Прогресс OTA: %u%%\r", percent);
    });
    
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.print("Ошибка OTA[");
        Serial.print(error);
        Serial.print("]: ");
        otaRunning = false;
        if (error == OTA_AUTH_ERROR) Serial.println("Ошибка авторизации");
        else if (error == OTA_BEGIN_ERROR) Serial.println("Ошибка начала");
        else if (error == OTA_CONNECT_ERROR) Serial.println("Ошибка подключения");
        else if (error == OTA_RECEIVE_ERROR) Serial.println("Ошибка приёма");
        else if (error == OTA_END_ERROR) Serial.println("Ошибка завершения");
    });
    
    ArduinoOTA.begin();
    Serial.print("OTA готов, хостнейм: ");
    Serial.println(hostname);
    Serial.print("🌐 IP-адрес для Arduino IDE: ");
    Serial.println(WiFi.localIP());
    
    server.on("/", handleRoot);
    server.on("/api/joystick", handleAPI);
    server.on("/api/setname", handleSetName);
    server.on("/ota/update", HTTP_POST, handleOTAUpdateComplete, handleOTAUpdateUpload);
    server.begin();
    Serial.print("Веб-сервер запущен, IP: ");
    Serial.println(WiFi.localIP().toString());
    
    while (true) {
        ArduinoOTA.handle();
        server.handleClient();
        vTaskDelay(1 / portTICK_PERIOD_MS);  // ← Важно для FreeRTOS
    }
}

// ======================================================
//  ЗАДАЧА CORE 1 (LCD, Джойстик, Реле, ШИМ, Датчики)
// ======================================================
void taskCore1(void *pvParameters) {
    Serial.println("Core 1: LCD, Джойстик, Реле, ШИМ, 2xDS18B20 запущен");
    
    // ⭐ Явно задаём разрешение АЦП (12 бит = 0-4095)
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);  // Полный диапазон ~0-3.3V
    
    pinMode(LCD_BACKLIGHT, OUTPUT);
    digitalWrite(LCD_BACKLIGHT, HIGH);
    lcd.begin(16, 2);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Ventilation Ctrl");
    lcd.setCursor(0, 1);
    lcd.print("Dual Core Mode");
    delay(2000);
    
    pinMode(RELAY_PIN_1, OUTPUT);
    pinMode(RELAY_PIN_2, OUTPUT);
    pinMode(RELAY_PIN_3, OUTPUT);
    pinMode(RELAY_PIN_4, OUTPUT);
    digitalWrite(RELAY_PIN_1, HIGH);
    digitalWrite(RELAY_PIN_2, HIGH);
    digitalWrite(RELAY_PIN_3, HIGH);
    digitalWrite(RELAY_PIN_4, HIGH);
    
    fanPwmSetup();
    controlFan(0);
    
    sensors.begin();
    sensorCount = sensors.getDeviceCount();
    Serial.print("Найдено датчиков DS18B20: ");
    Serial.println(sensorCount);
    
    if (sensorCount > 0) {
        for (int i = 0; i < sensorCount && i < MAX_SENSORS; i++) {
            sensorFound[i] = true;
        }
    }
    
    loadSensorNames();
    
    // ⭐ КАЛИБРОВКА ДЖОЙСТИКА ПЕРЕД НАЧАЛОМ РАБОТЫ
    calibrateJoystick();
    
    joystickButton.begin();
    joystickButton.setCallback(onButtonCallback);
    
    Serial.println("Core 1: Все устройства инициализированы");
    showMenu();
    
    unsigned long lastRead = 0;
    const int READ_INTERVAL = 30;
    
    while (true) {
        if (millis() - lastRead > READ_INTERVAL) {
            lastRead = millis();
            processJoystick();
        }
        
        if (millis() - lastTempRead > TEMP_INTERVAL) {
            lastTempRead = millis();
            readTemperatures();
            showMenu();
        }
        
        joystickButton.update();
        vTaskDelay(5 / portTICK_PERIOD_MS);  // ← Стабильнее чем delay(1)
    }
}

// ======================================================
//  SETUP
// ======================================================
void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n========================================");
    Serial.println("  УПРАВЛЕНИЕ ВЕНТИЛЯЦИЕЙ (DUAL CORE)");
    Serial.println("  v2.0 — Стабильный джойстик + OTA fix");
    Serial.println("========================================");
    
    WiFi.mode(WIFI_STA);
    WiFi.setTxPower(WIFI_POWER_19_5dBm);  // Максимальная мощность для стабильности
    WiFi.begin(ssid, password);
    Serial.print("Подключение к ");
    Serial.print(ssid);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n✅ Подключено!");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP().toString());
    } else {
        Serial.println("\n❌ Ошибка Wi-Fi!");
    }
    
    xTaskCreatePinnedToCore(
        taskCore0,
        "Core0_Task",
        16000,
        NULL,
        1,
        &taskCore0Handle,
        0
    );
    
    xTaskCreatePinnedToCore(
        taskCore1,
        "Core1_Task",
        15000,
        NULL,
        2,
        &taskCore1Handle,
        1
    );
    
    Serial.println("Задачи созданы на Core 0 и Core 1");
    Serial.println("========================================\n");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}