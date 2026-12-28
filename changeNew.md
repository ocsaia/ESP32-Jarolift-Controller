# v1.9.0-ocsaia.4

## changes since v1.9.0-ocsaia.3

- [FIX] A firmware upload from the WebUI that stops half-way no longer leaves
  the controller stuck with its watchdog off and the WebUI frozen: after 30 s
  without data the upload is given up and the failure dialog opens, and the
  next upload works without a restart. (IMPROVEMENT-PLAN.md D15)

## changes since v1.9.0-ocsaia.2

Connection stability. ocsaia.2 lost its MQTT session about 37 times a day while
the WiFi link stayed up; these address the causes found in the code. Their
effect still has to be measured on the device.

- [FIX] MQTT keepalive 10 s -> 30 s. The broker dropped the session, and Home
  Assistant marked every entity unavailable, after 15 s of lost frames; it now
  waits 45 s. A controller that really goes away shows as unavailable 30 s
  later than before. (IMPROVEMENT-PLAN.md D10)
- [FIX] A WiFi reconnect no longer drops a fresh association before DHCP has
  assigned an address; the retry backoff restarts once it has. (D11)
- [FIX] No more false "connect attempt did not resolve, forcing disconnect"
  after an ordinary MQTT disconnect. (D12)
- [NEW] The device log says why a connection ended: MQTT reason, session
  length and whether the network link was up; the WiFi driver's reason code.
  (D13)
- [FIX] WebUI: the "no connection" bar now waits 15 s for a heartbeat instead
  of 5 s, so a shutter command no longer triggers it. (D14)

## changes since v1.9.0-ocsaia.1

- [FIX] WiFi joins the strongest AP of the SSID instead of the first one it finds
  (IMPROVEMENT-PLAN.md D9, #49)

Fork of dewenni/ESP32-Jarolift-Controller, based on upstream v1.9.0. What this
fork changed, and which of it is verified on hardware, is in
IMPROVEMENT-PLAN.md. The notes below are upstream's, for the release this fork
started from.

## what's new

### Service Commands

there is a new WebUI Page with service commands like:

- set shade
- set/delete upper end point
- set/delete lower end point

### remote signals (update)

The MQTT message for remote signals has been updated. The information about which shutter is controlled can be seen in the two variables `chBin` and `chDec`. `chBin` shows the used shutter as a 16-bit binary value, while `chDec` shows the same information as a decimal value for easier automation.

```json
topic:      ../status/remote/<serial-number>
payload:    {
              "name":   "<alias-name>", 
              "cmd":    "<UP, DOWN, STOP, SHADE>",
              "chBin":  "<channel-binary>",
              "chDec":  "<channel-decimal>"
            }
```

## changelog

- [FIX] bugfix github ota asset check #40, #45
- [FEATURE] service page with new service commands
- [FEATURE] new "unlearn" command in shutter settings
- [CHANGE] "set shade" was moved from settings to service page
- [CHANGE] MQTT messages for remote signals have been updated
- [CHANGE] internal redesign in JaroliftController-Lib
- [UPDATE] dewenni/EspWebUI @ 0.0.4
