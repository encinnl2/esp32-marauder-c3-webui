#include "WebUI.h"

#ifdef HAS_WEBUI

#include "WiFiScan.h"
#include "CommandLine.h"
#include "CliOutput.h"
#include "WebUI_HTML.h"
#include "settings.h"
#include "lang_var.h"
#include <ArduinoJson.h>
#include <string.h>
#include <ctype.h>

#ifdef HAS_NEOPIXEL_LED
  #include "LedInterface.h"
  extern LedInterface led_obj;
#endif

extern WiFiScan wifi_scan_obj;
extern CommandLine cli_obj;
extern Settings settings_obj;
extern LinkedList<AccessPoint>* access_points;
extern LinkedList<Station>* stations;
extern LinkedList<ssid>* ssids;
extern LinkedList<BleDevice>* ble_devices;
extern LinkedList<ProbeReqSsid>* probe_req_ssids;
extern const String PROGMEM version_number;

CliOutput cli_serial;

// ---------------------------------------------------------------------------
// Radio presets. kind: 0 = no radio, 1 = Wi-Fi (AP drops), 2 = BLE (AP stays)
// ---------------------------------------------------------------------------
struct WebUIPreset {
  const char* id;
  const char* cmd;
  const char* label;
  uint8_t kind;
  uint32_t def_dur_ms;
};

static const WebUIPreset WEBUI_PRESETS[] = {
  // Wi-Fi scans
  {"ap_scan",           "sniffbeacon",          "AP / Beacon scan",                     1, 20000},
  {"ap_sta_scan",       "scanall",              "AP + Station scan",                    1, 20000},
  {"probe_scan",        "sniffprobe",           "Probe request scan",                   1, 20000},
  {"deauth_scan",       "sniffdeauth",          "Deauth scan",                          1, 20000},
  {"pmkid_scan",        "sniffpmkid",           "PMKID / EAPOL scan",                   1, 20000},
  {"raw_scan",          "sniffraw",             "Raw packet scan",                      1, 15000},
  {"pwn_scan",          "sniffpwn",             "Pwnagotchi scan",                      1, 20000},
  {"pine_scan",         "sniffpinescan",        "PineAP scan",                          1, 20000},
  {"multissid_scan",    "sniffmultissid",       "MultiSSID scan",                       1, 20000},
  {"sae_scan",          "sniffsae",             "SAE commit scan",                      1, 20000},
  {"remoteid_scan",     "remoteid scan",        "Remote ID scan",                       1, 20000},
  {"mactrack_scan",     "mactrack",             "MAC tracker scan",                     1, 20000},
  {"packetcount_scan",  "packetcount",          "Packet count scan",                    1, 15000},
  // Wi-Fi attacks
  {"deauth_selected",   "attack -t deauth",          "Deauth selected APs",                          1, 10000},
  {"deauth_targeted",   "attack -t deauth -c",       "Deauth selected APs to selected stations",     1, 10000},
  {"beacon_ssid",       "attack -t beacon -l",       "Beacon spam (SSID list)",                      1, 10000},
  {"beacon_random",     "attack -t beacon -r",       "Beacon spam (random)",                         1, 10000},
  {"beacon_aps",        "attack -t beacon -a",       "Beacon spam (selected APs)",                   1, 10000},
  {"probe_spam",        "attack -t probe",           "Probe request spam",                           1, 10000},
  {"rickroll",          "attack -t rickroll",        "Rickroll beacon spam",                         1, 10000},
  {"funny",             "attack -t funny",           "Funny SSID beacon spam",                       1, 10000},
  {"badmsg_all",        "attack -t badmsg",          "Bad Message attack (all)",                     1, 10000},
  {"badmsg_targeted",   "attack -t badmsg -c",       "Bad Message attack (targeted)",                1, 10000},
  {"sleep_all",         "attack -t sleep",           "Sleep attack (all)",                           1, 10000},
  {"sleep_targeted",    "attack -t sleep -c",        "Sleep attack (targeted)",                      1, 10000},
  {"sae_attack",        "attack -t sae",             "SAE commit spam",                              1, 10000},
  {"csa_attack",        "attack -t csa",             "Channel Switch Announcement attack",           1, 10000},
  {"quiet_attack",      "attack -t quiet",           "Quiet Time attack",                            1, 10000},
  // BLE scans
  {"bt_scan_all",       "sniffbt",              "Bluetooth scan (all)",                 2, 20000},
  {"bt_scan_airtag",    "sniffbt -t airtag",    "AirTag scan",                          2, 20000},
  {"bt_scan_ibeacon",   "sniffbt -t ibeacon",   "iBeacon scan",                         2, 20000},
  {"bt_scan_flipper",   "sniffbt -t flipper",   "Flipper scan",                         2, 20000},
  {"bt_scan_flock",     "sniffbt -t flock",     "Flock scan",                           2, 20000},
  {"bt_scan_meta",      "sniffbt -t meta",      "Meta / Rayban scan",                   2, 20000},
  {"bt_scan_skim",      "sniffskim",            "CC Skimmer scan",                      2, 20000},
  // BLE spam
  {"bt_spam_sourapple", "blespam -t sourapple", "Sour Apple spam",                      2, 10000},
  {"bt_spam_applejuice","blespam -t applejuice","Apple Juice spam",                     2, 10000},
  {"bt_spam_windows",   "blespam -t windows",   "Swiftpair / Windows spam",             2, 10000},
  {"bt_spam_samsung",   "blespam -t samsung",   "Samsung spam",                         2, 10000},
  {"bt_spam_google",    "blespam -t google",    "Google spam",                          2, 10000},
  {"bt_spam_flipper",   "blespam -t flipper",   "Flipper spam",                         2, 10000},
  {"bt_spam_all",       "blespam -t all",       "BLE spam (all)",                       2, 10000},
};

static const size_t WEBUI_PRESET_COUNT = sizeof(WEBUI_PRESETS) / sizeof(WEBUI_PRESETS[0]);

static const WebUIPreset* findPreset(const String& id) {
  for (size_t i = 0; i < WEBUI_PRESET_COUNT; i++) {
    if (id == WEBUI_PRESETS[i].id)
      return &WEBUI_PRESETS[i];
  }
  return NULL;
}

static void formatMac(char* out, size_t out_len, const uint8_t* mac) {
  snprintf(out, out_len, "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static bool validBssid(const String& s) {
  if (s.length() != 17) return false;
  for (int i = 0; i < 17; i++) {
    char c = s.charAt(i);
    if ((i % 3) == 2) {
      if (c != ':') return false;
    } else {
      if (!isxdigit((unsigned char)c)) return false;
    }
  }
  return true;
}

static int countSelectedAps() {
  int n = 0;
  if (access_points) {
    for (int i = 0; i < access_points->size(); i++) {
      if (access_points->get(i).selected) n++;
    }
  }
  return n;
}

static int countSelectedStations() {
  int n = 0;
  if (stations) {
    for (int i = 0; i < stations->size(); i++) {
      if (stations->get(i).selected) n++;
    }
  }
  return n;
}

// Classify a raw console command so radio commands get auto-stopped and the
// AP restored. Returns 0 (not radio), 1 (Wi-Fi), 2 (BLE).
static uint8_t classifyCommand(const String& cmd, String& label) {
  String trimmed = cmd;
  trimmed.trim();
  int sp = trimmed.indexOf(' ');
  String first = (sp < 0) ? trimmed : trimmed.substring(0, sp);
  first.toLowerCase();
  label = first;
  if (first.length() == 0) return 0;

  static const char* const bt_cmds[] = {
    "sniffbt", "blespam", "findmy", "spoofat", "sniffskim", "btwardrive"
  };
  for (size_t i = 0; i < sizeof(bt_cmds) / sizeof(bt_cmds[0]); i++) {
    if (first == bt_cmds[i]) return 2;
  }

  if (first == "remoteid") {
    String rest = (sp < 0) ? String("") : trimmed.substring(sp + 1);
    rest.trim();
    rest.toLowerCase();
    if (rest == "list" || rest == "clear") return 0;
    return 1;
  }

  if (first == "recon") {
    String rest = (sp < 0) ? String("") : trimmed.substring(sp + 1);
    rest.trim();
    rest.toLowerCase();
    if (rest.startsWith("status") || rest.startsWith("stop")) return 0;
    return 1;
  }

  static const char* const wifi_cmds[] = {
    "sniffbeacon", "scanall", "sniffprobe", "sniffdeauth", "sniffpmkid",
    "sniffraw", "sniffpwn", "sniffpinescan", "sniffmultissid", "sniffsae",
    "remoteid", "mactrack", "packetcount", "foxhunt", "attack", "evilportal",
    "karma", "wardrive", "pingscan", "arpscan", "portscan", "recon"
  };
  for (size_t i = 0; i < sizeof(wifi_cmds) / sizeof(wifi_cmds[0]); i++) {
    if (first == wifi_cmds[i]) return 1;
  }
  return 0;
}

static void sendJsonError(AsyncWebServerRequest* request, int code, const char* msg) {
  DynamicJsonDocument doc(256);
  doc["ok"] = false;
  doc["error"] = msg;
  String out;
  serializeJson(doc, out);
  request->send(code, "application/json", out);
}

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------

void WebUI::begin() {
  cmd_queue = xQueueCreate(WEBUI_CMD_QUEUE_LEN, sizeof(WebUICmdItem));
  snap_mutex = xSemaphoreCreateMutex();
  snap_done = xSemaphoreCreateBinary();
  quick_mutex = xSemaphoreCreateMutex();
  op_mutex = xSemaphoreCreateMutex();
  out_mutex = xSemaphoreCreateMutex();
  console_mutex = xSemaphoreCreateMutex();
  console_done = xSemaphoreCreateBinary();

  quick_json = "{\"status\":\"idle\",\"networks\":[]}";

  WiFi.persistent(false);
  forceApRestart();

  server.on("/", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleRoot(r); });

  server.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest* r) { this->sendSnapshot(r, SNAP_STATUS); });
  server.on("/api/aps", HTTP_GET, [this](AsyncWebServerRequest* r) { this->sendSnapshot(r, SNAP_APS); });
  server.on("/api/stations", HTTP_GET, [this](AsyncWebServerRequest* r) { this->sendSnapshot(r, SNAP_STATIONS); });
  server.on("/api/ssids", HTTP_GET, [this](AsyncWebServerRequest* r) { this->sendSnapshot(r, SNAP_SSIDS); });
  server.on("/api/ble", HTTP_GET, [this](AsyncWebServerRequest* r) { this->sendSnapshot(r, SNAP_BLE); });
  server.on("/api/probes", HTTP_GET, [this](AsyncWebServerRequest* r) { this->sendSnapshot(r, SNAP_PROBES); });

  server.on("/api/action", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleAction(r); });
  server.on("/api/radio/stop", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleRadioStop(r); });

  server.on("/api/wifi/quick/start", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleQuickStart(r); });
  server.on("/api/wifi/quick/stop", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleQuickStop(r); });
  server.on("/api/wifi/quick", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleQuickList(r); });

  server.on("/api/select", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleSelect(r); });
  server.on("/api/ssid/add", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleSsidAdd(r); });
  server.on("/api/ssid/gen", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleSsidGen(r); });
  server.on("/api/ssid/remove", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleSsidRemove(r); });
  server.on("/api/ssid/clear", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleSsidClear(r); });
  server.on("/api/channel", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleChannel(r); });
  server.on("/api/clear", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleClear(r); });

  server.on("/api/console/run", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleConsoleRun(r); });
  server.on("/api/console/last", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleConsoleLast(r); });
  server.on("/api/settings/set", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleSettingSet(r); });
  server.on("/api/reboot", HTTP_GET, [this](AsyncWebServerRequest* r) { this->handleReboot(r); });

  server.begin();

  Serial.println();
  Serial.println(F("[WebUI] ESP32 Marauder C3 WebUI started"));
  Serial.println(F("[WebUI] AP SSID: " WEBUI_AP_SSID "  password: " WEBUI_AP_PASS));
  Serial.printf("[WebUI] AP IP: %s  mode: %d  heap: %u  URL: http://192.168.4.1/\n",
                WiFi.softAPIP().toString().c_str(), (int)WiFi.getMode(),
                (unsigned)ESP.getFreeHeap());
}

void WebUI::forceApRestart() {
  bool changed = false;

  if (!ap_stack_ready) {
    // The WebUI owns the WiFi driver through Arduino's WiFi library. Under
    // HAS_WEBUI, WiFiScan::RunSetup() deliberately leaves the raw driver
    // uninitialized so this is the one and only init path.
    wifi_mode_t before = WiFi.getMode();
    bool mode_ok = WiFi.mode(WIFI_AP_STA);
    if (mode_ok) {
      ap_stack_ready = true;
      wifi_scan_obj.loadMacAddresses();
    }
    Serial.printf("[WebUI] WiFi init: mode(AP_STA)=%d before=%d after=%d\n",
                  mode_ok ? 1 : 0, (int)before, (int)WiFi.getMode());
    changed = true;
  }

  // After a scan/attack the driver is left in NULL/STA/AP mode by Marauder's
  // direct esp_wifi calls. Bring the driver back to AP+STA. If Arduino had
  // disabled the AP interface (e.g. a console `join`), go through WiFi.mode()
  // so Arduino reattaches its AP netif and event handlers; when the driver is
  // merely in a raw scan mode (NULL), switch it directly to avoid registering
  // Arduino's generic WiFi event callback a second time.
  wifi_mode_t cm = WiFi.getMode();
  if ((cm & WIFI_MODE_AP) == 0) {
    if (cm != WIFI_MODE_NULL) {
      bool ok = WiFi.mode(WIFI_AP_STA);
      Serial.printf("[WebUI] restore WiFi.mode(AP_STA)=%d mode=%d\n",
                    ok ? 1 : 0, (int)WiFi.getMode());
    } else {
      esp_wifi_set_storage(WIFI_STORAGE_RAM);
      esp_err_t mode_err = esp_wifi_set_mode(WIFI_MODE_APSTA);
      esp_err_t start_err = esp_wifi_start();
      Serial.printf("[WebUI] restore raw APSTA: set_mode=0x%x start=0x%x mode=%d\n",
                    (unsigned)mode_err, (unsigned)start_err, (int)WiFi.getMode());
    }
    changed = true;
  }

  bool ap_ok = WiFi.softAP(WEBUI_AP_SSID, WEBUI_AP_PASS, 1, 0, 4);
  esp_err_t ch_err = esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  // Re-apply the AP IP and make sure the DHCP server is running after the
  // radio was taken away by a scan/attack.
  bool cfg_ok = WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1),
                                  IPAddress(255, 255, 255, 0));

  // Some ESP32-C3 SuperMini boards do not radiate a usable softAP beacon at
  // the default/max TX power (weak 3V3 rail / antenna matching). Cap TX power
  // at 8.5 dBm so the AP is reliably visible and the board stays stable.
  bool pwr_ok = WiFi.setTxPower(WIFI_POWER_8_5dBm);
  IPAddress ip = WiFi.softAPIP();

  bool healthy = ap_ok && cfg_ok && pwr_ok && ip != IPAddress(0, 0, 0, 0) &&
                 (WiFi.getMode() & WIFI_MODE_AP) != 0;
  uint32_t now = millis();
  if (changed || !healthy || last_ap_log_at == 0 ||
      (uint32_t)(now - last_ap_log_at) >= 10000) {
    last_ap_log_at = now;
    Serial.printf("[WebUI] AP softAP=%d ch=0x%x config=%d txpwr=%d ip=%s mode=%d\n",
                  ap_ok ? 1 : 0, (unsigned)ch_err, cfg_ok ? 1 : 0, pwr_ok ? 1 : 0,
                  ip.toString().c_str(), (int)WiFi.getMode());
  }
}

bool WebUI::queueCommand(const String& cmd, uint32_t id) {
  if (cmd_queue == NULL) return false;
  WebUICmdItem item;
  memset(&item, 0, sizeof(item));
  cmd.toCharArray(item.cmd, WEBUI_CMD_MAXLEN);
  item.id = id;
  return xQueueSend(cmd_queue, &item, 0) == pdTRUE;
}

void WebUI::scheduleRadio(uint32_t dur_ms, const char* label, uint8_t kind) {
  uint32_t now = millis();
  radio_started_at = now;
  radio_duration_ms = dur_ms;
  auto_stop_at = now + dur_ms;
  radio_kind = kind;
  strlcpy(radio_label, label ? label : "", sizeof(radio_label));
}

void WebUI::schedulePendingRadio(const String& cmd, uint32_t dur_ms, const char* label, uint8_t kind) {
  scheduleRadio(dur_ms, label, kind);
  strlcpy(pending_radio_cmd, cmd.c_str(), sizeof(pending_radio_cmd));
  pending_radio_at = millis() + 250;
  pending_radio_queued = 1;
}

void WebUI::storeOutput(const String& out, const char* cmd) {
  if (xSemaphoreTake(out_mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
    last_output = out;
    last_output_seq++;
    if (cmd) strlcpy(last_command, cmd, sizeof(last_command));
    xSemaphoreGive(out_mutex);
  }
}

bool WebUI::isBusy() {
  return radio_kind != 0 || auto_stop_at != 0 || force_ap_restart_at != 0 ||
         pending_radio_queued != 0 || wifi_scan_obj.scanning() || quick_state == 1 ||
         quick_pending != 0;
}

void WebUI::runPendingOps() {
  int ch = pending_channel;
  if (ch != 0) {
    pending_channel = 0;
    if (ch >= 1 && ch <= 14)
      wifi_scan_obj.set_channel = (uint8_t)ch;
  }

  if (pending_ssid_add) {
    if (xSemaphoreTake(op_mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
      char name[65];
      strlcpy(name, pending_ssid_name, sizeof(name));
      pending_ssid_add = 0;
      xSemaphoreGive(op_mutex);
      if (name[0] != '\0')
        wifi_scan_obj.addSSID(String(name));
    }
  }

  if (pending_clear_ble) {
    pending_clear_ble = 0;
    wifi_scan_obj.clearList(CLEAR_BLE);
  }

  if (pending_clear_probes) {
    pending_clear_probes = 0;
    if (probe_req_ssids)
      probe_req_ssids->clear();
  }
}

void WebUI::refreshTargetCounts() {
  int sel_aps = 0;
  int sel_sta = 0;
  if (access_points) {
    for (int i = 0; i < access_points->size(); i++) {
      if (access_points->get(i).selected) sel_aps++;
    }
  }
  if (stations) {
    for (int i = 0; i < stations->size(); i++) {
      if (stations->get(i).selected) sel_sta++;
    }
  }
  cached_sel_aps = (uint16_t)sel_aps;
  cached_sel_sta = (uint16_t)sel_sta;
  cached_ssid_count = (uint16_t)(ssids ? ssids->size() : 0);
}

void WebUI::handleQuickScan(uint32_t now) {
  if (quick_pending == 1) {
    quick_pending = 0;
    if (!wifi_scan_obj.scanning()) {
      WiFi.scanDelete();
      WiFi.scanNetworks(true /* async */, false, false, 300, 0);
      quick_state = 1;
      if (xSemaphoreTake(quick_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        quick_json = "{\"status\":\"scanning\",\"networks\":[]}";
        xSemaphoreGive(quick_mutex);
      }
    }
  } else if (quick_pending == 2) {
    quick_pending = 0;
    WiFi.scanDelete();
    quick_state = 0;
    if (xSemaphoreTake(quick_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      quick_json = "{\"status\":\"idle\",\"networks\":[]}";
      xSemaphoreGive(quick_mutex);
    }
  }

  if (quick_state == 1) {
    int n = WiFi.scanComplete();
    if (n >= 0) {
      int limit = n > 30 ? 30 : n;
      DynamicJsonDocument doc(2048 + limit * 240);
      doc["status"] = "done";
      JsonArray arr = doc.createNestedArray("networks");
      for (int i = 0; i < limit; i++) {
        JsonObject o = arr.createNestedObject();
        o["ssid"] = WiFi.SSID(i);
        o["bssid"] = WiFi.BSSIDstr(i);
        o["rssi"] = WiFi.RSSI(i);
        o["channel"] = WiFi.channel(i);
        o["enc"] = wifi_scan_obj.security_int_to_string((int)WiFi.encryptionType(i));
      }
      String out;
      serializeJson(doc, out);
      if (xSemaphoreTake(quick_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        quick_json = out;
        xSemaphoreGive(quick_mutex);
      }
      WiFi.scanDelete();
      quick_state = 2;
    } else if (n == -2) {
      quick_state = 0;
      if (xSemaphoreTake(quick_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        quick_json = "{\"status\":\"failed\",\"networks\":[]}";
        xSemaphoreGive(quick_mutex);
      }
    }
  }
}

void WebUI::updateLed(uint32_t now) {
  #ifdef HAS_NEOPIXEL_LED
    if (!settings_obj.loadSetting<bool>("EnableLED"))
      return;

    int r = 0, g = 0, b = 0;
    bool active = false;
    if (radio_kind == 1) {
      active = true; r = 255; g = 40; b = 0;
    } else if (radio_kind == 2) {
      active = true; r = 180; g = 0; b = 255;
    } else if (quick_state == 1) {
      active = true; r = 0; g = 160; b = 255;
    }

    if (!active) {
      if (!led_idle_set) {
        led_idle_set = true;
        led_obj.setMode(MODE_CUSTOM);
        led_obj.setColor(0, 8, 0);
      }
      return;
    }

    led_idle_set = false;
    if (now - last_led_toggle >= 300) {
      last_led_toggle = now;
      led_on = !led_on;
      led_obj.setMode(MODE_CUSTOM);
      led_obj.setColor(led_on ? r : 0, led_on ? g : 0, led_on ? b : 0);
    }
  #endif
}

void WebUI::loop() {
  loop_count++;
  uint32_t now = millis();
  if (now - last_loop_hz_calc >= 1000) {
    loop_hz = loop_count;
    loop_count = 0;
    last_loop_hz_calc = now;
  }

  runPendingOps();
  handleQuickScan(now);

  // Start a delayed radio command now that the HTTP response has had time
  // to leave the ESP32 before the AP goes down.
  if (pending_radio_queued && (int32_t)(now - pending_radio_at) >= 0) {
    pending_radio_queued = 0;
    char cmd[WEBUI_CMD_MAXLEN];
    strlcpy(cmd, pending_radio_cmd, sizeof(cmd));
    cli_serial.beginCapture();
    cli_obj.runCommand(String(cmd));
    String out = cli_serial.endCapture();
    storeOutput(out, cmd);

    // If the command refused to start (no targets, empty SSID list, ...),
    // cancel the timer so the UI does not wait for a scan that never began.
    if (!wifi_scan_obj.scanning()) {
      auto_stop_at = 0;
      radio_started_at = 0;
      radio_duration_ms = 0;
      radio_kind = 0;
      radio_label[0] = '\0';
    }
  }

  // Execute queued commands on the main task (WiFi/BLE drivers are not safe
  // to touch from the AsyncTCP task).
  WebUICmdItem item;
  while (cmd_queue != NULL && xQueueReceive(cmd_queue, &item, 0) == pdTRUE) {
    cli_serial.beginCapture();
    cli_obj.runCommand(String(item.cmd));
    String out = cli_serial.endCapture();

    bool for_console = (item.id != 0 && item.id == console_wait_id);
    storeOutput(out, item.cmd);
    if (for_console) {
      console_result = out;
      console_done_id = item.id;
      xSemaphoreGive(console_done);
    }
  }

  // Recompute target counts on the main task so HTTP handlers never walk the
  // Marauder lists while the loop is mutating them.
  refreshTargetCounts();

  // A synchronous radio command (BLE) that refused to start should not leave
  // the UI in a busy state for its whole timer.
  if (radio_kind != 0 && auto_stop_at != 0 && pending_radio_queued == 0 &&
      !wifi_scan_obj.scanning()) {
    auto_stop_at = 0;
    radio_started_at = 0;
    radio_duration_ms = 0;
    radio_kind = 0;
    radio_label[0] = '\0';
  }

  // Snapshot requests are built here on the main task.
  uint32_t snap_req = snap_request;
  if (snap_req != 0) {
    uint8_t kind = (uint8_t)(snap_req & 0x0F);
    uint32_t id = snap_req >> 4;
    buildSnapshot(kind);
    if (snap_request == snap_req) snap_request = 0;
    snap_done_id = id;
    if (snap_done) xSemaphoreGive(snap_done);
  }

  // Auto-stop a timed scan/attack so the AP reliably comes back.
  if (auto_stop_at != 0 && (int32_t)(now - auto_stop_at) >= 0) {
    auto_stop_at = 0;
    radio_started_at = 0;
    radio_duration_ms = 0;
    pending_radio_queued = 0;
    uint8_t kind_was = radio_kind;
    radio_kind = 0;
    radio_label[0] = '\0';
    queueCommand("stopscan");
    if (kind_was == 1)
      force_ap_restart_at = now + 900;
  }

  if (force_ap_restart_at != 0 && (int32_t)(now - force_ap_restart_at) >= 0) {
    force_ap_restart_at = 0;
    forceApRestart();
  }

  if (pending_reboot_at != 0 && (int32_t)(now - pending_reboot_at) >= 0) {
    pending_reboot_at = 0;
    ESP.restart();
  }

  // Keep the AP alive whenever no radio operation is running.
  static uint32_t last_ap_check = 0;
  if (now - last_ap_check > 2000) {
    last_ap_check = now;
    if (!wifi_scan_obj.scanning() && auto_stop_at == 0 && force_ap_restart_at == 0 &&
        pending_radio_queued == 0) {
      bool ap_mode = (WiFi.getMode() & WIFI_MODE_AP) != 0;
      IPAddress ip = WiFi.softAPIP();
      if (!ap_mode || ip == IPAddress(0, 0, 0, 0))
        forceApRestart();
    }
  }

  updateLed(now);
}

// ---------------------------------------------------------------------------
// Snapshots (built on the main task)
// ---------------------------------------------------------------------------

void WebUI::buildSnapshot(uint8_t kind) {
  uint32_t now = millis();

  if (kind == SNAP_STATUS) {
    DynamicJsonDocument doc(2048);
    doc["scanning"] = wifi_scan_obj.scanning();
    doc["mode"] = wifi_scan_obj.currentScanMode;
    doc["radio_kind"] = (uint8_t)radio_kind;
    doc["radio_label"] = radio_label;
    doc["elapsed_ms"] = radio_started_at ? (uint32_t)(now - radio_started_at) : 0;
    doc["duration_ms"] = (uint32_t)radio_duration_ms;
    doc["quick_state"] = (uint8_t)quick_state;
    doc["channel"] = (uint8_t)wifi_scan_obj.set_channel;
    doc["ap_ssid"] = WEBUI_AP_SSID;
    doc["ap_ip"] = WiFi.softAPIP().toString();
    doc["ap_clients"] = WiFi.softAPgetStationNum();
    doc["free_heap"] = ESP.getFreeHeap();
    doc["total_heap"] = ESP.getHeapSize();
    doc["cpu_mhz"] = ESP.getCpuFreqMHz();
    doc["uptime_s"] = now / 1000;
    doc["loop_hz"] = loop_hz;
    doc["version"] = version_number;
    doc["board"] = HARDWARE_NAME;
    doc["hardware"] = HARDWARE_NAME;
    doc["chip"] = ESP.getChipModel();
    doc["flash_mb"] = ESP.getFlashChipSize() / (1024 * 1024);
    doc["sel_aps"] = countSelectedAps();
    doc["sel_sta"] = countSelectedStations();
    doc["ap_count"] = access_points ? access_points->size() : 0;
    doc["sta_count"] = stations ? stations->size() : 0;
    doc["ssid_count"] = ssids ? ssids->size() : 0;
    doc["ble_count"] = ble_devices ? ble_devices->size() : 0;
    doc["probe_count"] = probe_req_ssids ? probe_req_ssids->size() : 0;
    doc["last_seq"] = last_output_seq;
    String out;
    serializeJson(doc, out);
    snap_result = out;
  } else if (kind == SNAP_APS) {
    int count = access_points ? access_points->size() : 0;
    int limit = count > 40 ? 40 : count;
    DynamicJsonDocument doc(2048 + limit * 320);
    doc["count"] = count;
    doc["truncated"] = count > limit;
    JsonArray arr = doc.createNestedArray("access_points");
    for (int i = 0; i < limit; i++) {
      AccessPoint ap = access_points->get(i);
      JsonObject o = arr.createNestedObject();
      o["i"] = i;
      o["ssid"] = ap.essid;
      char bssid[18];
      formatMac(bssid, sizeof(bssid), ap.bssid);
      o["bssid"] = bssid;
      o["rssi"] = (int)ap.rssi;
      o["ch"] = ap.channel;
      o["sec"] = wifi_scan_obj.security_int_to_string(ap.sec);
      o["pkts"] = ap.packets;
      o["sel"] = ap.selected;
      o["wps"] = ap.wps;
      o["hs"] = ap.has_msg_1 || ap.has_msg_2 || ap.has_msg_3 || ap.has_msg_4;
      o["sta"] = ap.stations ? ap.stations->size() : 0;
    }
    String out;
    serializeJson(doc, out);
    snap_result = out;
  } else if (kind == SNAP_STATIONS) {
    int count = stations ? stations->size() : 0;
    int limit = count > 60 ? 60 : count;
    DynamicJsonDocument doc(1024 + limit * 220);
    doc["count"] = count;
    doc["truncated"] = count > limit;
    JsonArray arr = doc.createNestedArray("stations");
    for (int i = 0; i < limit; i++) {
      Station st = stations->get(i);
      JsonObject o = arr.createNestedObject();
      o["i"] = i;
      char mac[18];
      formatMac(mac, sizeof(mac), st.mac);
      o["mac"] = mac;
      o["pkts"] = st.packets;
      o["ap"] = st.ap;
      o["sel"] = st.selected;
      o["seen"] = st.last_seen_ms ? (uint32_t)((now - st.last_seen_ms) / 1000) : 0;
    }
    String out;
    serializeJson(doc, out);
    snap_result = out;
  } else if (kind == SNAP_SSIDS) {
    int count = ssids ? ssids->size() : 0;
    int limit = count > 60 ? 60 : count;
    DynamicJsonDocument doc(1024 + limit * 160);
    doc["count"] = count;
    doc["truncated"] = count > limit;
    JsonArray arr = doc.createNestedArray("ssids");
    for (int i = 0; i < limit; i++) {
      ssid s = ssids->get(i);
      JsonObject o = arr.createNestedObject();
      o["i"] = i;
      o["ssid"] = s.essid;
      o["ch"] = s.channel;
      o["sel"] = s.selected;
    }
    String out;
    serializeJson(doc, out);
    snap_result = out;
  } else if (kind == SNAP_BLE) {
    int count = ble_devices ? ble_devices->size() : 0;
    int limit = count > 40 ? 40 : count;
    DynamicJsonDocument doc(1024 + limit * 260);
    doc["count"] = count;
    doc["truncated"] = count > limit;
    JsonArray arr = doc.createNestedArray("devices");
    for (int i = 0; i < limit; i++) {
      BleDevice d = ble_devices->get(i);
      JsonObject o = arr.createNestedObject();
      o["i"] = i;
      o["name"] = d.name;
      char mac[18];
      formatMac(mac, sizeof(mac), d.mac);
      o["mac"] = mac;
      o["rssi"] = d.rssi;
      o["type"] = d.device_type;
      o["sel"] = d.selected;
      o["seen"] = d.last_seen_ms ? (uint32_t)((now - d.last_seen_ms) / 1000) : 0;
    }
    String out;
    serializeJson(doc, out);
    snap_result = out;
  } else if (kind == SNAP_PROBES) {
    int count = probe_req_ssids ? probe_req_ssids->size() : 0;
    int limit = count > 30 ? 30 : count;
    DynamicJsonDocument doc(1024 + limit * 160);
    doc["count"] = count;
    doc["truncated"] = count > limit;
    JsonArray arr = doc.createNestedArray("probes");
    for (int i = 0; i < limit; i++) {
      ProbeReqSsid p = probe_req_ssids->get(i);
      JsonObject o = arr.createNestedObject();
      o["i"] = i;
      o["ssid"] = p.essid;
      o["req"] = p.requests;
      o["sel"] = p.selected;
    }
    String out;
    serializeJson(doc, out);
    snap_result = out;
  }
}

void WebUI::sendSnapshot(AsyncWebServerRequest* request, uint8_t kind) {
  if (xSemaphoreTake(snap_mutex, pdMS_TO_TICKS(1500)) != pdTRUE) {
    request->send(503, "application/json", "{\"error\":\"busy\"}");
    return;
  }
  // Drain any stale completion before issuing a new snapshot request.
  xSemaphoreTake(snap_done, 0);
  uint32_t my_id = (snap_next_id + 1) & 0x0FFFFFFF;
  if (my_id == 0) my_id = 1;
  snap_next_id = my_id;
  uint32_t req = (my_id << 4) | (uint32_t)(kind & 0x0F);
  snap_request = req;

  bool got = false;
  uint32_t start = millis();
  while ((uint32_t)(millis() - start) < 1200) {
    uint32_t remain = 1200 - (uint32_t)(millis() - start);
    if (remain == 0) break;
    if (xSemaphoreTake(snap_done, pdMS_TO_TICKS(remain)) == pdTRUE) {
      if (snap_done_id == my_id) {
        got = true;
        break;
      }
    } else {
      break;
    }
  }

  if (got) {
    String out = snap_result;
    xSemaphoreGive(snap_mutex);
    request->send(200, "application/json", out);
  } else {
    if (snap_request == req) snap_request = 0;
    xSemaphoreGive(snap_mutex);
    request->send(503, "application/json", "{\"error\":\"timeout\"}");
  }
}


// ---------------------------------------------------------------------------
// HTTP handlers
// ---------------------------------------------------------------------------

void WebUI::handleRoot(AsyncWebServerRequest* request) {
  request->send_P(200, "text/html", WEBUI_HTML);
}

void WebUI::handleAction(AsyncWebServerRequest* request) {
  if (!request->hasParam("preset")) {
    sendJsonError(request, 400, "missing preset");
    return;
  }
  String preset_id = request->getParam("preset")->value();
  uint32_t dur = request->hasParam("dur")
                   ? (uint32_t)request->getParam("dur")->value().toInt()
                   : 0;

  String cmd;
  const char* label = "Radio operation";
  uint8_t kind = 1;
  uint32_t def_dur = 10000;

  if (preset_id == "deauth_bssid") {
    if (!request->hasParam("bssid")) {
      sendJsonError(request, 400, "missing bssid");
      return;
    }
    String bssid = request->getParam("bssid")->value();
    if (!validBssid(bssid)) {
      sendJsonError(request, 400, "invalid bssid");
      return;
    }
    cmd = "attack -t deauth -s " + bssid;
    label = "Manual deauth";
    kind = 1;
    def_dur = 10000;
  } else {
    const WebUIPreset* p = findPreset(preset_id);
    if (p == NULL) {
      sendJsonError(request, 404, "unknown preset");
      return;
    }
    cmd = p->cmd;
    label = p->label;
    kind = p->kind;
    def_dur = p->def_dur_ms;
  }

  if (dur == 0) dur = def_dur;
  if (dur < 3000) dur = 3000;
  if (dur > 300000) dur = 300000;

  if (isBusy()) {
    sendJsonError(request, 409, "Another radio operation is running");
    return;
  }

  const char* target_err = NULL;
  if (preset_id == "beacon_ssid") {
    if (cached_ssid_count == 0)
      target_err = "SSID list is empty. Add SSIDs on the Wi-Fi tab first.";
  } else if (preset_id == "deauth_selected" || preset_id == "beacon_aps" ||
             preset_id == "probe_spam" || preset_id == "badmsg_all" ||
             preset_id == "sleep_all") {
    if (cached_sel_aps == 0)
      target_err = "Select at least one AP on the Wi-Fi tab first.";
  } else if (preset_id == "deauth_targeted") {
    if (cached_sel_aps == 0)
      target_err = "Select at least one AP on the Wi-Fi tab first.";
    else if (cached_sel_sta == 0)
      target_err = "Select at least one station on the Wi-Fi tab first.";
  } else if (preset_id == "badmsg_targeted" || preset_id == "sleep_targeted") {
    if (cached_sel_sta == 0)
      target_err = "Select at least one station on the Wi-Fi tab first.";
  }
  if (target_err != NULL) {
    sendJsonError(request, 400, target_err);
    return;
  }

  schedulePendingRadio(cmd, dur, label, kind);

  DynamicJsonDocument doc(384);
  doc["ok"] = true;
  doc["kind"] = kind;
  doc["label"] = label;
  doc["dur_ms"] = dur;
  doc["cmd"] = cmd;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleRadioStop(AsyncWebServerRequest* request) {
  uint32_t now = millis();
  uint8_t kind_was = radio_kind;
  bool was_scanning = wifi_scan_obj.scanning();

  pending_radio_queued = 0;
  auto_stop_at = 0;
  radio_started_at = 0;
  radio_duration_ms = 0;
  radio_kind = 0;
  radio_label[0] = '\0';
  if (quick_state == 1 || quick_pending == 1) quick_pending = 2;

  queueCommand("stopscan");
  if (kind_was == 1 && was_scanning)
    force_ap_restart_at = now + 900;

  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleQuickStart(AsyncWebServerRequest* request) {
  if (isBusy()) {
    sendJsonError(request, 409, "A radio operation is running");
    return;
  }
  quick_pending = 1;
  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleQuickStop(AsyncWebServerRequest* request) {
  quick_pending = 2;
  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleQuickList(AsyncWebServerRequest* request) {
  String out;
  if (xSemaphoreTake(quick_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
    out = quick_json;
    xSemaphoreGive(quick_mutex);
  } else {
    out = "{\"status\":\"busy\",\"networks\":[]}";
  }
  request->send(200, "application/json", out);
}

void WebUI::handleSelect(AsyncWebServerRequest* request) {
  if (!request->hasParam("type") || !request->hasParam("indices")) {
    sendJsonError(request, 400, "missing type or indices");
    return;
  }
  String type = request->getParam("type")->value();
  type.toLowerCase();
  String indices = request->getParam("indices")->value();
  indices.trim();
  if (indices.length() == 0 || indices.length() > 200) {
    sendJsonError(request, 400, "invalid indices");
    return;
  }
  if (indices != "all") {
    bool prev_comma = true;
    for (unsigned int i = 0; i < indices.length(); i++) {
      char c = indices.charAt(i);
      if (c == ',') {
        if (prev_comma) {
          sendJsonError(request, 400, "invalid indices");
          return;
        }
        prev_comma = true;
      } else if (isdigit((unsigned char)c)) {
        prev_comma = false;
      } else {
        sendJsonError(request, 400, "invalid indices");
        return;
      }
    }
    if (prev_comma) {
      sendJsonError(request, 400, "invalid indices");
      return;
    }
  }

  const char* sw = NULL;
  if (type == "ap" || type == "aps") sw = "-a";
  else if (type == "sta" || type == "station" || type == "stations") sw = "-c";
  else if (type == "ssid" || type == "ssids") sw = "-s";
  else {
    sendJsonError(request, 400, "invalid type");
    return;
  }

  String cmd = String("select ") + sw + " " + indices;
  if (!queueCommand(cmd)) {
    sendJsonError(request, 503, "Command queue full");
    return;
  }
  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleSsidAdd(AsyncWebServerRequest* request) {
  if (!request->hasParam("name")) {
    sendJsonError(request, 400, "missing name");
    return;
  }
  String name = request->getParam("name")->value();
  name.trim();
  if (name.length() == 0 || name.length() > 32) {
    sendJsonError(request, 400, "SSID must be 1-32 bytes");
    return;
  }
  for (unsigned int i = 0; i < name.length(); i++) {
    unsigned char c = (unsigned char)name.charAt(i);
    if (c < 0x20 || c == 0x7F) {
      sendJsonError(request, 400, "invalid characters in SSID");
      return;
    }
  }
  if (xSemaphoreTake(op_mutex, pdMS_TO_TICKS(200)) != pdTRUE) {
    sendJsonError(request, 503, "busy");
    return;
  }
  strlcpy(pending_ssid_name, name.c_str(), sizeof(pending_ssid_name));
  pending_ssid_add = 1;
  xSemaphoreGive(op_mutex);

  DynamicJsonDocument doc(192);
  doc["ok"] = true;
  doc["name"] = name;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleSsidGen(AsyncWebServerRequest* request) {
  int n = request->hasParam("n") ? request->getParam("n")->value().toInt() : 10;
  if (n < 1) n = 1;
  if (n > 50) n = 50;
  if (!queueCommand("ssid -a -g " + String(n))) {
    sendJsonError(request, 503, "Command queue full");
    return;
  }
  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  doc["n"] = n;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleSsidRemove(AsyncWebServerRequest* request) {
  int idx = request->hasParam("index") ? request->getParam("index")->value().toInt() : -1;
  if (idx < 0) {
    sendJsonError(request, 400, "invalid index");
    return;
  }
  if (!queueCommand("ssid -r " + String(idx))) {
    sendJsonError(request, 503, "Command queue full");
    return;
  }
  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleSsidClear(AsyncWebServerRequest* request) {
  queueCommand("clearlist -s");
  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleChannel(AsyncWebServerRequest* request) {
  int ch = request->hasParam("ch") ? request->getParam("ch")->value().toInt() : 0;
  if (ch < 1 || ch > 14) {
    sendJsonError(request, 400, "Channel must be 1-14");
    return;
  }
  pending_channel = ch;
  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  doc["ch"] = ch;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleClear(AsyncWebServerRequest* request) {
  if (!request->hasParam("what")) {
    sendJsonError(request, 400, "missing what");
    return;
  }
  String what = request->getParam("what")->value();
  what.toLowerCase();

  if (what == "ble") {
    pending_clear_ble = 1;
  } else if (what == "probes" || what == "probe") {
    pending_clear_probes = 1;
  } else if (what == "ap" || what == "aps") {
    if (!queueCommand("clearlist -a")) {
      sendJsonError(request, 503, "Command queue full");
      return;
    }
  } else if (what == "sta" || what == "stations") {
    if (!queueCommand("clearlist -c")) {
      sendJsonError(request, 503, "Command queue full");
      return;
    }
  } else if (what == "ssid" || what == "ssids") {
    if (!queueCommand("clearlist -s")) {
      sendJsonError(request, 503, "Command queue full");
      return;
    }
  } else if (what == "all") {
    pending_clear_ble = 1;
    pending_clear_probes = 1;
    queueCommand("clearlist -a");
    queueCommand("clearlist -c");
    queueCommand("clearlist -s");
  } else {
    sendJsonError(request, 400, "unknown list");
    return;
  }

  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleConsoleRun(AsyncWebServerRequest* request) {
  if (!request->hasParam("cmd")) {
    sendJsonError(request, 400, "missing cmd");
    return;
  }
  String cmd = request->getParam("cmd")->value();
  cmd.trim();
  if (cmd.length() == 0) {
    sendJsonError(request, 400, "empty command");
    return;
  }
  if (cmd.length() >= WEBUI_CMD_MAXLEN) {
    sendJsonError(request, 400, "command too long");
    return;
  }
  for (unsigned int i = 0; i < cmd.length(); i++) {
    unsigned char c = (unsigned char)cmd.charAt(i);
    if (c < 0x20 || c == 0x7F) {
      sendJsonError(request, 400, "control characters not allowed");
      return;
    }
  }
  uint32_t dur = request->hasParam("dur")
                   ? (uint32_t)request->getParam("dur")->value().toInt()
                   : 15000;

  String lower = cmd;
  lower.toLowerCase();

  if (lower == "reboot") {
    DynamicJsonDocument doc(256);
    doc["ok"] = true;
    doc["kind"] = 0;
    doc["label"] = "reboot";
    doc["dur_ms"] = 0;
    doc["output"] = "Rebooting...";
    String out;
    serializeJson(doc, out);
    pending_reboot_at = millis() + 600;
    request->send(200, "application/json", out);
    return;
  }

  String label;
  uint8_t kind = classifyCommand(cmd, label);
  bool is_stop = (lower == "stopscan" || lower.startsWith("stopscan "));

  if (kind != 0) {
    if (isBusy()) {
      sendJsonError(request, 409, "Another radio operation is running");
      return;
    }
    if (dur == 0) dur = 15000;
    if (dur < 3000) dur = 3000;
    if (dur > 300000) dur = 300000;
    schedulePendingRadio(cmd, dur, cmd.c_str(), kind);

    DynamicJsonDocument doc(512);
    doc["ok"] = true;
    doc["kind"] = kind;
    doc["label"] = cmd;
    doc["dur_ms"] = dur;
    doc["output"] = "(radio command started; output is available on USB serial and /api/console/last)";
    String out;
    serializeJson(doc, out);
    request->send(200, "application/json", out);
    return;
  }

  if (is_stop) {
    uint8_t kind_was = radio_kind;
    bool was_scanning = wifi_scan_obj.scanning();
    pending_radio_queued = 0;
    auto_stop_at = 0;
    radio_started_at = 0;
    radio_duration_ms = 0;
    radio_kind = 0;
    radio_label[0] = '\0';
    if (quick_state == 1 || quick_pending == 1) quick_pending = 2;
    if (kind_was == 1 && was_scanning)
      force_ap_restart_at = millis() + 900;
  }

  if (xSemaphoreTake(console_mutex, pdMS_TO_TICKS(3000)) != pdTRUE) {
    sendJsonError(request, 503, "Console busy");
    return;
  }
  console_seq = console_seq + 1;
  uint32_t id = console_seq;
  if (id == 0) {
    console_seq = console_seq + 1;
    id = console_seq;
  }
  console_wait_id = id;
  xSemaphoreTake(console_done, 0);
  bool queued = queueCommand(cmd, id);
  bool got = false;
  String output;
  if (queued) {
    uint32_t start = millis();
    while ((uint32_t)(millis() - start) < 3000) {
      uint32_t remain = 3000 - (uint32_t)(millis() - start);
      if (remain == 0) break;
      if (xSemaphoreTake(console_done, pdMS_TO_TICKS(remain)) == pdTRUE) {
        if (console_done_id == id) {
          got = true;
          output = console_result;
          break;
        }
      } else {
        break;
      }
    }
  }
  console_wait_id = 0;
  xSemaphoreGive(console_mutex);

  if (!queued) {
    sendJsonError(request, 503, "Command queue full");
    return;
  }
  if (!got) output = "(timeout waiting for command output)";

  DynamicJsonDocument doc(512 + output.length());
  doc["ok"] = true;
  doc["kind"] = 0;
  doc["label"] = cmd;
  doc["dur_ms"] = 0;
  doc["output"] = output;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleConsoleLast(AsyncWebServerRequest* request) {
  String output;
  String cmd;
  uint32_t seq = 0;
  bool ok = false;
  if (xSemaphoreTake(out_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
    output = last_output;
    cmd = last_command;
    seq = last_output_seq;
    ok = true;
    xSemaphoreGive(out_mutex);
  }
  DynamicJsonDocument doc(384 + output.length() + cmd.length());
  doc["ok"] = ok;
  if (ok) {
    doc["seq"] = seq;
    doc["cmd"] = cmd;
    doc["output"] = output;
  } else {
    doc["error"] = "busy";
  }
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleSettingSet(AsyncWebServerRequest* request) {
  if (!request->hasParam("name") || !request->hasParam("enable")) {
    sendJsonError(request, 400, "missing name or enable");
    return;
  }
  String name = request->getParam("name")->value();
  name.trim();
  if (name.length() == 0 || name.length() > 40) {
    sendJsonError(request, 400, "invalid setting name");
    return;
  }
  for (unsigned int i = 0; i < name.length(); i++) {
    char c = name.charAt(i);
    if (!isalnum((unsigned char)c) && c != '_') {
      sendJsonError(request, 400, "invalid setting name");
      return;
    }
  }
  String en = request->getParam("enable")->value();
  en.toLowerCase();
  bool enable = (en == "1" || en == "true" || en == "enable");

  String cmd = "settings -s " + name + (enable ? " enable" : " disable");
  if (!queueCommand(cmd)) {
    sendJsonError(request, 503, "Command queue full");
    return;
  }
  DynamicJsonDocument doc(192);
  doc["ok"] = true;
  doc["name"] = name;
  doc["enable"] = enable;
  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
}

void WebUI::handleReboot(AsyncWebServerRequest* request) {
  DynamicJsonDocument doc(128);
  doc["ok"] = true;
  String out;
  serializeJson(doc, out);
  pending_reboot_at = millis() + 600;
  request->send(200, "application/json", out);
}

#endif
