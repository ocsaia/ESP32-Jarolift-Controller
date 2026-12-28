// --------------------------------------
// localization texts
// --------------------------------------
const user_translations = {
  timer: {
    de: "Timer",
    en: "Timer",
  },
  led_setup: {
    de: "LED-Setup-Mode",
    en: "LED-Setup-Mode",
  },
  learn_mode: {
    de: "neuer Anlernmodus",
    en: "new learn mode",
  },
  shutter: {
    de: "Rolladen",
    en: "Shutter",
  },
  serial_nr: {
    de: "Seriennummer",
    en: "serial number",
  },
  set_shade: {
    de: "setze Schatten",
    en: "set shade",
  },
  calibration: {
    de: "Kalibrierung",
    en: "Calibration",
  },
  info_calibration: {
    de: "Misst die volle Fahrzeit einer Richtung. Rollladen zuerst an das andere Ende fahren, dann Start druecken und warten, bis der Rollladen am Endanschlag sichtbar steht - erst dann Fertig druecken. Zu frueh beendet, ist die gespeicherte Fahrzeit zu kurz und jede spaetere Positionierung im gleichen Verhaeltnis falsch.",
    en: "Measures the full travel time of one direction. Move the shutter to the opposite end first, then press start and wait until it has visibly stopped at the end-stop - only then press finish. Finishing early stores a travel time that is too short, and every later positioning is wrong in the same proportion.",
  },
  calib_start_down: {
    de: "Kalibrierung starten - ab",
    en: "start calibration - down",
  },
  calib_start_up: {
    de: "Kalibrierung starten - auf",
    en: "start calibration - up",
  },
  calib_finish: {
    de: "Fertig - Fahrzeit speichern",
    en: "finish - store travel time",
  },
  calib_abort: {
    de: "Abbrechen",
    en: "abort",
  },
  radio_diag: {
    de: "Funk-Diagnose",
    en: "Radio diagnostics",
  },
  info_radio_diag: {
    de: "Zeigt Stufe fuer Stufe, was der Empfaenger aus einer Fernbedienung macht. Einschalten, Fernbedienung druecken, Log lesen: jede Sekunde eine Zeile mit RX-Interrupt, Signalpegel, Flanken, Sync-Impulsen und fertigen Rahmen - sowie begonnenen, aber verlorenen Rahmen. Keine Flanken deuten auf Verdrahtung oder Funkkonfiguration, Flanken ohne Rahmen auf das Timing. Wird nicht gespeichert und schaltet sich nach 10 Minuten selbst ab.",
    en: "Shows, stage by stage, what the receiver makes of a remote. Switch on, press the remote, read the log: one line per second with the RX interrupt, signal level, edges, sync pulses and complete frames - plus frames that were started but lost. No edges at all points to wiring or the radio configuration, edges without frames to timing. Not saved, and switches itself off after 10 minutes.",
  },
  calib_idle: {
    de: "keine Kalibrierung aktiv",
    en: "no calibration running",
  },
  astro_mode: {
    de: "Sonnenstand",
    en: "sun position",
  },
  astro_real: {
    de: "Sonnenauf-/untergang",
    en: "sunrise / sunset",
  },
  astro_civil: {
    de: "buergerliche Daemmerung",
    en: "civil twilight",
  },
  astro_nautical: {
    de: "nautische Daemmerung",
    en: "nautical twilight",
  },
  astro_astronomical: {
    de: "astronomische Daemmerung",
    en: "astronomical twilight",
  },
  astro_horizon: {
    de: "eigener Horizont",
    en: "custom horizon",
  },
  horizon_desc: {
    de: "Verdeckung in Grad - ein Berg oder Gebaeude im Westen laesst die Sonne frueher verschwinden und spaeter erscheinen. Negativ, wenn die Sicht weiter reicht als der echte Horizont.",
    en: "obstruction in degrees - a hill or building to the west makes the sun disappear earlier and appear later. Negative if the view reaches past the true horizon.",
  },
  travel_down: {
    de: "Fahrzeit ab",
    en: "travel time down",
  },
  travel_up: {
    de: "Fahrzeit auf",
    en: "travel time up",
  },
  learn: {
    de: "anlernen",
    en: "learn",
  },
  channel: {
    de: "Kanal",
    en: "Channel",
  },
  info_leanmode: {
    de: "Der neue Lernmodus ist für Empfänger neuer als 2010, die eine Lernsequenz haben, bei der die Tasten UP+DOWN gleichzeitig gedrückt werden und dann die Taste STOP. Die alte Lernmethode für Empfänger, die vor 2010 hergestellt wurden, verwendet eine spezielle LEARN-Taste.",
    en: "new learn mode is for receivers newer than 2010, which have a learning sequence of buttons UP+DOWN pressed simultaneously, then press STOP. the old learn method for receivers manufactured before 2010 uses a special LEARN button.",
  },
  info_serial: {
    de: "Jeder Kanal benötigt eine individuelle Seriennummer. Wenn Sie hier ein neues Seriennummernpräfix eingeben, ändern sich die Seriennummern für alle Kanäle. ACHTUNG: alle Empfänger müssen danach (erneut) eingelernt werden und der Device Counter muss zurückgesetzt werden!",
    en: "Each channel requires an individual serial number. If you enter a new serial number prefix here, the serial numbers for all channels will change. ATTENTION: all receivers must then be learned (again) and the device counter must be reset!",
  },
  info_devcnt: {
    de: "Der Zähler wird zusammen mit jedem Datagramm über den Funk gesendet. Er beginnt bei null und wird bei jedem Datagramm inkrementiert. Jeder empfänger hört die empfangenen Datagramme ab und zeichnet den Zähler des Senders auf. Wenn der Zähler des Senders und des Empfängers zu sehr voneinander abweichen, müssen Sie den Empfänger neu anlernen. Um dies zu vermeiden, wenn Sie einen Dongle austauschen (oder wenn ein Update schief geht), können Sie hier einen Zähler ungleich null eingeben. ACHTUNG: lassen Sie die Finger davon, wenn Sie die Wirkung nicht verstehen, Sie riskieren, dass Sie alle Ihre Empfänger (wieder) neu anlernen müssen!",
    en: "the device counter is send together with every datagram over the radio. beginning with zero, it is incremented on every datagram. each receiver listens to received datagrams and records the sender's device counter. when the sender's and receiver's device counter differ too much, you must re-learn the receiver. to avoid this when replacing a dongle (or when an update goes wrong) you can enter a non-zero device counter here. ATTENTION: don't touch this if you don't understand the effect, you risk to re-learn all your receivers (again)!",
  },
  help: {
    de: "Hilfe",
    en: "Help",
  },
  gpio_restart_info: {
    de: "Änderungen an den GPIO Einstellungen benötigen einen Neustart!",
    en: "Changes to GPIO or Jarolift settings require a restart!",
  },
  gpio_info: {
    de: "Beispiel für einen typischen ESP32",
    en: "example for typical ESP32",
  },
  mqtt_info2: {
    de: "< ../ > ist der Platzhalter für das MQTT Topic welches in den Einstellungen vorgegeben wird.",
    en: "< ../ > is the placeholder for the MQTT topic which is specified in the settings.",
  },
  groups: {
    de: "Gruppen",
    en: "Groups",
  },
  group: {
    de: "Gruppe",
    en: "Group",
  },
  channels: {
    de: "Kanäle",
    en: "Channels",
  },
  name: {
    de: "Name",
    en: "Name",
  },
  mask: {
    de: "Bitmaske",
    en: "Bitmask",
  },
  mask_help: {
    de: "In diesem Feld wird über eine Bitmaske festgelegt, welche Kanäle zu dieser Gruppe gehören.\nDie Bitmaske ist eine 16-Bit-Zahl, wobei das niederwertigste Bit (rechts) den Kanal 1 repräsentiert. \nEin gesetztes Bit bedeutet, dass der Kanal zu dieser Gruppe gehört.\n\nBeispiel: 0000000000010101 bedeutet, dass die Kanäle 1, 3 und 5 zu dieser Gruppe gehören.",
    en: "In this field, a bitmask is used to determine which channels belong to this group.\nThe bitmask is a 16-bit number, with the least significant bit (right) representing channel 1.\nA set bit means that the channel belongs to this group.\n\nExample: 0000000000010101 means that channels 1, 3 and 5 belong to this group.",
  },
  grp_mask_help: {
    de: "Sie können auch ein generisches Gruppenkommando verwenden und die Bitmaske verwenden, um die Rolläden direkt auszuwählen. Die Bitmaske ist eine 16-Bit-Zahl, wobei das niederwertigste Bit (rechts) den Kanal 1 repräsentiert. Ein gesetztes Bit bedeutet, dass der Kanal zu dieser Gruppe gehört.\n\nBeispiel: 0000000000010101 bedeutet, dass die Kanäle 1, 3 und 5 zu dieser Gruppe gehören.\n\nAls Payload können Sie drei verschiedene Formate verwenden, um die gleiche Bitmaske darzustellen:",
    en: "You can also use a generic group command and provide the bitmask to select the shutters directly. The bitmask is a 16-bit number, with the least significant bit (on the right) representing channel 1. A set bit means that the channel belongs to this group.\n\nExample: `0000000000010101` means that channels 1, 3, and 5 belong to this group.\n\nAs payload, you can use three different formats to represent the same bitmask:",
  },
  bitmask_wizard: {
    de: "Auswahl Assistent",
    en: "Selection Wizard",
  },
  general: {
    de: "Allgemein",
    en: "General",
  },
  sunrise: {
    de: "Sonnenaufgang",
    en: "sunrise",
  },
  sundown: {
    de: "Sonnenuntergang",
    en: "sundown",
  },
  cmd_up: {
    de: "Hochfahren",
    en: "up",
  },
  cmd_down: {
    de: "Runterfahren",
    en: "down",
  },
  cmd_shade: {
    de: "Schatten",
    en: "shade",
  },
  timer_type: {
    de: "Zeitgeber",
    en: "Time-Source",
  },
  time: {
    de: "Uhrzeit",
    en: "Time",
  },
  time_HH_MM: {
    de: "Zeit (HH:MM)",
    en: "Time (HH:MM)",
  },
  use_min_time: {
    de: "Frühestens um (HH:MM)",
    en: "Not earlier than (HH:MM)",
  },
  use_max_time: {
    de: "Spätestes um (HH:MM)",
    en: "Not later than (HH:MM)",
  },
  offset_desc: {
    de: "Offset in Minuten (z. B. -15 oder +20)",
    en: "Offset in Minutens (e.g. -15 oder +20)",
  },
  command: {
    de: "Befehl",
    en: "Command",
  },
  weekdays: {
    de: "Wochentage",
    en: "weekdays",
  },
  day_mo: {
    de: "Mo",
    en: "Mo",
  },
  day_tu: {
    de: "Di",
    en: "Tu",
  },
  day_we: {
    de: "Mi",
    en: "We",
  },
  day_th: {
    de: "Do",
    en: "Th",
  },
  day_fr: {
    de: "Fr",
    en: "Fr",
  },
  day_sa: {
    de: "Sa",
    en: "Sa",
  },
  day_su: {
    de: "So",
    en: "Su",
  },
  geo_location: {
    de: "Geografische Lage",
    en: "Geographical location",
  },
  geo_info: {
    de: "Wird benötigt für die Timer Funktion mit Sonnenaufgang und Sonnenuntergang",
    en: "Required for the timer function with sunrise and sunset",
  },
  latitude: {
    de: "Breitengrad",
    en: "Latitude",
  },
  longitude: {
    de: "Längengrad",
    en: "Longitude",
  },
  time_info: {
    de: "Zeitinformationen",
    en: "Time information",
  },
  apply: {
    de: "Übernehmen",
    en: "apply",
  },
  cancel: {
    de: "Abbrechen",
    en: "cancel",
  },
  gpio: {
    de: "GPIO-Zuweisung",
    en: "GPIO-Settings",
  },
  remote: {
    de: "Fernbedienung",
    en: "Remote",
  },
  info_remote_serial: {
    de: "Seriennummer so eintragen, wie das Log sie beim Druecken der Fernbedienung zeigt: aus \"received remote signal | serial: 0x001a4a06\" wird 1a4a06. Hat ein Handsender pro Kanal eine eigene Seriennummer, bekommt jeder Kanal einen eigenen Eintrag. Die Kurzform ohne das letzte Byte (1a4a) wird weiterhin erkannt.",
    en: "Enter the serial number as the log shows it when the remote is pressed: \"received remote signal | serial: 0x001a4a06\" is entered as 1a4a06. A handset with a serial per channel needs one entry per channel. The short form without the last byte (1a4a) is still recognised.",
  },
  remotes: {
    de: "Fernbedienungen",
    en: "Remotes",
  },
  service: {
    de: "Service",
    en: "Service",
  },
  service_cmds: {
    de: "Service-Befehle",
    en: "Service-Commands",
  },
  cmd_rotation: {
    de: "Drehrichtung ändern",
    en: "Change rotation",
  },
  cmd_endpoint_up: {
    de: "Endlage oben",
    en: "Endpoint up",
  },
  cmd_endpoint_down: {
    de: "Endlage unten",
    en: "Endpoint down",
  },
  set: {
    de: "setzen",
    en: "set",
  },
  delete: {
    de: "löschen",
    en: "delete",
  },
  unlearn: {
    de: "ablernen",
    en: "unlearn",
  },
};

document.addEventListener("DOMContentLoaded", function () {
  // call functions on refresh
  loadSimulatedData();
  setupBitmaskDialog();
});

// open bitmask help dialog
function openGrpMaskHelp(button) {
  const dialog = document.getElementById("p12_bitmask_dialog");
  if (dialog) {
    dialog.showModal();
  } else {
    console.error("Dialog mit ID 'p12_bitmask_dialog' wurde nicht gefunden.");
  }
}

// close bitmask help dialog
function closeGrpMaskHelp() {
  const dialog = document.getElementById("p12_bitmask_dialog");
  if (dialog) {
    dialog.close();
  } else {
    console.error("Dialog mit ID 'p12_bitmask_dialog' wurde nicht gefunden.");
  }
}

function setupBitmaskDialog() {
  const bitmaskDialog = document.getElementById("bitmask_dialog");
  const applyButton = document.getElementById("apply_bitmask");
  const closeButton = document.getElementById("close_bitmask_dialog");

  let currentInput = null; // reference to existing input

  // open the dialog for the source input field
  document.querySelectorAll(".bitmask-input").forEach((input) => {
    input.addEventListener("click", () => {
      currentInput = input;

      // Parse the bitmask as a mutable variable
      let bitmask = parseInt(input.value || "0", 2);

      // Set checkboxes based on actual bitmask
      for (let i = 0; i < 16; i++) {
        const checkbox = document.getElementById(`channel-${i}`);
        if (checkbox) {
          // Check the visibility of the checkbox
          const isVisible = checkbox.parentElement.style.display !== "none";

          // Set checkbox state only if visible
          checkbox.checked = isVisible && (bitmask & (1 << i)) !== 0;

          // Clear bit if the checkbox is not visible
          if (!isVisible) {
            bitmask &= ~(1 << i);
          }
        }
      }

      // Safely update the input value with the sanitized bitmask
      if (currentInput && !Object.isFrozen(currentInput)) {
        currentInput.value = bitmask.toString(2).padStart(16, "0");
      }

      bitmaskDialog.showModal();
    });
  });

  // apply checkboxes and close the dialog
  applyButton.addEventListener("click", () => {
    let bitmask = 0;
    for (let i = 0; i < 16; i++) {
      const checkbox = document.getElementById(`channel-${i}`);
      if (checkbox && checkbox.checked) {
        bitmask |= 1 << i;
      }
    }

    if (currentInput) {
      currentInput.value = bitmask.toString(2).padStart(16, "0");
    }

    bitmaskDialog.close();
  });

  // close the dialog without changes
  closeButton.addEventListener("click", () => {
    bitmaskDialog.close();
  });
}

async function loadSimulatedData() {
  if (!isGitHubPages()) {
    return; // Kein Simulationsmodus, wenn nicht auf GitHub Pages
  }

  console.log("GitHub Pages erkannt – Simulationsdaten werden geladen.");

  try {
    const response = await fetch("sim.json");
    if (!response.ok)
      throw new Error("Fehler beim Abrufen der Simulationsdaten");

    const simData = await response.json();
    updateJSON(simData); // Aktualisiert die UI mit den Simulationsdaten
  } catch (error) {
    console.error("Fehler beim Laden von sim.json:", error);
  }
}

// The custom horizon angle only means anything for the ASTRO_HORIZON mode, so
// its input follows the mode selector.
function toggleHorizonInput(selectElement) {
  const matches = selectElement.id.match(/\d+/g);
  const timerId = matches[matches.length - 1];
  const horizonInput = document.getElementById(`horizonInput${timerId}`);

  if (!horizonInput) {
    console.error(`horizonInput${timerId} not found`);
    return;
  }
  // value 4 == ASTRO_HORIZON
  horizonInput.style.display = selectElement.value === "4" ? "block" : "none";
}

function updateUIcallbackSelect(elementId, value) {
  const element = document.getElementById(elementId);
  if (element) {
    // Rufe toggleTimeInputs nur auf, wenn data-toggle="timeInputs" gesetzt ist
    if (element.dataset.toggle === "timeInputs") {
      toggleTimeInputs(element);
      toggleTimeInputsMinMax(element);
    }
    // the mode selector has no data-toggle, so it is matched by id: the stored
    // value has to reach the horizon input on load, not only on a user change
    if (/^cfg_timer_\d+_astro_mode$/.test(elementId)) {
      toggleHorizonInput(element);
    }
  }
}

function toggleTimeInputsMinMax(selectElement) {

  const matches = selectElement.id.match(/\d+/g);
  const timerId = matches[matches.length - 1];
  const minMaxTimeSettings = document.getElementById(
    `timer${timerId}-minmaxtime-settings`
  );

  //  value: 0 == hide
  if (selectElement.value === "0") {
    minMaxTimeSettings.style.display = "none";
  }
  // otherwise show
  else {
    minMaxTimeSettings.style.display = "block";
  }
}

function toggleTimeInputs(selectElement) {
  
  toggleTimeInputsMinMax(selectElement);
  
  const matches = selectElement.id.match(/\d+/g);
  const timerId = matches[matches.length - 1];
  const timeInput = document.getElementById(`timeInput${timerId}`);
  const offsetInput = document.getElementById(`offsetInput${timerId}`);

  if (!timeInput || !offsetInput) {
    console.error("Eines der Elemente nicht gefunden!");
    return;
  }
  //  value:0 == fixed Time
  if (selectElement.value === "0") {
    timeInput.style.display = "block";
    offsetInput.style.display = "none";
  } else {
    timeInput.style.display = "none";
    offsetInput.style.display = "block";
  }
}

// Heartbeat tolerance. EspWebUI's lib.js (v0.0.4) closes the WebSocket and shows
// the "no connection" bar after 5 s without a heartbeat, but the firmware sends
// one every 3 s from loop() - 2 s of slack. One shutter command blocks loop()
// for longer than that (SHADE transmits for about 2.3 s, unlearn runs about
// 5 s), and so does a short stall on a weak WiFi link, so the bar kept showing
// on a healthy controller. 15 s covers the longest loop() block the 10 s task
// watchdog lets through, plus one heartbeat interval; a controller that is
// really gone is reported 10 s later than before.
//
// This replaces the library's function of the same name: user.js loads after
// lib.js, and the later top-level function declaration wins. lib.js calls it by
// name from ws.onopen and on every heartbeat, and its WebSocket is only opened
// on DOMContentLoaded, after both scripts have run. If EspWebUI renames the
// function or the two variables below, this silently stops applying - check it
// when the library is upgraded.
const HEARTBEAT_TIMEOUT_MS = 15000;

function resetHeartbeat() {
  clearTimeout(heartbeatTimeout);
  heartbeatTimeout = setTimeout(() => {
    console.warn("No heartbeat received, reconnecting...");
    ws.close();
    showReloadBar();
  }, HEARTBEAT_TIMEOUT_MS);
}

