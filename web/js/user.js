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
