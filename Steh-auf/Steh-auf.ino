// Steh auf: ESP32-S3 Bluetooth bridge for a Linak DPG desk controller.
// Web UI (up/down, go to a height in cm, two stored positions) and secret
// webhooks for Stream Deck. Webhook moves are announced by the RGB LED first.
//
// Board: ESP32-S3 N16R8 DevKit, RGB LED on GPIO48, passive piezo buzzer on GPIO4.
// FQBN:  esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB

#include <WiFi.h>
#include <WiFiManager.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLESecurity.h>
#include "host/ble_store.h"  // NimBLE (core 3.x on ESP32-S3)
#include <ESPAsyncWebServer.h>
#include "secrets.h"
#include "web.h"

#define FW_VERSION "1.5"
#define HOSTNAME   "steh-auf"
#define LED_PIN    48
#define BOOT_PIN   0
#define BUZZER_PIN 4      // passive piezo buzzer (other leg to GND)

// ---------- Linak DPG GATT ----------
static BLEUUID SVC_CONTROL("99fa0001-338a-1024-8a49-009c0215f78a");
static BLEUUID CHR_CONTROL("99fa0002-338a-1024-8a49-009c0215f78a");
static BLEUUID SVC_DPG("99fa0010-338a-1024-8a49-009c0215f78a");
static BLEUUID CHR_DPG("99fa0011-338a-1024-8a49-009c0215f78a");
static BLEUUID SVC_OUTPUT("99fa0020-338a-1024-8a49-009c0215f78a");
static BLEUUID CHR_HEIGHT("99fa0021-338a-1024-8a49-009c0215f78a");
static BLEUUID SVC_INPUT("99fa0030-338a-1024-8a49-009c0215f78a");
static BLEUUID CHR_TARGET("99fa0031-338a-1024-8a49-009c0215f78a");

static const uint8_t CMD_WAKE[] = {0xFE, 0x00};
static const uint8_t CMD_STOP[] = {0xFF, 0x00};
static const uint8_t DPG_GET_OFFSET[] = {0x7F, 0x81, 0x00};
static const uint8_t DPG_GET_USERID[] = {0x7F, 0x86, 0x00};
// The desk ignores move commands until a client has set a user ID (7F 86 80 01 + 16 bytes),
// as the Desk Control app does. We reuse the ID already stored in the desk.
volatile bool userIdReady = false;
uint8_t userId[16];

// ---------- settings (NVS) ----------
Preferences prefs;
String deskAddr;          // stored desk address, "" = not paired
String deskName;
String hookSecret;
int pos1 = 0, pos2 = 0;   // stored positions in mm (0 = unset)
int offsetMm10 = 0;       // height of the lowest position, in 0.1 mm
bool offsetManual = false;
int beepHz = 3500;         // buzzer tone, loudest near the piezo resonance
bool beepOn = true;        // buzzer during the warning phase
volatile uint32_t testBeepUntil = 0;
volatile int testHz = 0;    // != 0: test tone overrides beepHz
int warnMs = 3000;        // warning time before a webhook move

// ---------- desk state (written from BLE task, read everywhere) ----------
volatile bool bleConnected = false;
volatile uint16_t rawHeight = 0;   // 0.1 mm above the lowest position
volatile int16_t rawSpeed = 0;
volatile bool haveHeight = false;
volatile uint32_t lastNotifyMs = 0;
volatile int dpgOffset = -1;       // offset reported by the desk, -1 = unknown
BLEClient *client = nullptr;
BLERemoteCharacteristic *chControl = nullptr, *chTarget = nullptr, *chHeight = nullptr, *chDpg = nullptr;

// ---------- motion state machine (only touched in loop) ----------
enum State { IDLE, WARN, MOVING, JOG, ARRIVED, ERROR_STATE };
const char *stateName[] = {"idle", "warn", "moving", "jog", "arrived", "error"};
volatile State state = IDLE;
uint32_t stateSince = 0;
uint16_t targetRaw = 0;
uint32_t lastTargetWrite = 0;
uint32_t stallSince = 0;
String lastMsg = "";

// Requests from the async web server task, picked up in loop().
enum ReqType { REQ_NONE, REQ_GOTO, REQ_GOTO_WARN, REQ_JOG_UP, REQ_JOG_DOWN, REQ_STOP };
volatile ReqType req = REQ_NONE;
volatile int reqMm = 0;
volatile uint32_t jogKeepalive = 0;

// Pairing
enum PairState { PAIR_IDLE, PAIR_SCANNING, PAIR_SCANNED, PAIR_CONNECTING, PAIR_OK, PAIR_FAIL };
volatile PairState pairState = PAIR_IDLE;
String scanJson = "[]";
String pairAddr;
volatile bool reqScan = false, reqPair = false, reqForget = false, reqReboot = false;
uint32_t pairStarted = 0;

AsyncWebServer server(80);

// Small in-RAM log, readable at /api/log (diagnostics).
String logBuf;
SemaphoreHandle_t logMux;
void logf(const char *fmt, ...) {
  char b[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof(b), fmt, ap);
  va_end(ap);
  Serial.println(b);
  if (!logMux) return;
  xSemaphoreTake(logMux, portMAX_DELAY);
  logBuf += String(millis() / 1000.0, 1) + " " + b + "\n";
  if (logBuf.length() > 6000) logBuf.remove(0, logBuf.length() - 4000);
  xSemaphoreGive(logMux);
}

// Raw diagnostic write: /api/raw?ch=control|target|dpg&hex=7f8600&resp=1
volatile bool reqRaw = false;
String rawCh, rawHex;
bool rawResp = false;
uint32_t nextConnectTry = 0;
uint32_t connectFails = 0;

// =====================================================================
// Height conversion
// =====================================================================
// "112,0" (German decimal comma) from millimetres.
String cmStr(int mm) {
  String s = String(mm / 10.0, 1);
  s.replace('.', ',');
  return s;
}

int effOffset() { return offsetManual || dpgOffset < 0 ? offsetMm10 : dpgOffset; }
int heightMm() { return (rawHeight + effOffset()) / 10; }
uint16_t mmToRaw(int mm) {
  long r = (long)mm * 10 - effOffset();
  if (r < 0) r = 0;
  if (r > 0x7FFE) r = 0x7FFE;
  return (uint16_t)r;
}

// =====================================================================
// LED (own task, so blocking BLE calls never freeze it)
// =====================================================================
void led(uint8_t r, uint8_t g, uint8_t b) { rgbLedWrite(LED_PIN, r, g, b); }

// ---------- Buzzer: driven from ledTask, so beeps stay in sync with the LED ----------
int buzzerHz = 0;
void buzzer(bool on) {
  int hz = on ? (testHz ? testHz : beepHz) : 0;
  if (hz == buzzerHz) return;
  buzzerHz = hz;
  ledcWriteTone(BUZZER_PIN, hz);
}

// Called on every state change (hook for further sounds).
void signalEvent(State s) { (void)s; }

void ledTask(void *) {
  for (;;) {
    uint32_t t = millis();
    State s = state;
    if (pairState == PAIR_SCANNING || pairState == PAIR_CONNECTING) {
      led(0, 0, (t / 150) % 2 ? 60 : 0);                         // fast blue blink
    } else if (s == WARN) {
      bool on = (t / 125) % 2;
      led(on ? 120 : 0, 0, 0);                                   // red blink 4 Hz
    } else if (s == MOVING || s == JOG) {
      led(110, 35, 0);                                           // orange
    } else if (s == ARRIVED) {
      led(0, 90, 0);                                             // green
    } else if (s == ERROR_STATE) {
      led((t / 500) % 2 ? 90 : 0, 0, (t / 500) % 2 ? 40 : 0);    // slow magenta blink
    } else if (!bleConnected) {
      uint8_t v = (t / 1000) % 2 ? 12 : 0;                       // slow dim blue: no desk
      led(0, 0, v);
    } else {
      led(0, 4, 0);                                              // dim green: ready
    }
    bool warnBeep = beepOn && s == WARN && ((t - stateSince) / 125) % 2 == 0;  // beep 4 Hz
    buzzer(warnBeep || (int32_t)(testBeepUntil - t) > 0);
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}

void setState(State s, const String &msg = "") {
  if (s != state) {
    state = s;
    stateSince = millis();
    signalEvent(s);
  }
  if (msg.length()) {
    lastMsg = msg;
    logf("[state] %s: %s", stateName[s], msg.c_str());
  }
}

// =====================================================================
// BLE
// =====================================================================
static void onHeightNotify(BLERemoteCharacteristic *, uint8_t *d, size_t len, bool) {
  if (len < 4) return;
  rawHeight = d[0] | (d[1] << 8);
  rawSpeed = (int16_t)(d[2] | (d[3] << 8));
  haveHeight = true;
  lastNotifyMs = millis();
}

static void onDpgNotify(BLERemoteCharacteristic *, uint8_t *d, size_t len, bool) {
  char h[80] = "";
  for (size_t i = 0; i < len && i < 25; i++) sprintf(h + strlen(h), "%02x ", d[i]);
  logf("[dpg] < %s", h);
  // Reply to 7F 86 00 (get user ID): 01 11 <flag> <16 bytes>
  if (len >= 19 && d[0] == 0x01 && d[1] == 0x11) {
    memcpy(userId, d + 3, 16);
    userIdReady = true;
    return;
  }
  // Reply to 7F 81 00 (get offset): 01 <len> <valid> <lo> <hi>
  if (len >= 5 && d[0] == 0x01 && d[2] == 0x01) {
    dpgOffset = d[3] | (d[4] << 8);
    Serial.printf("[dpg] offset %d (0.1 mm)\n", dpgOffset);
  }
}

class ClientCB : public BLEClientCallbacks {
  void onConnect(BLEClient *) override {}
  void onDisconnect(BLEClient *) override {
    bleConnected = false;
    chControl = chTarget = chHeight = chDpg = nullptr;
    Serial.println("[ble] disconnected");
  }
};

bool writeChr(BLERemoteCharacteristic *c, const uint8_t *data, size_t len, bool resp = false) {
  if (!c || !bleConnected) return false;
  bool ok = c->writeValue((uint8_t *)data, len, resp);
  if (!ok) logf("[ble] write to %s failed", c->getUUID().toString().c_str());
  return ok;
}

void doRawWrite() {
  uint8_t buf[32];
  size_t n = 0;
  for (size_t i = 0; i + 1 < rawHex.length() && n < sizeof(buf); i += 2) buf[n++] = strtol(rawHex.substring(i, i + 2).c_str(), nullptr, 16);
  BLERemoteCharacteristic *c = rawCh == "control" ? chControl : rawCh == "target" ? chTarget : rawCh == "dpg" ? chDpg : nullptr;
  bool ok = writeChr(c, buf, n, rawResp);
  logf("[raw] %s > %s resp=%d ok=%d", rawCh.c_str(), rawHex.c_str(), rawResp, ok);
}

void deskLogin() {
  userIdReady = false;
  writeChr(chDpg, DPG_GET_USERID, sizeof(DPG_GET_USERID), true);
  for (int i = 0; i < 40 && !userIdReady; i++) delay(25);
  bool empty = true;
  for (int i = 0; i < 16; i++) if (userIdReady && userId[i]) empty = false;
  if (empty) {  // no ID in the desk: use our own, stable one
    if (prefs.getBytes("uid", userId, 16) != 16) {
      esp_fill_random(userId, 16);
      prefs.putBytes("uid", userId, 16);
    }
  }
  uint8_t cmd[20] = {0x7F, 0x86, 0x80, 0x01};
  memcpy(cmd + 4, userId, 16);
  bool ok = writeChr(chDpg, cmd, sizeof(cmd), true);
  logf("[ble] desk login %s (%s ID)", ok ? "ok" : "failed", empty ? "own" : "existing");
}

bool bleConnect(const String &addr, uint32_t timeoutMs) {
  if (!client) {
    client = BLEDevice::createClient();
    client->setClientCallbacks(new ClientCB());
  }
  Serial.printf("[ble] connecting %s\n", addr.c_str());
  if (!client->connect(BLEAddress(addr.c_str()), BLE_ADDR_RANDOM, timeoutMs)) return false;

  BLERemoteService *sc = client->getService(SVC_CONTROL);
  BLERemoteService *so = client->getService(SVC_OUTPUT);
  BLERemoteService *si = client->getService(SVC_INPUT);
  BLERemoteService *sd = client->getService(SVC_DPG);
  if (!sc || !so || !si) {
    Serial.println("[ble] not a Linak desk (services missing)");
    client->disconnect();
    return false;
  }
  chControl = sc->getCharacteristic(CHR_CONTROL);
  chHeight = so->getCharacteristic(CHR_HEIGHT);
  chTarget = si->getCharacteristic(CHR_TARGET);
  chDpg = sd ? sd->getCharacteristic(CHR_DPG) : nullptr;
  if (!chControl || !chHeight || !chTarget) {
    Serial.println("[ble] characteristics missing");
    client->disconnect();
    return false;
  }
  bleConnected = true;
  chHeight->registerForNotify(onHeightNotify);
  String v = chHeight->readValue();
  if (v.length() >= 4) onHeightNotify(nullptr, (uint8_t *)v.c_str(), v.length(), false);
  if (chDpg && chDpg->canNotify()) {
    chDpg->registerForNotify(onDpgNotify);
    writeChr(chDpg, DPG_GET_OFFSET, sizeof(DPG_GET_OFFSET), true);
    deskLogin();
  }
  logf("[ble] connected, raw height %u, MTU %d", rawHeight, client->getMTU());
  return true;
}

void forgetDesk() {
  if (client && bleConnected) client->disconnect();
  ble_store_clear();  // drop the bond keys (the desk is the only bonded device)
  deskAddr = "";
  deskName = "";
  prefs.putString("addr", "");
  prefs.putString("name", "");
  dpgOffset = -1;
}

// Scan for nearby named BLE devices (for the pairing page).
void doScan() {
  BLEScan *scan = BLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);
  scan->clearResults();
  BLEScanResults *res = scan->start(6, false);
  String j = "[";
  int n = 0;
  for (int i = 0; res && i < res->getCount(); i++) {
    BLEAdvertisedDevice d = res->getDevice(i);
    if (!d.haveName() || d.getName().length() == 0) continue;
    String name = d.getName();
    name.replace("\"", "'");
    bool likely = d.isAdvertisingService(SVC_CONTROL) || name.indexOf("Desk") >= 0 || name.indexOf("desk") >= 0;
    if (n++) j += ",";
    j += "{\"addr\":\"" + String(d.getAddress().toString().c_str()) + "\",\"name\":\"" + name +
         "\",\"rssi\":" + d.getRSSI() + ",\"likely\":" + (likely ? "true" : "false") + "}";
  }
  j += "]";
  scan->clearResults();
  scanJson = j;
}

// =====================================================================
// Motion
// =====================================================================
void stopDesk(const String &why) {
  writeChr(chControl, CMD_STOP, sizeof(CMD_STOP));
  if (state == WARN || state == MOVING || state == JOG) setState(IDLE, why);
}

void startMove(int mm) {
  targetRaw = mmToRaw(mm);
  writeChr(chControl, CMD_WAKE, sizeof(CMD_WAKE));
  writeChr(chControl, CMD_STOP, sizeof(CMD_STOP));
  lastTargetWrite = 0;
  stallSince = 0;
  setState(MOVING, "fahre auf " + cmStr(mm) + " cm");
}

int pendingMm = 0;

void handleRequests() {
  ReqType r = req;
  if (r == REQ_NONE) return;
  req = REQ_NONE;
  if (r == REQ_STOP) { stopDesk("gestoppt"); return; }
  if (!bleConnected) { setState(ERROR_STATE, "Tisch nicht verbunden"); return; }
  switch (r) {
    case REQ_GOTO: startMove(reqMm); break;
    case REQ_GOTO_WARN:
      pendingMm = reqMm;
      setState(WARN, "Achtung, Tisch fährt gleich auf " + cmStr(pendingMm) + " cm");
      break;
    case REQ_JOG_UP:
    case REQ_JOG_DOWN:
      targetRaw = r == REQ_JOG_UP ? 0x7FFE : 0;
      if (state != JOG) {
        writeChr(chControl, CMD_WAKE, sizeof(CMD_WAKE));
        lastTargetWrite = 0;
      }
      setState(JOG, r == REQ_JOG_UP ? "hoch" : "runter");
      break;
    default: break;
  }
}

void motionLoop() {
  uint32_t now = millis();
  if (!bleConnected && (state == MOVING || state == JOG || state == WARN)) {
    setState(ERROR_STATE, "Verbindung zum Tisch verloren");
    return;
  }
  switch (state) {
    case WARN:
      if (now - stateSince >= (uint32_t)warnMs) startMove(pendingMm);
      break;

    case JOG:
      if (now - jogKeepalive > 600) { stopDesk("losgelassen"); break; }
      if (now - lastTargetWrite >= 200) {
        writeChr(chTarget, (uint8_t *)&targetRaw, 2);
        lastTargetWrite = now;
      }
      break;

    case MOVING: {
      if (now - lastTargetWrite >= 200) {
        writeChr(chTarget, (uint8_t *)&targetRaw, 2);
        lastTargetWrite = now;
      }
      int diff = (int)rawHeight - (int)targetRaw;
      bool still = rawSpeed == 0;
      if (abs(diff) <= 30 && still && now - stateSince > 800) {   // within 3 mm and stopped
        writeChr(chControl, CMD_STOP, sizeof(CMD_STOP));
        setState(ARRIVED, "angekommen: " + cmStr(heightMm()) + " cm");
        break;
      }
      // The desk stops by itself on an obstacle. Never push again: abort.
      if (still && now - stateSince > 1500) {
        if (!stallSince) stallSince = now;
        if (now - stallSince > 1200) {
          writeChr(chControl, CMD_STOP, sizeof(CMD_STOP));
          setState(ERROR_STATE, "Tisch hat angehalten (Hindernis oder Endlage) bei " + cmStr(heightMm()) + " cm");
        }
      } else {
        stallSince = 0;
      }
      if (now - stateSince > 60000) {
        writeChr(chControl, CMD_STOP, sizeof(CMD_STOP));
        setState(ERROR_STATE, "Zeitüberschreitung");
      }
      break;
    }

    case ARRIVED:
      if (now - stateSince > 2500) setState(IDLE);
      break;

    case ERROR_STATE:
      if (now - stateSince > 8000) setState(IDLE);
      break;

    default: break;
  }
}

// =====================================================================
// Web
// =====================================================================
String jsonEsc(String s) {
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  return s;
}

String statusJson() {
  String j = "{";
  j += "\"connected\":" + String(bleConnected ? "true" : "false");
  j += ",\"paired\":" + String(deskAddr.length() ? "true" : "false");
  j += ",\"desk\":\"" + jsonEsc(deskName) + "\",\"addr\":\"" + deskAddr + "\"";
  j += ",\"height\":" + String(haveHeight ? heightMm() : 0);
  j += ",\"raw\":" + String(rawHeight) + ",\"speed\":" + String(rawSpeed);
  j += ",\"state\":\"" + String(stateName[state]) + "\",\"msg\":\"" + jsonEsc(lastMsg) + "\"";
  j += ",\"pos1\":" + String(pos1) + ",\"pos2\":" + String(pos2);
  j += ",\"offset\":" + String(effOffset()) + ",\"dpgOffset\":" + String(dpgOffset);
  j += ",\"offsetManual\":" + String(offsetManual ? "true" : "false");
  j += ",\"minMm\":" + String(effOffset() / 10);
  j += ",\"warnMs\":" + String(warnMs);
  j += ",\"beep\":" + String(beepOn ? "true" : "false") + ",\"beepHz\":" + String(beepHz);
  j += ",\"secret\":\"" + hookSecret + "\"";
  j += ",\"pair\":" + String((int)pairState) + ",\"pairAddr\":\"" + pairAddr + "\"";
  j += ",\"ip\":\"" + WiFi.localIP().toString() + "\",\"rssi\":" + String(WiFi.RSSI());
  j += ",\"version\":\"" FW_VERSION "\",\"uptime\":" + String(millis() / 1000);
  j += "}";
  return j;
}

int argInt(AsyncWebServerRequest *r, const char *n, int def) {
  return r->hasParam(n) ? r->getParam(n)->value().toInt() : (r->hasParam(n, true) ? r->getParam(n, true)->value().toInt() : def);
}
String argStr(AsyncWebServerRequest *r, const char *n) {
  if (r->hasParam(n)) return r->getParam(n)->value();
  if (r->hasParam(n, true)) return r->getParam(n, true)->value();
  return "";
}

void sendOk(AsyncWebServerRequest *r, const String &msg = "ok") {
  r->send(200, "application/json", "{\"ok\":true,\"msg\":\"" + jsonEsc(msg) + "\"}");
}
void sendErr(AsyncWebServerRequest *r, int code, const String &msg) {
  r->send(code, "application/json", "{\"ok\":false,\"msg\":\"" + jsonEsc(msg) + "\"}");
}

String newSecret() {
  const char *cs = "abcdefghijkmnopqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  String s;
  for (int i = 0; i < 20; i++) s += cs[esp_random() % 57];
  return s;
}

// Webhook: second call while a move is pending or running stops the desk.
void hookGoto(AsyncWebServerRequest *r, int mm, const char *label) {
  if (state == WARN || state == MOVING || state == JOG) {
    req = REQ_STOP;
    sendOk(r, "gestoppt");
    return;
  }
  if (mm <= 0) { sendErr(r, 409, String(label) + " ist nicht gespeichert"); return; }
  if (!bleConnected) { sendErr(r, 503, "Tisch nicht verbunden"); return; }
  reqMm = mm;
  req = REQ_GOTO_WARN;
  sendOk(r, String(label) + ": " + cmStr(mm) + " cm");
}

void setupWeb() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r) { r->send(200, "text/html; charset=utf-8", INDEX_HTML); });
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *r) { r->send(200, "application/json", statusJson()); });

  server.on("/api/jog", HTTP_ANY, [](AsyncWebServerRequest *r) {
    String d = argStr(r, "dir");
    if (!bleConnected) { sendErr(r, 503, "Tisch nicht verbunden"); return; }
    jogKeepalive = millis();
    req = d == "up" ? REQ_JOG_UP : REQ_JOG_DOWN;
    sendOk(r);
  });
  server.on("/api/stop", HTTP_ANY, [](AsyncWebServerRequest *r) { req = REQ_STOP; sendOk(r, "gestoppt"); });
  server.on("/api/goto", HTTP_ANY, [](AsyncWebServerRequest *r) {
    int mm = (int)(argStr(r, "cm").toFloat() * 10 + 0.5);
    if (r->hasParam("pos")) mm = argInt(r, "pos", 1) == 2 ? pos2 : pos1;
    if (mm < 300 || mm > 1600) { sendErr(r, 400, "Höhe ungültig"); return; }
    if (!bleConnected) { sendErr(r, 503, "Tisch nicht verbunden"); return; }
    reqMm = mm;
    req = REQ_GOTO;
    sendOk(r);
  });
  server.on("/api/save", HTTP_ANY, [](AsyncWebServerRequest *r) {
    int slot = argInt(r, "pos", 0);
    String cm = argStr(r, "cm");
    int mm = cm.length() ? (int)(cm.toFloat() * 10 + 0.5) : heightMm();
    if (slot != 1 && slot != 2) { sendErr(r, 400, "pos=1 oder 2"); return; }
    if (mm < 300 || mm > 1600) { sendErr(r, 400, "Höhe ungültig"); return; }
    if (slot == 1) { pos1 = mm; prefs.putInt("pos1", mm); }
    else { pos2 = mm; prefs.putInt("pos2", mm); }
    sendOk(r, "Position " + String(slot) + " = " + cmStr(mm) + " cm");
  });
  server.on("/api/beep", HTTP_ANY, [](AsyncWebServerRequest *r) {
    int hz = argInt(r, "hz", 0);
    testHz = hz ? constrain(hz, 200, 8000) : 0;
    testBeepUntil = millis() + constrain(argInt(r, "ms", 400), 50, 3000);
    sendOk(r, "Piep");
  });
  server.on("/api/settings", HTTP_ANY, [](AsyncWebServerRequest *r) {
    if (r->hasParam("warn") || r->hasParam("warn", true)) {
      warnMs = constrain(argInt(r, "warn", 3000), 0, 15000);
      prefs.putInt("warn", warnMs);
    }
    if (argInt(r, "beephz", 0)) { beepHz = constrain(argInt(r, "beephz", 3500), 200, 8000); prefs.putInt("beepHz", beepHz); }
    String bp = argStr(r, "beep");
    if (bp.length()) { beepOn = bp == "1"; prefs.putBool("beep", beepOn); }
    // Calibration: the panel currently shows <cal> cm.
    String cal = argStr(r, "cal");
    if (cal.length()) {
      if (!haveHeight) { sendErr(r, 409, "keine Höhe vom Tisch"); return; }
      offsetMm10 = (int)(cal.toFloat() * 100 + 0.5) - rawHeight;
      offsetManual = true;
      prefs.putInt("offset", offsetMm10);
      prefs.putBool("offMan", true);
    }
    if (argStr(r, "calreset") == "1") {
      offsetManual = false;
      prefs.putBool("offMan", false);
    }
    if (argStr(r, "newsecret") == "1") {
      hookSecret = newSecret();
      prefs.putString("secret", hookSecret);
    }
    sendOk(r);
  });

  // Pairing
  server.on("/api/scan", HTTP_ANY, [](AsyncWebServerRequest *r) {
    if (pairState == PAIR_SCANNING || pairState == PAIR_CONNECTING) { sendErr(r, 409, "läuft schon"); return; }
    reqScan = true;
    sendOk(r);
  });
  server.on("/api/scanresult", HTTP_GET, [](AsyncWebServerRequest *r) { r->send(200, "application/json", scanJson); });
  server.on("/api/pair", HTTP_ANY, [](AsyncWebServerRequest *r) {
    String a = argStr(r, "addr");
    if (a.length() != 17) { sendErr(r, 400, "Adresse fehlt"); return; }
    if (pairState == PAIR_SCANNING || pairState == PAIR_CONNECTING) { sendErr(r, 409, "läuft schon"); return; }
    pairAddr = a;
    deskName = argStr(r, "name");
    reqPair = true;
    sendOk(r);
  });
  server.on("/api/raw", HTTP_ANY, [](AsyncWebServerRequest *r) {
    rawCh = argStr(r, "ch");
    rawHex = argStr(r, "hex");
    rawResp = argStr(r, "resp") == "1";
    reqRaw = true;
    sendOk(r);
  });
  server.on("/api/log", HTTP_GET, [](AsyncWebServerRequest *r) {
    xSemaphoreTake(logMux, portMAX_DELAY);
    String l = logBuf;
    xSemaphoreGive(logMux);
    r->send(200, "text/plain; charset=utf-8", l);
  });
  server.on("/api/forget", HTTP_ANY, [](AsyncWebServerRequest *r) { reqForget = true; sendOk(r); });
  server.on("/api/reboot", HTTP_POST, [](AsyncWebServerRequest *r) { reqReboot = true; sendOk(r); });

  // Webhooks: /hook/<secret>/pos1 | pos2 | stop | status
  server.onNotFound([](AsyncWebServerRequest *r) {
    String u = r->url();
    if (u.startsWith("/hook/")) {
      String rest = u.substring(6);
      int sl = rest.indexOf('/');
      String sec = sl < 0 ? rest : rest.substring(0, sl);
      String act = sl < 0 ? "" : rest.substring(sl + 1);
      if (sec != hookSecret) { sendErr(r, 403, "falscher Schlüssel"); return; }
      if (act == "pos1") return hookGoto(r, pos1, "Position 1");
      if (act == "pos2") return hookGoto(r, pos2, "Position 2");
      if (act == "stop") { req = REQ_STOP; sendOk(r, "gestoppt"); return; }
      if (act == "status") { r->send(200, "application/json", statusJson()); return; }
      sendErr(r, 404, "unbekannte Aktion");
      return;
    }
    r->send(404, "text/plain", "not found");
  });
  server.begin();
}

// =====================================================================
// Setup / loop
// =====================================================================
void setup() {
  Serial.begin(115200);
  delay(300);
  logMux = xSemaphoreCreateMutex();
  Serial.println("\n=== Steh auf " FW_VERSION " ===");
  pinMode(BOOT_PIN, INPUT_PULLUP);
  led(0, 0, 30);
  ledcAttach(BUZZER_PIN, 2700, 10);
  ledcWriteTone(BUZZER_PIN, 0);
  xTaskCreatePinnedToCore(ledTask, "led", 2048, nullptr, 1, nullptr, 1);

  prefs.begin("stehauf", false);
  deskAddr = prefs.getString("addr", "");
  deskName = prefs.getString("name", "");
  pos1 = prefs.getInt("pos1", 0);
  pos2 = prefs.getInt("pos2", 0);
  offsetMm10 = prefs.getInt("offset", 6200);
  offsetManual = prefs.getBool("offMan", false);
  warnMs = prefs.getInt("warn", 3000);
  beepOn = prefs.getBool("beep", true);
  beepHz = prefs.getInt("beepHz", 3500);
  hookSecret = prefs.getString("secret", "");
  if (hookSecret.length() < 8) { hookSecret = newSecret(); prefs.putString("secret", hookSecret); }

  // WLAN: captive portal "Steh-auf-Setup" on first start.
  // Hold BOOT during power-up to forget the WLAN.
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFiManager wm;
  if (digitalRead(BOOT_PIN) == LOW) { Serial.println("BOOT held: resetting WLAN"); wm.resetSettings(); }
  wm.setConfigPortalTimeout(300);
  wm.setTitle("Steh auf");
  if (!wm.autoConnect("Steh-auf-Setup")) { Serial.println("No WLAN, restarting"); ESP.restart(); }
  WiFi.setSleep(true);  // needed for WLAN + BLE coexistence
  Serial.println("WLAN ok: " + WiFi.localIP().toString());

  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() { if (client && bleConnected) { writeChr(chControl, CMD_STOP, sizeof(CMD_STOP)); } });
  ArduinoOTA.begin();

  BLEDevice::init("Steh-auf");
  BLESecurity *sec = new BLESecurity();
  sec->setAuthenticationMode(true, false, true);  // bonding, no MITM, secure connections
  sec->setCapability(ESP_IO_CAP_NONE);

  setupWeb();
  Serial.printf("Web: http://%s.local/  hooks: /hook/%s/pos1|pos2|stop\n", HOSTNAME, hookSecret.c_str());
}

void loop() {
  ArduinoOTA.handle();
  uint32_t now = millis();

  if (reqRaw) { reqRaw = false; doRawWrite(); }
  if (reqReboot) { delay(300); ESP.restart(); }
  if (reqForget) { reqForget = false; forgetDesk(); pairState = PAIR_IDLE; }

  if (reqScan) {
    reqScan = false;
    if (client && bleConnected) client->disconnect();
    pairState = PAIR_SCANNING;
    doScan();
    pairState = PAIR_SCANNED;
  }

  if (reqPair) {
    reqPair = false;
    if (client && bleConnected) client->disconnect();
    pairState = PAIR_CONNECTING;
    pairStarted = now;
  }
  if (pairState == PAIR_CONNECTING) {
    // The desk only accepts new devices while its pairing button is active: keep trying for 2 min.
    if (bleConnect(pairAddr, 8000)) {
      deskAddr = pairAddr;
      prefs.putString("addr", deskAddr);
      prefs.putString("name", deskName);
      pairState = PAIR_OK;
      connectFails = 0;
    } else if (millis() - pairStarted > 120000) {
      pairState = PAIR_FAIL;
    } else {
      delay(500);
    }
    return;
  }

  // Auto-(re)connect to the stored desk.
  if (!bleConnected && deskAddr.length() && pairState != PAIR_SCANNING && now >= nextConnectTry) {
    if (bleConnect(deskAddr, 8000)) {
      connectFails = 0;
    } else {
      connectFails++;
      nextConnectTry = millis() + min<uint32_t>(3000 * connectFails, 30000);
    }
  }

  handleRequests();
  motionLoop();
  delay(10);
}
