// BleProbe: connect to the Linak desk "MyDesk", dump all GATT services and
// characteristics, then print height notifications for 30 s. Read-only.
#include <BLEDevice.h>
#include <BLESecurity.h>

static const char *DESK_NAME = "MyDesk";
static BLEAdvertisedDevice *found = nullptr;
static BLEUUID HEIGHT_UUID("99fa0021-338a-1024-8a49-009c0215f78a");

class ScanCB : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice d) override {
    if (d.haveName() && d.getName() == DESK_NAME && !found) {
      Serial.printf("Found %s %s rssi %d\n", d.getName().c_str(), d.getAddress().toString().c_str(), d.getRSSI());
      found = new BLEAdvertisedDevice(d);
      BLEDevice::getScan()->stop();
    }
  }
};

static void onHeight(BLERemoteCharacteristic *, uint8_t *data, size_t len, bool) {
  if (len >= 4) {
    uint16_t raw = data[0] | (data[1] << 8);
    int16_t speed = (int16_t)(data[2] | (data[3] << 8));
    Serial.printf("NOTIFY height raw=%u (%.1f mm above base) speed=%d\n", raw, raw / 10.0, speed);
  }
}

static void hexdump(const String &v) {
  for (size_t i = 0; i < v.length(); i++) Serial.printf("%02x", (uint8_t)v[i]);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== BleProbe ===");
  BLEDevice::init("Steh-auf");
  BLESecurity *sec = new BLESecurity();
  sec->setAuthenticationMode(true, false, true);  // bonding, no MITM, SC
  sec->setCapability(ESP_IO_CAP_NONE);

  BLEScan *scan = BLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(new ScanCB());
  scan->setActiveScan(true);
  for (int i = 0; i < 6 && !found; i++) scan->start(5, false);
  if (!found) { Serial.println("Desk not found"); return; }

  BLEClient *c = BLEDevice::createClient();
  for (int attempt = 1; attempt <= 40; attempt++) {
    Serial.printf("Connect attempt %d...\n", attempt);
    if (c->connect(found)) break;
    delay(1000);
  }
  if (!c->isConnected()) { Serial.println("Connect failed"); return; }
  Serial.println("Connected");

  auto *services = c->getServices();
  for (auto &sp : *services) {
    BLERemoteService *s = sp.second;
    Serial.printf("S %s\n", s->getUUID().toString().c_str());
    auto *chars = s->getCharacteristics();
    for (auto &cp : *chars) {
      BLERemoteCharacteristic *ch = cp.second;
      Serial.printf("   C %s %s%s%s%s", ch->getUUID().toString().c_str(),
                    ch->canRead() ? "R" : "", ch->canWrite() ? "W" : "",
                    ch->canWriteNoResponse() ? "w" : "", ch->canNotify() ? "N" : "");
      if (ch->canRead()) { Serial.print(" = "); hexdump(ch->readValue()); }
      Serial.println();
    }
  }

  BLERemoteService *ref = c->getService("99fa0020-338a-1024-8a49-009c0215f78a");
  if (ref) {
    BLERemoteCharacteristic *h = ref->getCharacteristic(HEIGHT_UUID);
    if (h && h->canNotify()) { h->registerForNotify(onHeight); Serial.println("Subscribed to height"); }
  }
  Serial.println("Move the desk with the panel now (30 s)...");
  unsigned long t0 = millis();
  while (millis() - t0 < 30000 && c->isConnected()) delay(100);
  c->disconnect();
  Serial.println("=== done ===");
}

void loop() { delay(1000); }
