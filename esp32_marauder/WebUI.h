#pragma once

#ifndef WebUI_h
#define WebUI_h

#include "configs.h"

#ifdef HAS_WEBUI

#include "ESPAsyncWebServer.h"
#include <AsyncTCP.h>
#include <WiFi.h>
#include <LinkedList.h>

// Access point hosted by the ESP32-C3 Super Mini.
#define WEBUI_AP_SSID "Marauder-C3"
#define WEBUI_AP_PASS "marauder123"
#define WEBUI_PORT 80

#define WEBUI_CMD_MAXLEN 160
#define WEBUI_CMD_QUEUE_LEN 12

enum WebUISnapshot : uint8_t {
  SNAP_NONE = 0,
  SNAP_STATUS,
  SNAP_APS,
  SNAP_STATIONS,
  SNAP_SSIDS,
  SNAP_BLE,
  SNAP_PROBES
};

struct WebUICmdItem {
  char cmd[WEBUI_CMD_MAXLEN];
  uint32_t id;
};

class WebUI {
  private:
    AsyncWebServer server{WEBUI_PORT};
    QueueHandle_t cmd_queue = NULL;
    SemaphoreHandle_t snap_mutex = NULL;
    SemaphoreHandle_t snap_done = NULL;
    SemaphoreHandle_t quick_mutex = NULL;
    SemaphoreHandle_t op_mutex = NULL;
    SemaphoreHandle_t out_mutex = NULL;
    SemaphoreHandle_t console_mutex = NULL;
    SemaphoreHandle_t console_done = NULL;

    // Request-driven snapshot: HTTP handlers ask the main loop to build the
    // JSON so all Marauder list access happens on the main task. The request
    // packs a request id (upper bits) and snapshot kind (low 4 bits) into a
    // single 32-bit value so it can be read/written atomically.
    volatile uint32_t snap_request = 0;
    volatile uint32_t snap_done_id = 0;
    uint32_t snap_next_id = 0;
    String snap_result;

    // Quick Wi-Fi discovery (Arduino scanNetworks, keeps the AP online)
    volatile uint8_t quick_pending = 0; // 1 start, 2 stop
    volatile uint8_t quick_state = 0;   // 0 idle, 1 scanning, 2 done
    String quick_json;

    // Radio operations (scans / attacks) with automatic stop + AP restore
    volatile uint32_t auto_stop_at = 0;
    volatile uint32_t radio_started_at = 0;
    volatile uint32_t radio_duration_ms = 0;
    volatile uint8_t radio_kind = 0; // 0 none, 1 Wi-Fi (AP drops), 2 BLE
    volatile uint32_t force_ap_restart_at = 0;
    bool ap_stack_ready = false;
    uint32_t last_ap_log_at = 0;
    char radio_label[48] = {0};

    // Delayed start so the HTTP response can leave before the AP goes down
    char pending_radio_cmd[WEBUI_CMD_MAXLEN] = {0};
    volatile uint32_t pending_radio_at = 0;
    volatile uint8_t pending_radio_queued = 0;

    volatile uint32_t pending_reboot_at = 0;

    // Structured operations executed on the main loop
    volatile int pending_channel = 0;
    volatile uint8_t pending_ssid_add = 0;
    char pending_ssid_name[65] = {0};
    volatile uint8_t pending_clear_ble = 0;
    volatile uint8_t pending_clear_probes = 0;

    // Console
    volatile uint32_t console_seq = 0;
    volatile uint32_t console_wait_id = 0;
    volatile uint32_t console_done_id = 0;
    String console_result;

    // Last executed command output
    String last_output;
    uint32_t last_output_seq = 0;
    char last_command[WEBUI_CMD_MAXLEN] = {0};

    // Cached target counts (computed on the main task, read by HTTP handlers)
    volatile uint16_t cached_sel_aps = 0;
    volatile uint16_t cached_sel_sta = 0;
    volatile uint16_t cached_ssid_count = 0;
    uint32_t last_target_count_at = 0;

    // Loop rate + LED
    uint32_t loop_count = 0;
    uint32_t loop_hz = 0;
    uint32_t last_loop_hz_calc = 0;
    bool led_on = false;
    bool led_idle_set = false;
    uint32_t last_led_toggle = 0;

    bool isBusy();
    void forceApRestart();
    bool queueCommand(const String &cmd, uint32_t id = 0);
    void scheduleRadio(uint32_t dur_ms, const char *label, uint8_t kind);
    void schedulePendingRadio(const String &cmd, uint32_t dur_ms, const char *label, uint8_t kind);
    void storeOutput(const String &out, const char *cmd);
    void buildSnapshot(uint8_t kind);
    void sendSnapshot(AsyncWebServerRequest *request, uint8_t kind);
    void runPendingOps();
    void refreshTargetCounts();
    void handleQuickScan(uint32_t now);
    void updateLed(uint32_t now);

    void handleRoot(AsyncWebServerRequest *request);
    void handleAction(AsyncWebServerRequest *request);
    void handleRadioStop(AsyncWebServerRequest *request);
    void handleQuickStart(AsyncWebServerRequest *request);
    void handleQuickStop(AsyncWebServerRequest *request);
    void handleQuickList(AsyncWebServerRequest *request);
    void handleSelect(AsyncWebServerRequest *request);
    void handleSsidAdd(AsyncWebServerRequest *request);
    void handleSsidGen(AsyncWebServerRequest *request);
    void handleSsidRemove(AsyncWebServerRequest *request);
    void handleSsidClear(AsyncWebServerRequest *request);
    void handleChannel(AsyncWebServerRequest *request);
    void handleClear(AsyncWebServerRequest *request);
    void handleConsoleRun(AsyncWebServerRequest *request);
    void handleConsoleLast(AsyncWebServerRequest *request);
    void handleSettingSet(AsyncWebServerRequest *request);
    void handleReboot(AsyncWebServerRequest *request);

  public:
    void begin();
    void loop();
};

#endif
#endif
