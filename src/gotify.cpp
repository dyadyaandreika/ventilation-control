#include "gotify.h"
#include "settings.h"
#include "logger.h"
#include "timesync.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <stdarg.h>

struct GotifyCfg {
  bool enabled;
  char server[64];
  uint16_t port;
  char token[64];
  bool types[NOTIFY_TYPES_COUNT];
};

struct Msg {
  char title[48];
  char body[160];
  uint8_t priority;
};

static GotifyCfg gc;
static Msg queue[8];
static volatile uint8_t qHead = 0;
static volatile uint8_t qTail = 0;
static portMUX_TYPE qMux = portMUX_INITIALIZER_UNLOCKED;
static unsigned long lastSend = 0;
static unsigned long lastCfgCheck = 0;

static void loadCfg(GotifyCfg& d) {
  memset(&d, 0, sizeof(d));   // обнуляем padding: memcmp иначе ловит мусор стека
  settingsLock();
  d.enabled = cfg.gotify_enabled;
  strlcpy(d.server, cfg.gotify_server, sizeof(d.server));
  d.port = cfg.gotify_port;
  strlcpy(d.token, cfg.gotify_token, sizeof(d.token));
  d.types[NOTIFY_ALARMS] = cfg.notify_alarms;
  d.types[NOTIFY_MODE] = cfg.notify_mode;
  d.types[NOTIFY_HEAT] = cfg.notify_heat;
  d.types[NOTIFY_DAMPER] = cfg.notify_damper;
  d.types[NOTIFY_BOOT] = cfg.notify_boot;
  d.types[NOTIFY_NET] = cfg.notify_net;
  d.types[NOTIFY_PURGE] = cfg.notify_purge;
  d.types[NOTIFY_UPDATE] = cfg.notify_update;
  settingsUnlock();
}

void gotifyInit() {
  loadCfg(gc);
  LOGI("Gotify: %s%s", gc.enabled ? "включён" : "выключен",
       gc.server[0] ? "" : " (сервер не задан)");
}

void gotifyNotify(uint8_t type, uint8_t priority, const char* title, const char* fmt, ...) {
  if (!gc.enabled || type >= NOTIFY_TYPES_COUNT || !gc.types[type]) return;
  Msg m;
  m.priority = priority;
  strlcpy(m.title, title, sizeof(m.title));
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(m.body, sizeof(m.body), fmt, ap);
  va_end(ap);

  portENTER_CRITICAL(&qMux);
  uint8_t next = (qHead + 1) % 8;
  if (next != qTail) {          // очередь полна — самое старое не трогаем, новое теряем
    queue[qHead] = m;
    qHead = next;
  }
  portEXIT_CRITICAL(&qMux);
}

// экранирование для JSON: кавычки, обратный слэш и управляющие символы
static void jsonSanitize(char* s) {
  for (; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\' || c < 0x20) *s = ' ';
  }
}

static int postMessage(const GotifyCfg& c, const char* title, const char* body, uint8_t priority) {
  // заголовок: устройство — событие; текст: время | IP | событие
  char t[96], b[224];
  snprintf(t, sizeof(t), "Вентиляция — %s", title);
  snprintf(b, sizeof(b), "%s | IP %s | %s",
           timeSynced() ? timeString().c_str() : "время не синхронизировано",
           WiFi.localIP().toString().c_str(), body);
  jsonSanitize(t);
  jsonSanitize(b);
  char json[448];
  snprintf(json, sizeof(json), "{\"title\":\"%s\",\"message\":\"%s\",\"priority\":%u}", t, b, priority);

  // сервер может быть введён с http(s)://, путём или портом — берём только хост
  char host[64];
  strlcpy(host, c.server, sizeof(host));
  char* h = host;
  if (strncmp(h, "http://", 7) == 0) h += 7;
  else if (strncmp(h, "https://", 8) == 0) h += 8;
  char* cut = strpbrk(h, "/:");
  if (cut) *cut = '\0';

  char url[192];
  snprintf(url, sizeof(url), "http://%s:%u/message?token=%s", h, c.port, c.token);

  HTTPClient http;
  http.setConnectTimeout(1500);
  http.setTimeout(2500);
  if (!http.begin(url)) return -3;
  http.addHeader("Content-Type", "application/json");
  int code = http.POST((uint8_t*)json, strlen(json));
  http.end();
  return code;
}

int gotifySendTest() {
  GotifyCfg c;
  loadCfg(c);
  // коды -100..-102: HTTPClient сам возвращает отрицательные коды ошибок соединения
  if (!c.server[0] || !c.token[0]) return -100;
  if (WiFi.status() != WL_CONNECTED) return -101;
  int code = postMessage(c, "Тестовое сообщение", "Проверка доставки уведомлений", 5);
  if (code == -3) code = -102;
  if (code == 200) LOGI("Gotify: тестовое сообщение доставлено");
  else LOGW("Gotify: тестовое сообщение, код %d", code);
  return code;
}

void gotifyTick() {
  if (millis() - lastCfgCheck > 5000) {
    lastCfgCheck = millis();
    GotifyCfg now;
    loadCfg(now);
    if (memcmp(&now, &gc, sizeof(gc)) != 0) gc = now;
  }

  if (!gc.enabled || !gc.server[0] || !gc.token[0]) return;
  if (WiFi.status() != WL_CONNECTED) return;
  if (millis() - lastSend < 1000) return;

  Msg m;
  bool have = false;
  portENTER_CRITICAL(&qMux);
  if (qTail != qHead) {
    m = queue[qTail];
    qTail = (qTail + 1) % 8;
    have = true;
  }
  portEXIT_CRITICAL(&qMux);
  if (!have) return;
  lastSend = millis();

  int code = postMessage(gc, m.title, m.body, m.priority);
  if (code == -3) LOGW("Gotify: неверный URL");
  else if (code != 200) LOGW("Gotify: HTTP %d", code);
}