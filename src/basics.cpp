#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"

#include <ETH.h>
#include <SPI.h>
#include <basics.h>

#ifndef ETH_PHY_TYPE
#define ETH_PHY_TYPE ETH_PHY_W5500
#define ETH_PHY_ADDR 1
#endif

/* P R O T O T Y P E S ********************************************************/
void ntpSetup();
void setupOTA();
void setup_wifi();

/* D E C L A R A T I O N S ****************************************************/
s_wifi wifi; // global WiFi Informations
s_eth eth;   // global ETH Informations
SPIClass *SPI_2;
s_espInfo espInfo;

static muTimer wifiReconnectTimer = muTimer(); // timer for reconnect delay
// Both owned by loop(): checkWiFi() is the only reader and writer.
static unsigned long wifiRetryDelay = WIFI_RECONNECT;
static uint32_t wifiAwaitingIpSinceMs = 0; // when checkWiFi() first saw an association without an address
static bool wifiAwaitingIp = false;
// What onWiFiStationDisconnected() records for reportWiFiDisconnects() to log.
// The callback runs in the Arduino event task and must not log - ESP_LOGx
// writes the shared log ring and the telnet stream, which belong to loop() - so
// it counts under this spinlock instead. Same pattern as cmdQueue.cpp.
static portMUX_TYPE wifiEventMux = portMUX_INITIALIZER_UNLOCKED;
// volatile: read outside the critical section as a cheap "anything new?" test
static volatile uint32_t wifiDisconnectCount = 0;
static volatile uint32_t wifiLostIpCount = 0;
static uint8_t wifiDisconnectReason = 0; // wifi_err_reason_t of the last disconnect

static const char *TAG = "SETUP"; // LOG TAG

/**
 * *******************************************************************
 * @brief   Setup for NTP Server
 * @param   none
 * @return  none
 * *******************************************************************/
void ntpSetup() {
  configTime(0, 0,
             config.ntp.server); // 0, 0 because we will use TZ in the next line
  setenv("TZ", config.ntp.tz,
         1); // Set environment variable with your time zone
  tzset();
}

/**
 * *******************************************************************
 * @brief   callback function if WiFi is connected to configured AP
 * @param   none
 * @return  none
 * *******************************************************************/
void onWiFiStationConnected(WiFiEvent_t event, WiFiEventInfo_t info) {
  // The backoff is not reset here any more but in checkWiFi(), once the station
  // has an address - see the comment there.
  ESP_LOGI(TAG, "Connected to AP successfully!");
}

/**
 * *******************************************************************
 * @brief   callback function if WiFi is disconnected from configured AP
 * @param   none
 * @return  none
 * *******************************************************************/
void onWiFiStationDisconnected(WiFiEvent_t event, WiFiEventInfo_t info) {
  wifi.connected = false;

  // Logged by reportWiFiDisconnects() in loop(), with the reason code the
  // driver gives. It used to log a bare "WiFi-Disconnected" from here, which
  // said nothing about why - and the core's own line with the reason is not
  // compiled into this firmware.
  portENTER_CRITICAL(&wifiEventMux);
  if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    wifiDisconnectReason = info.wifi_sta_disconnected.reason;
    wifiDisconnectCount++;
  } else {
    wifiLostIpCount++;
  }
  portEXIT_CRITICAL(&wifiEventMux);
}

/**
 * *******************************************************************
 * @brief   log what onWiFiStationDisconnected() recorded, from loop()
 * @details The reason code is what tells the cases apart - for example
 *          200 BEACON_TIMEOUT (the AP stopped being heard), 201 NO_AP_FOUND,
 *          8 ASSOC_LEAVE (this side disconnected; a retry while associated
 *          does that). During an outage the core keeps retrying on its own,
 *          and every failed try is one event - about every 20 s in the device
 *          log.
 * @param   none
 * @return  none
 * *******************************************************************/
static void reportWiFiDisconnects() {
  if (wifiDisconnectCount == 0 && wifiLostIpCount == 0) {
    return;
  }

  portENTER_CRITICAL(&wifiEventMux);
  uint32_t count = wifiDisconnectCount;
  uint32_t lostIp = wifiLostIpCount;
  uint8_t reason = wifiDisconnectReason;
  wifiDisconnectCount = 0;
  wifiLostIpCount = 0;
  portEXIT_CRITICAL(&wifiEventMux);

  if (count == 1) {
    ESP_LOGI(TAG, "WiFi-Disconnected, reason %u (%s)", reason, WiFi.STA.disconnectReasonName((wifi_err_reason_t)reason));
  } else if (count > 1) {
    ESP_LOGI(TAG, "WiFi-Disconnected %lu times, last reason %u (%s)", (unsigned long)count, reason,
             WiFi.STA.disconnectReasonName((wifi_err_reason_t)reason));
  }
  if (lostIp != 0) {
    ESP_LOGI(TAG, "WiFi lost its IP address");
  }
}

/**
 * *******************************************************************
 * @brief   callback function if WiFi is connected and client got IP
 * @param   none
 * @return  none
 * *******************************************************************/
void onWiFiGotIP(WiFiEvent_t event, WiFiEventInfo_t info) {
  ESP_LOGI(TAG, "WiFi connected");
  snprintf(wifi.ipAddress, sizeof(wifi.ipAddress), "%s", WiFi.localIP().toString().c_str());
  ESP_LOGI(TAG, "IP address: %s", wifi.ipAddress);
  wifi.connected = true;
}

/**
 * *******************************************************************
 * @brief   start a station connection to the configured network
 * @param   none
 * @return  none
 * *******************************************************************/
static void beginWiFiStation() {
  // Join the strongest AP of the SSID, not the first one found. The default
  // WIFI_FAST_SCAN stops at the first match while walking the channels upwards,
  // so in a multi-AP network the device joins whichever AP sits on the lowest
  // channel it can still hear - here an AP one floor away at -83 dBm instead of
  // the one in the same room - and an ESP32 station never roams away again.
  // A full scan costs about 2 s per (re)connect, which is irrelevant at the
  // backoff intervals checkWiFi() uses. The sort method already defaults to
  // signal strength; it is set explicitly because it only applies to the full
  // scan and the two belong together.
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.begin(config.wifi.ssid, config.wifi.password);
}

/**
 * *******************************************************************
 * @brief   check WiFi connection and automatic reconnect
 * @param   none
 * @return  none
 * *******************************************************************/
void checkWiFi() {

  // first, so a disconnect is logged before the retry it causes
  reportWiFiDisconnects();

  // Ethernet is also not connected - so we need to establish WiFi
  bool linkDown = !wifi.connected && !eth.connected;

  // The backoff restarts once the station has an address. It used to restart
  // on association, in onWiFiStationConnected(), and that threw away the very
  // connection it was rewarding: the timer below still measured from the
  // previous attempt, so an association that came more than 30 s after it found
  // the freshly reset delay already elapsed, and the next loop() pass called
  // WiFi.begin() - associated, but before DHCP had finished. Arduino-ESP32 3.x
  // disconnects an associated station before it connects again, so the link
  // went straight back down and only the attempt after that, on a fresh timer,
  // stuck. The device log showed it on every recovery from a longer outage:
  // "Connected to AP successfully!" and one second later "WiFi-Disconnected".
  if (!linkDown) {
    wifiRetryDelay = WIFI_RECONNECT;
  }

  // Associated without an address yet means DHCP is running, and a retry now
  // would tear the association down for the reason above. With the reset fixed
  // this is still reachable - an association that lands just before the timer
  // runs out. WiFi.STA.connected() is the association bit the core keeps in its
  // event group, so it is safe to read from loop(). The grace is bounded: an
  // association that never gets an address, or one that lost it (LOST_IP), is
  // still retried. The timer below is not evaluated during the grace, so it only
  // starts counting once the grace is over - a lost lease is retried after
  // WIFI_DHCP_GRACE plus the backoff, 45 s, where it used to be 30 s.
  bool awaitingIp = linkDown && WiFi.STA.connected();
  if (awaitingIp && !wifiAwaitingIp) {
    wifiAwaitingIpSinceMs = millis();
  }
  wifiAwaitingIp = awaitingIp;
  if (awaitingIp && (millis() - wifiAwaitingIpSinceMs) < WIFI_DHCP_GRACE) {
    return;
  }

  if (wifiReconnectTimer.delayOnTrigger(linkDown, wifiRetryDelay)) {
    wifiReconnectTimer.delayReset();

    // B2: this used to give up after five attempts and reboot. A router that is
    // down for longer than two and a half minutes therefore restarted the
    // controller every two and a half minutes, forever - and a rebooting device
    // cannot be driven from the WebUI or run its timers either, so the reboot
    // made an outage strictly worse than riding it out. Retry without a limit
    // instead, backing off so a long outage costs almost nothing.
    WiFi.mode(WIFI_STA);
    beginWiFiStation();
    WiFi.hostname(config.wifi.hostname);
    MDNS.begin(config.wifi.hostname);

    // exponential backoff, capped - the cap is what keeps a device that comes
    // back hours later from waiting hours more before it notices
    if (wifiRetryDelay < WIFI_RECONNECT_MAX) {
      wifiRetryDelay *= 2;
      if (wifiRetryDelay > WIFI_RECONNECT_MAX) {
        wifiRetryDelay = WIFI_RECONNECT_MAX;
      }
    }

    // Logged after the doubling. It used to print the delay that had just run
    // out, which read as the wait for the next attempt and was one step short.
    ESP_LOGI(TAG, "WiFi Mode STA - Trying connect to: %s (next retry in %lu s)", config.wifi.ssid, wifiRetryDelay / 1000UL);
  }
}

/**
 * *******************************************************************
 * @brief   Setup for general WiFi Function
 * @param   none
 * @return  none
 * *******************************************************************/
void setupWiFi() {

  if (setupMode) {
    // start Accesspoint for initial setup
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
    WiFi.softAP("ESP32-Jarolift");
    ESP_LOGI(TAG, "WiFi Mode: AccessPoint SSID: ESP32-Jarolift / IP: http://192.168.4.1");
  } else if (config.wifi.enable) {

    // setup callback function
    WiFi.onEvent(onWiFiStationConnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_CONNECTED);
    WiFi.onEvent(onWiFiGotIP, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_GOT_IP);
    // B1: onWiFiStationDisconnected() existed but was never registered, so
    // wifi.connected latched true after the first association and nothing below
    // ever saw the link go away. LOST_IP matters too: an association can survive
    // a DHCP lease that does not, and without an address the device is just as
    // unreachable.
    WiFi.onEvent(onWiFiStationDisconnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
    WiFi.onEvent(onWiFiStationDisconnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_LOST_IP);

    // manual IP-Settings
    if (config.wifi.static_ip) {
      WiFi.config(IPAddress(config.wifi.ipaddress), IPAddress(config.wifi.gateway), IPAddress(config.wifi.subnet), IPAddress(config.wifi.dns));
    }

    // connect to configured wifi AP
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    beginWiFiStation();
    WiFi.hostname(config.wifi.hostname);
    MDNS.begin(config.wifi.hostname);
    ESP_LOGI(TAG, "WiFi Mode STA - Trying connect to: %s", config.wifi.ssid);
  }
}

void onEthEvent(arduino_event_id_t event, arduino_event_info_t info) {
  switch (event) {
  case ARDUINO_EVENT_ETH_START:
    ESP_LOGI(TAG, "ETH Started");
    // set eth hostname here
    ETH.setHostname(config.eth.hostname);
    break;
  case ARDUINO_EVENT_ETH_CONNECTED:
    ESP_LOGI(TAG, "ETH Connected");
    break;
  case ARDUINO_EVENT_ETH_GOT_IP:
    eth.connected = true;
    snprintf(eth.ipAddress, sizeof(eth.ipAddress), "%s", ETH.localIP().toString().c_str());
    ESP_LOGI(TAG, "ETH Got IP: '%s'", eth.ipAddress);
    break;
  case ARDUINO_EVENT_ETH_LOST_IP:
    ESP_LOGI(TAG, "ETH Lost IP");
    eth.connected = false;
    break;
  case ARDUINO_EVENT_ETH_DISCONNECTED:
    ESP_LOGI(TAG, "ETH Disconnected");
    eth.connected = false;
    break;
  case ARDUINO_EVENT_ETH_STOP:
    ESP_LOGI(TAG, "ETH Stopped");
    eth.connected = false;
    break;
  default:
    break;
  }
}

/**
 * *******************************************************************
 * @brief   Setup for general Ethernet Function
 * @param   none
 * @return  none
 * *******************************************************************/
void setupETH() {

  pinMode(config.eth.gpio_irq, OUTPUT);
  pinMode(config.eth.gpio_rst, OUTPUT);

  Network.onEvent(onEthEvent);

  // Global SPI is used for CC1101 -> use second class and GPIO for Ethernet
  SPI_2 = new SPIClass(HSPI);
  SPI_2->begin(config.eth.gpio_sck, config.eth.gpio_miso, config.eth.gpio_mosi);
  SPI_2->setFrequency(SPI_MASTER_FREQ_8M);
  ETH.begin(ETH_PHY_TYPE, ETH_PHY_ADDR, config.eth.gpio_cs, config.eth.gpio_irq, config.eth.gpio_rst, *SPI_2);

  if (config.eth.static_ip) {
    ETH.config(IPAddress(config.eth.ipaddress), IPAddress(config.eth.gateway), IPAddress(config.eth.subnet), IPAddress(config.eth.dns));
  }
}

/**
 * *******************************************************************
 * @brief   Call all basic Setup functions at once
 * @param   none
 * @return  none
 * *******************************************************************/
void basicSetup() {

  // check internal restart reason
  EspSysUtil::RestartReason::readLocal();

  // WiFi
  setupWiFi();

  // Ethernet
  if (config.eth.enable) {
    setupETH();
  }

  // NTP
  ntpSetup();

  /* Print chip information */
  esp_chip_info_t chip_info;
  esp_chip_info(&chip_info);

  switch (chip_info.model) {
  case CHIP_ESP32:
    ESP_LOGI(TAG, "ESP-ChipSeries: ESP32");
    snprintf(espInfo.chipSeries, sizeof(espInfo.chipSeries), "ESP32");
    espInfo.supported = true;
    break;
  case CHIP_ESP32S2:
    ESP_LOGI(TAG, "ESP-ChipSeries: ESP32-S2");
    snprintf(espInfo.chipSeries, sizeof(espInfo.chipSeries), "ESP32-S2");
    espInfo.supported = true;
    break;
  case CHIP_ESP32S3:
    ESP_LOGI(TAG, "ESP-ChipSeries: ESP32-S3");
    snprintf(espInfo.chipSeries, sizeof(espInfo.chipSeries), "ESP32-S3");
    espInfo.supported = true;
    break;
  case CHIP_ESP32C2:
    ESP_LOGI(TAG, "ESP-ChipSeries: ESP32-C2");
    snprintf(espInfo.chipSeries, sizeof(espInfo.chipSeries), "ESP32-C2");
    espInfo.supported = false;
    break;
  case CHIP_ESP32C3:
    ESP_LOGI(TAG, "ESP-ChipSeries: ESP32-C3");
    snprintf(espInfo.chipSeries, sizeof(espInfo.chipSeries), "ESP32-C3");
    espInfo.supported = true;
    break;
  case CHIP_ESP32C6:
    ESP_LOGI(TAG, "ESP-ChipSeries: ESP32-C6");
    snprintf(espInfo.chipSeries, sizeof(espInfo.chipSeries), "ESP32-C6");
    espInfo.supported = false;
    break;
  case CHIP_ESP32H2:
    ESP_LOGI(TAG, "ESP-ChipSeries: ESP32-H2");
    snprintf(espInfo.chipSeries, sizeof(espInfo.chipSeries), "ESP32-H2");
    espInfo.supported = false;
    break;
  case CHIP_ESP32P4:
    ESP_LOGI(TAG, "ESP-ChipSeries: ESP32-P4");
    snprintf(espInfo.chipSeries, sizeof(espInfo.chipSeries), "ESP32-P4");
    espInfo.supported = false;
    break;
  case CHIP_ESP32C61:
    ESP_LOGI(TAG, "ESP-ChipSeries: ESP32-C61");
    snprintf(espInfo.chipSeries, sizeof(espInfo.chipSeries), "ESP32-C61");
    espInfo.supported = false;
    break;
  default:
    ESP_LOGI(TAG, "ESP-ChipSeries: Unknown");
    break;
  }

  snprintf(espInfo.chipModel, sizeof(espInfo.chipModel), "%s", ESP.getChipModel());
  ESP_LOGI(TAG, "ESP-ChipModel: %s", espInfo.chipModel);

  sniprintf(espInfo.chipRev, sizeof(espInfo.chipRev), "%d", ESP.getChipRevision());
  ESP_LOGI(TAG, "ESP-ChipRevision: %s", espInfo.chipRev);

  snprintf(espInfo.chipMhz, sizeof(espInfo.chipMhz), "%lu", ESP.getCpuFreqMHz());
  ESP_LOGI(TAG, "ESP-CpuFreq: %s", espInfo.chipMhz);

  snprintf(espInfo.flashSize, sizeof(espInfo.flashSize), "%s", EspStrUtil::formatBytes(ESP.getFlashChipSize()));
  ESP_LOGI(TAG, "ESP-FlashChipSize: %s", espInfo.flashSize);
}

/**
 * *******************************************************************
 * @brief   refresh Network Information
 * @param   none
 * @return  none
 * *******************************************************************/
void refreshNetworkInfo() {

  if (wifi.connected) {
    // check  RSSI
    wifi.rssi = WiFi.RSSI();

    // dBm to Quality:
    if (wifi.rssi <= -100)
      wifi.signal = 0;
    else if (wifi.rssi >= -50)
      wifi.signal = 100;
    else
      wifi.signal = 2 * (wifi.rssi + 100);
  } else {
    wifi.rssi = 0;
    wifi.signal = 0;
  }

  if (eth.connected) {
    eth.fullDuplex = ETH.fullDuplex();
    eth.linkUp = ETH.linkUp();
    eth.linkSpeed = ETH.linkSpeed();
  } else {
    eth.fullDuplex = false;
    eth.linkUp = false;
    eth.linkSpeed = 0;
  }
}

/**
 * *******************************************************************
 * @brief   Send WiFi Information in JSON format via MQTT
 * @param   none
 * @return  none
 * *******************************************************************/
void sendWiFiInfo() {

  JsonDocument wifiJSON;

  refreshNetworkInfo();

  if (wifi.connected) {
    wifiJSON["status"] = wifi.connected ? "connected" : "disconnected";
    wifiJSON["rssi"] = wifi.rssi;
    wifiJSON["signal"] = wifi.signal;
    wifiJSON["ip"] = wifi.ipAddress;
    wifiJSON["date_time"] = EspStrUtil::getDateTimeString();
  } else {
    wifiJSON["status"] = "disconnected";
    wifiJSON["rssi"] = "--";
    wifiJSON["signal"] = "--";
    wifiJSON["ip"] = "--";
    wifiJSON["date_time"] = EspStrUtil::getDateTimeString();
  }

  char sendWififJSON[255];
  serializeJson(wifiJSON, sendWififJSON);
  mqttPublish(addTopic("/wifi"), sendWififJSON, false);

  // No availability publish here: this runs every ten seconds from
  // messageCyclic(), and the retained birth message belongs once per connection
  // in onMqttConnect(), opposite the retained last will.
}

/**
 * *******************************************************************
 * @brief   Send WiFi Information in JSON format via MQTT
 * @param   none
 * @return  none
 * *******************************************************************/
void sendETHInfo() {

  refreshNetworkInfo();

  JsonDocument ethJSON;
  ethJSON["ip"] = eth.ipAddress;
  ethJSON["status"] = eth.connected ? "connected" : "disconnected";
  ethJSON["link_up"] = eth.linkUp ? "active" : "inactive";
  ethJSON["link_speed"] = eth.linkSpeed;
  ethJSON["full_duplex"] = eth.linkUp ? "full-duplex" : "---";
  ethJSON["date_time"] = EspStrUtil::getDateTimeString();

  char sendEthJSON[255];
  serializeJson(ethJSON, sendEthJSON);
  mqttPublish(addTopic("/eth"), sendEthJSON, false);

  // see the note in sendWiFiInfo() - availability is published on connect only
}

/**
 * *******************************************************************
 * @brief   build sysinfo structure and send it via mqtt
 * @param   none
 * @return  none
 * *******************************************************************/
void sendSysInfo() {

  // Uptime and restart reason
  char uptimeStr[64];
  getUptime(uptimeStr, sizeof(uptimeStr));
  // ESP Heap and Flash usage
  char heap[10];
  snprintf(heap, sizeof(heap), "%.1f %%", (float)(ESP.getHeapSize() - ESP.getFreeHeap()) * 100 / ESP.getHeapSize());
  char flash[10];
  snprintf(flash, sizeof(flash), "%.1f %%", (float)ESP.getSketchSize() * 100 / ESP.getFreeSketchSpace());

  JsonDocument sysInfoJSON;
  sysInfoJSON["uptime"] = uptimeStr;
  sysInfoJSON["restart_reason"].set((char *)EspSysUtil::RestartReason::get());
  sysInfoJSON["heap"] = heap;
  sysInfoJSON["flash"] = flash;
  sysInfoJSON["sw_version"] = VERSION;
  char sendInfoJSON[255] = {'\0'};
  serializeJson(sysInfoJSON, sendInfoJSON);
  mqttPublish(addTopic("/sysinfo"), sendInfoJSON, false);
}

/**
 * *******************************************************************
 * @brief   generate uptime message
 * @param   buffer
 * @param   bufferSize
 * @return  none
 * *******************************************************************/
void getUptime(char *buffer, size_t bufferSize) {
  // All three callers run in the loop() task - sendSysInfo() via messageCyclic(),
  // updateSystemInfoElements() via webUICyclic(), cmdInfo() via cyclicTelnet(),
  // all called from loop() in main.cpp - so the static wrap state needs no
  // synchronisation. Keep it that way.
  static uint32_t previousMillis = 0;
  static uint32_t wrapCounter = 0;

  uint32_t currentMillis = millis();
  if (currentMillis < previousMillis) {
    // millis() wrapped around
    wrapCounter++;
  }
  previousMillis = currentMillis;

  // Rebuild the total in milliseconds and divide once. The old code added
  // (2^32 - 1) / 1000 = 4294967 whole seconds per wrap, but millis() counts
  // 2^32 ms = 4294967.296 s, so every wrap silently lost 296 ms and the error
  // accumulated: the reported uptime fell further behind reality with each
  // 49.7 day period the device stayed up.
  uint64_t totalSeconds = ((static_cast<uint64_t>(wrapCounter) << 32) + currentMillis) / 1000ULL;

  unsigned long days = totalSeconds / 86400;
  unsigned long hours = (totalSeconds % 86400) / 3600;
  unsigned long minutes = (totalSeconds % 3600) / 60;
  unsigned long seconds = totalSeconds % 60;

  // use snprintf to format the output
  if (days > 0) {
    snprintf(buffer, bufferSize, "%lud %02luh %02lum %02lus", days, hours, minutes, seconds);
  } else if (hours > 0) {
    snprintf(buffer, bufferSize, "%02luh %02lum %02lus", hours, minutes, seconds);
  } else {
    snprintf(buffer, bufferSize, "%lum %lus", minutes, seconds);
  }
}