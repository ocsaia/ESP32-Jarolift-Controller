# Improvement Plan

Working backlog for this fork. Every item was verified against the code at
`067f0ad` (upstream `dewenni/main`, v1.9.0) — line references point there.

Legend:
- **status** `open` = present in upstream and not fixed anywhere
- **status** `port` = already fixed in `Banabas/ESP32-Jarolift-PositionController`,
  must be **re-implemented by hand** (that fork has no common git history with
  upstream, so `cherry-pick` / `rebase` / `merge` are not possible)
- **status** `done` = landed on this fork, on the branch named below

## Progress

Phase 1a (build hygiene + ported fixes) is complete. Every commit builds clean
for `esp32` with zero warnings from project sources.

| Branch | Items |
|--------|-------|
| `chore/dependency-pins` | E1 |
| `chore/release-artifacts-opt-in` | E3 |
| `fix/rx-at-boot` | C1 |
| `fix/learn-mode-switch` | C2 |
| `fix/format-string-vulnerability` | C3, E2 |
| `fix/timer-minmax-clamp` | C4 |
| `fix/config-load-robustness` | C5, C6, C7 |
| `fix/dusk2dawn-include-case` | C8 |
| `docs/claude-md-and-plan` | E4 |

The two `chore/` branches are the shared base for the rest: nothing builds
without E1, and E3 stops development builds from destroying the committed
release artifacts.

Phase 1b landed: **A1, A2, A3, B1-B5, B7, D1-D7, F3, F5** plus the Minor list, on
these branches - `fix/telnet-command-validation`, `fix/webui-cleanups`,
`fix/minor-correctness`, `fix/radio-hardening`, `fix/network-resilience`,
`feat/small-features`, `fix/ha-discovery`, `fix/cross-task-command-queue`, `fix/mqtt-robustness`,
`fix/ha-retained-discovery`. Every one builds warning-free for
esp32; the 16 MB target builds too.

`fix/cross-task-command-queue` (A2, A3, B4) carries a caveat the others do
not: its three adversarial reviewers were lost to a spend limit and the retries
were cancelled to stay inside it, so it was reviewed by hand instead - one pair
of eyes rather than four. The commit message lists exactly what was and was not
verified. It is the change to re-review first if anything on this branch
misbehaves.

### Still open, and why

| Item | Why it did not land |
|------|---------------------|
| **F4** | Partly done, and the rest is not possible. The abort risk it was blocked on is fixed - the dump is bounded now - but the ring cannot grow: 320 lines overflows the esp32s2's `dram0_0_seg` by 1128 bytes. Raising it would mean dropping that target or making the size target-dependent, and it would spend the S2's entire remaining static headroom on log history. True chunking, which would let the browser show a longer history, still needs an append command in EspWebUI on both the firmware and the client side - the client clears its output on every `add_log` - so it means forking or contributing to that library. |

### New findings from review, not yet fixed

- **The MQTT stall check can strand a TCP handshake** (found reviewing
  `fix/mqtt-stall-check`, present since the check was added). AsyncTCP 3.3.6
  only assigns `_pcb` in `_connected()`. While the handshake is still in flight
  the lwIP pcb already carries the client as its callback argument, but
  `close(true)` sees no `_pcb`, closes nothing and runs no callback. The forced
  disconnect only resets AsyncMqttClient's state, the next `connect()` opens a
  second pcb on the same `AsyncClient`, and when the first one finally fails its
  error callback clears whatever `_pcb` is current. That can orphan the new
  session and log a false disconnect. It takes a SYN that is neither answered
  nor refused for 70 s or more, e.g. a broker host that is powered off.
  The likely fix is at the source: AsyncMqttClient::connect() ignores the return
  value of `AsyncClient::connect()`. Going back to DISCONNECTED and calling
  `onDisconnect` when it returns false would make the stall check unnecessary.
  That is a vendored-library change and needs its own branch.
- `mqttRetryDelay` is doubled in `loop()` and reset by `onMqttConnect()` on the
  AsyncTCP task without a lock. A CONNACK that lands between the read and the
  write loses the reset, and the next backoff starts high. The window is
  microseconds. Older than the branches above.
- ~~`AsyncMqttClient::setWill()` stores the bare topic pointer~~ - fixed on
  `fix/mqtt-robustness`.
- `lib_deps` pulls AsyncTCP twice (3.5.0 transitively via ESPAsyncWebServer,
  plus the pinned 3.3.6). **Checked: not a defect.** Only one object is ever
  compiled - `.pio/build/esp32/libc09/AsyncTCP@3.3.6/AsyncTCP.cpp.o` - so the
  pinned version is the one that links and the 3.5.0 copy is an unused
  download.
- `__detachInterrupt()` in the Arduino core has no pin bounds check - already
  guarded on this branch, but worth knowing before any other detach is added.

Phase 2, in progress.

**F1 core landed** on `feat/position-tracking`: the tracker, the immediate stop
path, the notify hooks including physical remotes, the MQTT `set_position`
contract and the Home Assistant position model - which also resolved **B6**.
Breaking: the position convention is inverted to 0 = closed, 100 = open.

**Calibration landed** on `feat/position-calibration`, with MQTT commands so a
channel can be measured without the WebUI:

    <base>/cmd/shutter/<n>/calibrate  <-  down | up | finish | abort

**F1 is complete.** The WebUI landed on `feat/position-webui`: a position slider
per channel on the control page, and a calibration card on the service page that
acts on the shutter already selected there.

Correction to an earlier note in this file: WebUI work does **not** regenerate
`include/gzip_*.h`. EspWebUI's build script writes its output into the library's
own include directory under `.pio/`, which is not tracked. The tracked artefacts
that do change are `web/output/index.html` and `web/output/user.js`.

Those dead `include/gzip_*.h` files have been deleted. Two of them shared a name
with a header EspWebUI generates, so it was worth checking which one the build
actually used: deleting all five leaves the firmware byte-identical after a
clean rebuild, which proves the library's copies were always the ones compiled
and no stale page was ever served.

The tracker and the calibration are covered by 27 native unit tests (see
CLAUDE.md for how to run them). The first run of the tracker suite found two
real defects; the calibration suite passed first time, having been written
against the lessons of that round.

**F2 in progress.**

- Native tests for the existing timer logic landed on `test/timer-logic`, and
  verified three fixes that until then were only compile-checked: the polar
  day/night handling, the min/max clamp and the DST reasoning.
- **Twilight modes** landed on `feat/twilight-modes`: civil, nautical and
  astronomical, plus a custom horizon angle for a view blocked by a hill or a
  building. Config version 3 -> 4; a missing key reads as 0, which is the
  previous behaviour, so no migration step is needed.

- **Timer count 6 -> 24** landed on `feat/more-timers`, with the page and the
  twilight selector. Per-channel scheduling did not need a schema change: every
  timer already carries a 16 bit channel mask, so the capability was there and
  only the capacity was missing. The per-channel/per-group schema the other fork
  uses was considered and rejected - it buys no capability, spends ~2.5 kB of RAM
  on slots that stay empty, and needs a migration.

**F2 is complete.** The weekend override was considered and deliberately skipped:
every timer already has independent per-day flags with checkboxes in the UI, so
a different weekend schedule is two timers - weekdays on one, Saturday and
Sunday on the other - and there are twenty-four slots. Building it in would cost
about 336 bytes of RAM and a second, near-identical set of controls in each of
the twenty-four blocks, for convenience rather than capability. The real
downside of the two-timer approach is that the channel mask and command have to
be set in both places; if that becomes annoying in practice the decision is
worth revisiting.

`scripts/gen_timer_blocks.py` regenerates the timer page from its first block.
It verifies the substitution against every block that already exists before
writing anything, so a token that is still hard-coded aborts the run instead of
producing twenty-four subtly broken copies. Edit block 0, then run it.

**Phase 3 - infrastructure.** Three things the code itself cannot provide:

- **CI** (E5) runs on every pull request: the native tests, then a build of
  esp32, esp32s2, esp32s3, esp32s3_16mb and esp32c3 with a check that project
  sources stay warning-free. esp32c3 builds green there, which is what proves
  the local `as.exe` failure is an environment problem rather than a source one.
- **`main` is protected** (E6) by the `main: PR only` ruleset: pull request
  required, `Tests and firmware` must pass, force pushes and deletion blocked,
  bypass list empty. Required approvals is deliberately **0** - GitHub does not
  let an author approve their own pull request, so any higher number would
  deadlock a single-maintainer fork. The rule applies to the agent too.
- **Configuration persistence is tested** (E7): 14 native tests covering the
  save/load round trip and every upgrade path from V2. The round trip is a byte
  compare of the whole struct, so a field written under one key and read back
  under another cannot pass. Verified by mutation - four deliberate breaks in
  config.cpp were each caught, including a dropped `TIMER_COUNT` bound that the
  sanitizers reported at the exact source line.
- **The MQTT command dispatch is tested** (E8): 30 native tests over
  `mqttHandleCommand()`, the surface Home Assistant actually drives. Two of them
  exist to hold down the aliasing invariant the source warns about - `addTopic()`
  returns one static buffer, so the shutter prefix is destroyed when the group
  prefix is built, and only the order of the four lines makes it correct.
  Verified by mutation: performing exactly the tidy-up the comment forbids makes
  every shutter topic stop matching, and the suite says so immediately.

  Two dead branches turned up while writing them, and have since been brought
  back to life. `checkJaroCmd()` returned -1 both for a topic belonging to some
  other handler and for one naming a channel the firmware does not have, so
  `/cmd/shutter/17` answered "unknown topic" and the "invalid channel" branch
  could never run. It now reports the two separately. The subtle part is that
  `/cmd/group/up` shares the `/cmd/group/` prefix and must keep reading as "not
  mine", so only a suffix that is *entirely* a number counts as an index -
  both halves of that guard have a test that fails without them.
- **The WebUI simulator is published** to
  <https://ocsaia.github.io/ESP32-Jarolift-Controller/> from the `gh-pages`
  branch. It is driven by `sim.json` with no radio and no MQTT, so it proves
  nothing about runtime behaviour - but it is the only way to look at the
  interface without flashing a device, and everything Phase 2 added to the pages
  was until then compile-checked only.

**Phase 4 - verified on hardware.** Everything above this line was reasoning,
compiling and tests. On 2026-09-07 the live controller - an ESP-WROOM-32
(ESP32-D0WD-V3) on a CH340 board, 4 MB, base serial 0 - was flashed over serial
and driven for real. What follows are measurements, not estimates.

*Upgrading.* The device came from v1.9.0 with a **V2** config. It migrated to V5
on the first boot with nothing lost: base serial, master keys, all sixteen
channel names, all sixteen remotes, six groups and every subsystem section came
back byte-identical, confirmed by diffing a config export taken before the flash
against one taken after. The NVS rolling counter (5368) survived, as the
partition layout predicted it would. The encrypted WiFi and MQTT passwords
round-tripped unchanged, which the native tests could not check - their
EspStrUtil stand-in is not AES.

*F1 works.* First real measurements, on a single shutter:

| | |
|---|---|
| DOWN travel | 26 356 ms |
| UP travel | 27 015 ms |
| timed stop fired | **46, 47, 47 ms** after its deadline, three runs |
| position error, plain move | 0.4 % |
| position error, retargeted mid-flight | 0.62 % |
| MQTT message to radio | ~470 ms, of which ~234 ms is the transmission |

The arithmetic was exact every time: 100 % -> 50 % planned 13 178 ms against a
measured 26 356 ms travel, and an UP leg correctly used the UP travel time
rather than the DOWN one. A mid-flight retarget moved the deadline without
restarting the motor, which is the failure the native tests caught before any of
this ran.

The 46-47 ms is the loop() jitter, and it is worth keeping as a reference: it is
that small only because shutterPosCyclic() runs every pass rather than on a
timer. Anyone restructuring loop() can measure against it.

*Two findings that only hardware could produce.*

- **UP_FACTOR is far too pessimistic here.** The fallback for a channel
  calibrated in one direction only assumes UP is 20 % slower than DOWN
  (`12/10`). Measured on this installation: **2.5 %**. The fallback would
  predict 31 627 ms against 27 015 actual, a 17 % error, so a single 50 %
  positioning would overshoot by more than two seconds. This is one shutter and
  the constant has not been changed on the strength of it - but it is the only
  real number anyone has, and it says the "calibrate one direction" path is
  much weaker on this hardware than the constant implies.
- **A retarget quantises to whole percent.** `estimatePos()` divides in
  integers, so each mid-flight retarget banks a position up to 1 % off and the
  error accumulates over repeated retargets. One retarget cost 0.62 %. A run to
  either end-stop re-anchors it, and at 26 s of travel 1 % is 264 ms, so this is
  documentation rather than a defect.

*Still unverified, and why.* The watchdog margin - a 234 ms transmission never
approaches the 10 s limit, so nothing has yet exercised the fix; it needs a long
service command or a group command whose timed stops land in one pass. The
remote-press path needs a wall remote pressed with the broker stopped. The
command queue under a Home Assistant restart with retained commands, and the
retained-discovery cleanup, are both untouched.

*v1.9.0-ocsaia.1 on the device.* `442e3ee` was flashed afterwards and checked
on 2026-09-26. The "Serialnumber invalid!" error bar is gone from a device whose
base serial is 0, so the false alarm reported at the very start of this work is
resolved rather than explained away. The version dialog shows
`v1.9.0-ocsaia.1`, and "check version" against the fork answers "error" with no
Update button - this fork publishes no releases, so the update path now has
nowhere to go, which is the point. That "error" is rendered as a link but
carries no href, neither in the page source nor from the failure branch, so it
leads nowhere either. The invalid-channel message from the same batch is still
unchecked; a publish to `<base>/cmd/shutter/17` should now answer
"invalid channel" on `<base>/message`.

*Wall remotes did not reach Home Assistant - resolved.* Reported as HA keeping
one direction disabled: a shutter raised with a wall remote still showed as
closed, because HA only ever heard about moves it had issued itself.

The first reading was that nothing was received at all, and the RX path was
checked against upstream on that basis without finding a cause. The runtime
radio diagnostics settled it on 2026-09-26, and reception was never the
problem. The chip read back as configured (RX state, IOCFG2 0x0D, PKTCTRL0 0x32,
ASK/OOK, IRQ armed); at rest GDO2 carried 1500-5500 noise edges a second with
RSSI around -95 dBm and no frames; with the channel 7 remote held, RSSI rose to
about -38 dBm and two to three frames a second decoded as
`serial: 0x001a4a06 | cmd: UP | channel: ... 01000000`. The earlier empty log
was most likely the WebUI log page, which only reloads on its refresh button.

The fault was the lookup. mqttSendRemote() compared `serial >> 8` with the
table, at most 20 bits for a 28-bit KeeLoq serial, while the table held the
serial exactly as the log prints it - `1a4a06`, 21 bits. Nothing could match,
every press was reported as an unknown remote, and the tracker was never told.
The handset turns out to carry a serial per channel (`0x1a4a00` + channel),
which the prefix scheme would have folded onto a single entry even if it had
been entered that way. The lookup now tries the full serial first and
upstream's prefix second (`src/remoteMatch.cpp`, native tests in
`test/test_remote`), and the settings page says which form to enter. The first
review of this table had suggested filling the gap at row 0 with `1a4a00`
without noticing that the whole pattern could not match.

Fixing the lookup alone would have exposed a second problem: a held button
repeats its frame several times a second, and each frame re-based the tracker's
estimate - banked in whole percent every time, and with an unknown start the
end-stop timer restarted on every frame. The tracker is now told once per press
(same serial, same function, frames less than a second apart), and a long STOP
that the radio library turns into SHADE stays one press, so the STOP frames
after it cannot overwrite the shade position just published.

Flashed and tried on the device the same day, with the result reported as
working: a wall-remote press now reaches Home Assistant. No log of that run
was captured, so the once-per-press behaviour itself is covered by the tests
rather than by an observed trace.

Seen in the same capture, not yet acted on:

- ~~**Frames are taken at 65 pulses**~~ - fixed. processRxData() accepted
  65..75 and, with loop() running freely, took every frame the moment it
  reached 65 - but this remote sends 73 (sync, 32 hop, 28 serial, 4 function,
  8 group bits), so the group byte, the high byte of the channel mask, was read
  from the cleared buffer behind it: `11111111`, `00000000` and `00000001` for
  the same button. Upstream has the same fault. A frame is now taken from the
  live buffer only when it is whole (73 pulses). Waiting cannot lose a frame
  that really is shorter: the only point at which a frame is known to have
  ended is the ISR discarding it, and it now parks a complete frame
  (sync + 65..75 pulses) in a one-frame slot instead - which also rescues a full
  frame loop() did not reach in time, so `lost=` now means the slot was still
  occupied. A group byte that was not captured whole reads as 0, not as 0xFF
  (`FrameDecoder.h`, tests in `test/test_decode`). With the mask reliable again,
  long-press runs are keyed on all of it, so channels 9-16 of a single-serial
  handset are separate buttons.

  That first version got one thing wrong, and the device showed it at once:
  every genuine frame arrived as 72 pulses, parked, never 73. The receiver sees
  the transmitter's line inverted - the 3880 us sync is the transmitter's 380 us
  preamble high plus its 3500 us pause - and each bit is stored when its low
  half ends. The low half of the last bit, the top group bit, runs into the
  16 ms gap before the next frame and is never stored. So "whole = 73" made the
  group byte read 0 for every real frame: right for channel 7 by accident,
  wrong for channels 9-15. The seven paired group bits are now read from 72
  pulses, and the eighth from its high half, which does arrive one slot past
  the last stored pulse - 400 us is a 1, 800 us a 0. The ISR clears that slot
  whenever it stores a pulse, so a half that never came reads as absent rather
  than as a previous frame's leftover. The same timing may be why upstream
  accepted a range rather than one length - the group byte it then read from
  index 72 was never there.

  Confirmed on the device: the channel 7 remote reports
  `00000000 01000000`, and a channel 12 remote (serial `0x1a4a0b`) reports
  `00001000 00000000` - bit 11, channel 12, from the paired group bits that
  used to decode as noise. The eighth bit's recovery from its high half is
  covered by the tests only; this installation has no channel 16. The same
  capture rejected another misaligned frame: `0x349417` is `0x1a4a0b` shifted
  left by one bit with a 1 carried in, at 73 pulses - the only 73-pulse frames
  seen so far have all been misaligned ones.
- ~~**No integrity check**~~ - fixed, and it turned out to matter more than it
  looked. After the loop() stall was removed, frames decoded at eight to nine a
  second against eight to nine sync pulses, and `lost` fell from three to five
  a second to about zero. But one five second hold of UP then told the tracker
  UP four times: damaged frames - `serial: 0x0034940c | cmd: 0x0` among them -
  landed inside the press, each looked like a different remote, and the
  genuine frame after it counted as a new press. 0x34940c is the real serial
  0x1a4a06 shifted left by exactly one bit: the pulse decoder read the frame one
  position out of step, which also turns UP into function 0x0. A frame is now
  dropped unless its function is one a Jarolift transmitter sends and the
  decrypted word carries the serial's low byte, where this firmware's own
  transmit side puts it (`FrameCheck.h`). The second check is what matters: a
  misaligned UP from a serial with its top bit set reads as 0x1, a legitimate
  learn code, and only the serial byte catches it. Tests in `test/test_frame`
  run real KeeLoq end to end and reproduce the logged misalignment exactly.
  The remote-side word layout is inferred from the transmit side and the
  receiver's existing channel decoding rather than observed directly; the
  diagnostics count rejected frames as `bad=`, so a wrong inference would show
  as frames arriving and every one of them rejected.
  Confirmed on the device: one six-second hold of UP, 44 frames taken, 42
  accepted and 2 rejected, one `received remote signal` line and one tracker
  notification. The inference holds for real remote frames - had it been
  wrong, all 44 would have been rejected.
- ~~**Half the frames are lost**~~ - fixed. After every decoded frame loop()
  spent about 280 ms in an SCAL strobe, `delay(50)`, `enterRx()` and
  `delay(200)`; complete frames arrived and were overwritten meanwhile
  (`lost=3..5` a second), and everything else in loop() - the tracker's timed
  stops included - waited behind it. The block never recalibrated anything:
  SCAL is an IDLE-state strobe and was sent in RX; the synthesizer is
  calibrated on the IDLE-to-RX transition at boot (MCSM0.FS_AUTOCAL = 1). It is
  gone. Two things leaned on it: SHADE detection counted eleven STOP frames,
  which only meant three seconds at that stall rate and is now a three-second
  hold time (`ShadeDetector.h`, tests in `test/test_shade`); and the stall
  throttled the log and the status telegram, which now go out once per press,
  repeats at debug level only. The same review found SHADE runs keyed on the
  whole channel mask, whose high byte is decoded before it arrives and changes
  between frames of one press - so a held STOP could miss its SHADE. Runs were
  keyed on the low byte until frames were taken whole; with the high byte
  reliable again they use the full mask. A three-second STOP has not been tried
  on the device yet.

Found earlier while reading the RX path, recorded rather than acted on:

- Every CC1101 register access costs 10 ms (`wait_Miso()` is `delay(10)`).
  Now in CLAUDE.md.
- The carrier is 433.945 MHz (`FREQ0 = 0xB0`), not Jarolift's 433.92. The
  channel filter is about 271 kHz wide (`MDMCFG4 = 0x69`), so 25 kHz is well
  inside it - and frames decode, so it is not a fault.
- `getRssi()` added the 74 dB offset on both branches, so anything stronger
  than -74 dBm read as weaker than the noise floor. Corrected with the
  diagnostics, its first consumer.

*Runtime radio diagnostics.* Off at every boot, never persisted, switched from
the service page or with `radio diag on|off` over telnet; it switches itself
off after ten minutes so a forgotten switch cannot flood the 200-line log.
Switching on logs a read-back of the receiver - IRQ armed, GDO2 level, MARCSTATE,
IOCFG2 and PKTCTRL0 against their expected values, modulation, carrier and
filter bandwidth - and then one line per second of ISR counters. `radio status`
prints the same read-back on demand without disturbing the counters. The ISR
counts unconditionally; it is a few increments per edge, cheaper than a branch
on whether anyone is listening.

Its lines are kept inside the roughly 92 characters a WebUI log entry leaves
for the message once the date and the level/tag prefix are in
(`LOG_MESSAGE_BUDGET`): the per-second line lists `bad`, `lost`, `part` and
`ovf` only when they are not zero, and the on-demand counters are two lines.
The first version lost the tail of its counters line exactly that way; on the
device the two lines now come out whole. Worth knowing when debugging with it:
the diagnostics switch themselves off, but the log level is part of the config
and survives a restart - set it back to INFO afterwards.

*Open: WebUI "no connection".* Seen on 2026-09-26 between 17:34 and 17:36:
four WebSocket disconnects in three minutes, with DEBUG logging and the radio
diagnostics on. One was followed a second later by the device itself logging
`WiFi-Disconnected`; the link measured -71 dBm (58 %) with the controller on
the desk. ESPAsyncWebServer closes a client once 32 messages are queued for it
(`closeWhenFull`, on by default), which a stalled link reaches, and the log
refresh sends up to 16 KB in a single message - so a weak link and a full
DEBUG log together can plausibly do it. A later two-minute window had none,
and the user had not seen it before; whether the page had been reloaded
after each flash is not known. Not
attributed to the firmware; being watched with INFO logging and the page
reloaded after each flash. If it persists, turning `closeWhenFull` off would
drop stale messages instead of the client - a mitigation, not a cause.

*Open design question.* SHADE does not update the tracker on either path - the
remote handler and processJaroCommands() both publish POS_SHADE to MQTT and
leave the estimate where it was. Home Assistant then shows 10 % while the
tracker believes something else, and the next position command computes from the
wrong base. The shade point is stored in the receiver and the controller cannot
know where it is, so the choice is between settling the estimate at POS_SHADE
and marking it unknown so the next move has to reach an end-stop first. Neither
is obviously right, which is why it is written down rather than fixed.

---

## A. Crash / memory corruption (P0)

None of these are fixed in the Banabas fork — verified byte-identical there.
These are the likely causes of unexplained reboots.

### A1 — RX ISR overruns the pulse buffer · `open`

`lib/JaroliftController/JaroliftController.cpp:368-402`, buffer declared in
`JaroliftController.h:94-97` (`kPulseBufferSize = 216`).

`pbWrite_` is incremented with no bound check in both branches:

```cpp
lowBuf_[pbWrite_] = lowVal;  pbWrite_++;   // HIGH edge
hiBuf_[pbWrite_]  = highVal;               // LOW edge
```

The only reset is `currentMicros - timeout > 3500`, but every accepted pulse
refreshes `timeout`. Any 433 MHz burst with >216 edges in the 300–1000 µs range
spaced closer than 3.5 ms writes past both buffers into `pbWrite_`, `rxSerial_`,
`rxFunction_`, `initOK_`, `rxDataReady_` and `cc1101_`. A valid Jarolift frame is
~73 pulses, so the headroom is small for a shared ISM band.

Fix: clamp `pbWrite_` (`if (pbWrite_ >= kPulseBufferSize) { pbWrite_ = 0; return; }`)
in both branches, and snapshot the buffers under `portENTER_CRITICAL` before
decoding in `processRxData()`.

Verify: feed a long noise burst (or a second 433 MHz transmitter) and confirm no
reset; assert `pbWrite_ < kPulseBufferSize` in a debug build.

### A2 — `mqttCmdQueue` is used from two tasks without synchronisation · `open`

Producer `addMqttCmd()` `src/mqtt.cpp:34-49` runs in the **AsyncTCP task**
(via `onMqttMessage`); consumer `processMqttMessage()` `src/mqtt.cpp:325,433`
runs in `loop()`. `std::queue`/`std::deque` is not thread-safe — concurrent
push/pop corrupts the heap. Reproducible by a retained-message burst on
HA restart.

Fix: replace with a FreeRTOS queue (preferred), or guard every access with a
mutex. See **B4** — the same primitive should serve the WebUI path.

### A3 — Uninitialised payload buffer · `port`

`src/mqtt.cpp:100-105`:

```cpp
if (payload == NULL)                      { msgCpy.payload[0] = '\0'; }
else if (len > 0 && len < PAYLOAD_LEN)    { memcpy(...); msgCpy.payload[len] = '\0'; }
// no else -> len == 0 or len >= 512 leaves the stack buffer uninitialised
```

`len == 0` is the normal way to clear a retained topic, so this is hit in normal
operation. Add the missing `else`. Fragmented messages (`index`/`total`) are also
unhandled.

---

## B. Functional bugs (P1)

### B1 — WiFi disconnect event is never registered · `open`

`onWiFiStationDisconnected()` exists at `src/basics.cpp:60` but only
`STA_CONNECTED` and `GOT_IP` are bound at `src/basics.cpp:125-126`. So
`wifi.connected` stays `true` forever after the first connect: the UI reports
"connected" with no link, `checkWiFi()` never reconnects, and `mqttCyclic()`
keeps seeing a live link — which drives **B2**.

### B2 — WiFi/MQTT outage reboots the device in a loop · `open`

`src/basics.cpp:99-104` (5 × 30 s) and `src/mqtt.cpp:231-236` (5 × 10 s) call
`ESP.restart()`. `mqtt_retry` only resets on a successful connect, so a broker
outage reboots the controller roughly every 50 s indefinitely, and the shutters
are uncontrollable while it boots. Replace with unbounded retry and exponential
backoff (10 s → 5 min cap); never reboot a working device because a network peer
is down.

### B3 — Telnet passes channel `-1` into array indexing · `open`

`src/telnet.cpp:193-214` and `222-244`: `int channel = -1;` stays `-1` when no
number is given, then `jaroCmd(CMD_UP, channel - 1)` → `uint8_t` 254 →
`discLowArr_[254]` out of bounds; `cmdGroup` does `config.jaro.grp_mask[-1]`.
Reachable by typing `shutter up` / `group up`.

Fix in both places, **and** add the missing bounds check to
`JaroliftController::cmdChannel()` / `cmdGroup()` so the library defends itself.

### B4 — WebUI callback is a single slot shared across tasks · `open`

`src/webUI.cpp:26-28, 86-90, 119-122`. The AsyncTCP task writes
`webCallbackElementID` / `webCallbackValue` / `webCallbackAvailable`; `loop()`
processes **one** event per iteration. A settings form that sends several changed
fields in one burst loses all but the last — worse while `loop()` sits inside a
multi-second radio command. The flags are not `volatile`/atomic either.

Fix: FreeRTOS queue (same primitive as **A2**).

Note: this is the likely mechanism behind the `remote_serial[0]` field that never
stuck on the live device.

### B5 — SHADE position feedback is inverted · `open`

`src/jarolift.cpp:216-243`: `CMD_SET_SHADE` (teach the shade position) publishes
`POS_SHADE`, while `CMD_SHADE` (drive to it) publishes nothing. The group path
(`CMD_GRP_SHADE`) and the remote path (`function == 0x3`) both publish, so single
SHADE is the outlier.

> Superseded if **F1** (position control) is taken — that replaces the fixed
> 0/90/100 scheme entirely. Do not fix twice.

### B6 — HA discovery sets `optimistic: true` while also publishing state · `open`

`src/mqttDiscovery.cpp:129-145`. With `optimistic` on, Home Assistant ignores
`stat_t`, so everything `mqttSendPosition()` publishes is discarded. Also
`POS_SHADE = 90` matches neither `state_open="0"` nor `state_closed="100"`.
Either drop `optimistic` and use the state properly, or stop publishing position.

> Same supersession note as **B5**.

### B7 — Discovery configs are published without `retain` · `open`

`src/mqttDiscovery.cpp:177`. If HA restarts while the ESP is offline, every
entity disappears. The `homeassistant/status` subscription only partly
compensates. HA convention is retained discovery configs.

---

## C. Fixes to port from the Banabas fork

Already written and shipped there; small enough to re-implement by hand.

| # | Item | Upstream location | Fork release | status |
|---|------|-------------------|--------------|--------|
| C1 | `enterRx()` missing at end of `begin()` — receiver stays in IDLE, so remote reception is dead until the first transmission. Identical to upstream **PR #61**. | `JaroliftController.cpp:879` | v1.21.4 | `done` |
| C2 | `learn_mode` forced back to `true` by a copy/paste leftover from the log-level code (`== 0` → `= 4` on a `bool`), **and** `setLegacyLearnMode()` never called, so the WebUI switch reached nothing. | `src/config.cpp:346,638`; `src/jarolift.cpp:193` | v1.21.4 | `done` |
| C3 | Format-string vulnerability: 12 WebUI fields pass user text as the `printf` format (a `%` in a WiFi password corrupts/crashes), plus one in `basics.cpp`. | `src/webUIcallback.cpp:53,56,59,65,68,71,74,82,106,109,112,115`; `src/basics.cpp:276` | v1.21.0 | `done` |
| C4 | Timer min/max clamp: `uint8_t` holding `getHour()`'s `-1` becomes 255 and `>= 0` is always true; the minute clamp is applied separately from the hour, so 05:30 with min 07:15 yields 07:30. | `src/timer.cpp:171-191` | v1.20/1.21 | `done` |
| C5 | MQTT password can stay as raw ciphertext when decryption fails after a partial config read → permanent auth failure → reconnect/reboot loop (feeds **B2**). | `src/config.cpp:512` area | v1.21.0 | `done` |
| C6 | GPIO duplicate-pin check off-by-one: `usedCount < MAX_GPIO - 1` never records the 20th pin. | `src/config.cpp:70` | v1.21.0 | `done` |
| C7 | Duplicate `eth.ipaddress` read in `configLoadFromFile()`. | `src/config.cpp:~500` | v1.20.0 | `done` |
| C8 | `Dusk2Dawn` includes `<Math.h>` instead of `<math.h>` — build fails on case-sensitive filesystems (Linux/CI). Hidden on Windows. | `lib/Dusk2Dawn/Dusk2Dawn.cpp:8`, `.h:11` | v1.21.4 | `done` |

---

## D. Robustness (P2)

| # | Item | Location |
|---|------|----------|
| D1 | `steadyCount_` is `unsigned int` and starts at 0; the first non-STOP frame decrements it to `0xFFFFFFFF`, so remote SHADE detection needs 12 consecutive STOPs to recover. Also never decays and is not per-remote. | `JaroliftController.cpp:831-837` |
| D2 | `remoteCallback` invoked without a null check; `begin()` enables the interrupt before `setRemoteCallback()` runs. | `JaroliftController.cpp:845` |
| D3 | No `detachInterrupt` around TX — the RX ISR jitters the bit-banged `delayMicroseconds` timing. `loop()` re-`attachInterrupt`s repeatedly; `detachInterrupt` appears nowhere in the codebase. | `JaroliftController.cpp:879,900` |
| D4 | NVS opened/closed per command plus a pointless `delay(100)` per write; `cmdUnlearn` spends ~800 ms just waiting. Keep one `nvs_handle` and the counter in RAM. | `JaroliftController.cpp:103-146` |
| D5 | `jaroCmdReInit()` runs a full `jaroliftSetup()` (EEPROM, `cc1101.init()`, another `attachInterrupt`) on every key/serial field change — three fields means three full re-inits. | `src/webUIcallback.cpp:205-218` |
| D6 | Unbounded `sprintf` into 256-byte topic buffers; `jsonString[1024]` can truncate a discovery payload silently so the entity never appears. | `src/mqttDiscovery.cpp:72,78,112,137,177` |
| D7 | `GithubRelease` leaked on every repeated "check version" click when an update is available. | `src/webUIupdates.cpp:303-315` |

### Minor items · re-verified against this branch, not `067f0ad`

| Item | Location | status |
|------|----------|--------|
| Dead `if (position < 0)` on a `uint8_t` parameter | `src/jarolift.cpp:29` | `done` |
| 64-byte topic buffer against a 128-byte configured topic. There are **two**, not one: `mqttSendPosition()` and `mqttSendRemote()`. Both now format `config.mqtt.topic` directly, which also drops these two sites' dependence on `addTopic()`'s cross-task static | `src/jarolift.cpp:29,73` | `done` |
| `getUptime()` wrap arithmetic loses 296 ms per `millis()` wrap | `src/basics.cpp:418` | `done` |
| "Flash-usage percentage is a ratio, not a percentage" | `src/basics.cpp:398` | `rejected` |
| `Dusk2Dawn::_timezone` is `int`, so half-hour zones truncate | `lib/Dusk2Dawn/Dusk2Dawn.h:21` | `done` |
| Dead `updateDeviceCounter(false)` at the end of `cmdUnlearn` | `JaroliftController.cpp:613` | `done` |
| `deviceKeyMSB_/LSB_` should be `uint32_t` | `JaroliftController.h:81` | `done` |

`rejected` — the expression is already
`(float)ESP.getSketchSize() * 100 / ESP.getFreeSketchSpace()`; the `* 100` is
present and byte-identical to `067f0ad`, so the figure is a percentage. The
denominator is the *next* OTA partition rather than the running one, but
`min_spiffs.csv` gives app0 and app1 the same `0x1E0000`, so it is correct on
every target this project builds. It would return 0 (printing `inf %`, no crash)
on a partition table with no second app slot — worth remembering if **F3** lands
with an asymmetric table. The same expression is duplicated at
`src/telnet.cpp:289` and `src/webUIupdates.cpp:132`.

### D8 — astro timers fire at 23:59 during polar day / night · `done`

Not in the original survey; found while fixing the items above.
`Dusk2Dawn::sunriseSet()` reported "the sun does not cross the horizon on this
date" as `-1`. `getSunriseOrSunset()` added the configured offset and normalised
with `(x + 1440) % 1440`, so the sentinel became 23:59: `checkTimerTrigger()`
matched it against the wall clock and sent the group command just before
midnight every day, while the WebUI displayed the same fabricated time.

`-1` is also a *legal* result — `sunriseSet()` does not normalise, and an event
shortly before local midnight is a small negative number (at 70.4N / 31.1E,
sunrise at the polar-day boundary is minute `-2`) — so testing `< 0` or `== -1`
would have discarded real events at exactly the latitudes concerned. The library
now returns `DUSK2DAWN_NO_EVENT` (`-30000`, outside the legal range of roughly
`[-1456, 3076]`) and `getSunriseOrSunset()` returns `bool`.

Follow-up not taken: an astro timer with `use_max_time` set used to fire at its
configured limit during the polar season, because 1439 was clamped down to the
maximum, and now does not fire at all. Choosing the right bound needs polar day
and polar night told apart, which means a second sentinel out of
`hourAngleSunrise()` and an explicit UI decision about what "no sunrise" should
do.

### D9 — WiFi joins the first AP it finds, not the strongest · `done`

Not in the original survey; found on a live multi-AP network (Omada, one SSID on
four APs). `WiFi.begin()` ran with the Arduino default `WIFI_FAST_SCAN`, which
ends the scan at the first AP matching the SSID while walking the channels
upwards. The controller, mounted upstairs next to an AP on channel 6, joined the
downstairs AP on channel 1 instead and sat there at -83 dBm (as the AP hears it).
An ESP32 station does not roam, so it stays on that AP until the link drops.

`beginWiFiStation()` in `src/basics.cpp` now sets `WIFI_ALL_CHANNEL_SCAN` and
`WIFI_CONNECT_AP_BY_SIGNAL` before `WiFi.begin()`, for both the first connect in
`setupWiFi()` and every retry in `checkWiFi()`; ESP-IDF's own auto-reconnect
reuses the same station config. The cost is a full scan, about 2 s, per
(re)connect. Branch `fix/wifi-strongest-ap`. Builds warning-free; the AP choice
itself can only be confirmed on the device.

### D10 — MQTT keepalive of 10 s drops the session on a short stall · `done`

Not in the original survey; found on the device after D9 moved it to a closer
AP. Home Assistant showed every `sensor.jarolift_*` as unavailable about 37
times a day (ocsaia.2), while the WiFi association stayed up and the device did
not restart - the broker was publishing the last will.

`mqttSetup()` set a keepalive of 10 s. The broker drops a client it has heard
nothing from for 1.5x the keepalive (MQTT 3.1.1, 3.1.2.10), so 15 s of lost
uplink frames - TCP retransmission backing off over a weak link gets there
quickly - was enough. The device side is not what times out: AsyncMqttClient
arms AsyncTCP's receive timeout with the keepalive only until CONNACK and then
sets it to 0, and its own ping timeout is 2x the keepalive and is reset by every
publish, which `messageCyclic()` sends every 10 s.

Now `MQTT_KEEPALIVE` = 30 s in `include/config.h`: the broker waits 45 s. The
cost is that a device that really disappeared shows as unavailable 30 s later.
Branch `fix/mqtt-keepalive`. Builds warning-free. Whether it cuts the outage
count can only be measured on the device, against the ~37/day baseline.

### D11 — WiFi retry drops a fresh association before DHCP · `done`

Found in the device log of the same outages. On every recovery from a longer
WiFi outage the log read "Connected to AP successfully!", one second later
"WiFi-Disconnected" and a new attempt, which then stuck two seconds later.

`onWiFiStationConnected()` reset the backoff to 30 s on association, but
`wifi.connected` only turns true on `GOT_IP`, and the muTimer in `checkWiFi()`
still measured from the previous attempt. An association more than 30 s after
that attempt found the reset delay already elapsed, and the next `loop()` pass
called `WiFi.begin()` between association and DHCP. Arduino-ESP32 3.x
(`STAClass::connect()`) disconnects an associated station before it connects
again, so the fresh link went straight down.

`checkWiFi()` now resets the backoff itself, once the station has an address,
which also leaves the delay owned by one task. On top of that it does not retry
while the station is associated without an address (`WiFi.STA.connected()`, the
core's event-group bit), for at most `WIFI_DHCP_GRACE` = 15 s, so an association
that lands just before the timer runs out is not dropped either, and a lost
lease is still retried - after the grace plus the backoff, 45 s instead of 30 s,
because the timer is not evaluated during the grace. The retry log line now prints the delay to the next
attempt; it printed the one that had just run out.

Not changed: the core's own auto-reconnect still runs alongside `checkWiFi()`.
When a retry lands while the core is mid-connect and not yet associated, the
driver rejects it with "sta is connecting, return error"; `STAClass::connect()`
only disconnects an *associated* station, so that path is log noise rather than
a teardown (read from the core source; the driver itself is closed). Branch
`fix/wifi-backoff-at-ip`. Builds warning-free; the behaviour on reconnect can
only be confirmed on the device.

### D12 — "connect attempt did not resolve" after every ordinary disconnect · `done`

Found in the same device log: "MQTT - connect attempt did not resolve, forcing
disconnect" appeared at exactly the moment of each Home Assistant outage, and
read as their cause.

The stall check in `mqttCyclic()` looked at the age of the last `connect()` call
alone, and a successful connect never updates it. The reconnect timer is not
evaluated while connected, so once it has run its input stays true and the
first retry after a disconnect fires on the next `loop()` pass - and every
session longer than 30 s therefore ended in a forced disconnect and the warning.
The forced disconnect itself was harmless, the client was already down, but the
message was false, and it also fired on ordinary refused attempts once the
backoff spread them more than 30 s apart.

`mqttConnectPending` is now set before `connect()` and cleared by
`onMqttConnect()` or `onMqttDisconnect()`; only a pending attempt can be
stalled. The timing of a real stall is unchanged: the client ignores `connect()`
while an attempt is pending, but each retry still restamps the attempt time, so
with the backoff a wedged attempt is forced down on the third retry, about 70 s
in. The warning no longer quotes a duration, and the retry log line now prints
the delay to the next attempt rather than the one that had just run out.

`test/test_mqttconn` covers it, with a fake client that, like the real one,
ignores `connect()` while an attempt is pending: an ended session is not taken
for a stall, both for the first session after boot (retry after
`MQTT_RECONNECT`) and later ones (retry at once); refused attempts never are; a
wedged attempt survives the retries at 10 s and 30 s, is forced down at 70 s and
followed by a real new attempt. Checked against three mutants: the old check
fails the first two tests, no new attempt after the force and a zero threshold
each fail the last. Branch `fix/mqtt-stall-check`. Builds warning-free.

### D13 — why a session ended never reaches the log · `done`

Needed to measure D10-D12 on the device. `onMqttDisconnect()` wrote the reason
into `lastError` - a string `loop()` reads for the WebUI, written from the
AsyncTCP task - and logged nothing. `onWiFiStationDisconnected()` logged a bare
"WiFi-Disconnected" without the driver's reason code, and the core's own line
with the code is not compiled into this firmware (checked: the string is not in
the binary). AsyncMqttClient's own warnings, its ping timeout included, are
compiled out too.

Both callbacks now only record, under a `portMUX` spinlock, the same pattern as
the drop count in `cmdQueue.cpp`; `mqttCyclic()` and `checkWiFi()` log it from
`loop()`:

    MQTT disconnected after 5423 s: TCP DISCONNECTED (WiFi up, -58 dBm)
    MQTT connect attempt failed: MQTT NOT AUTHORIZED (WiFi up, -60 dBm)
    WiFi-Disconnected, reason 200 (BEACON_TIMEOUT)

`lastError` is now written and read by `loop()` only. Still not visible from the
device: which side closed a TCP DISCONNECTED. The broker's log has that ("exceeded
timeout" is its keepalive running out). The "Connected to AP" and "MQTT
connected" lines are still logged from their callbacks, as before.

`test/test_mqttconn` covers the hand-over: the reason is formatted in `loop()`,
not in the callback; several events between two passes report the last one,
once; a refused attempt and an ended session are told apart, with the session's
length. Branch `feat/log-disconnect-reasons`. Builds warning-free.

### D14 — WebUI shows "no connection" on a healthy controller · `done`

The red "no connection" bar at the bottom of the WebUI kept appearing. The
firmware sends a WebSocket heartbeat every 3 s from `loop()` (EspWebUI v0.0.4,
`EspWebUI::loop()`), and EspWebUI's browser code closes the socket and shows the
bar after 5 s without one - 2 s of slack. A single SHADE command blocks `loop()`
for about 2.3 s and unlearn for about 5 s, and a short stall on a weak WiFi link
does the same, so the bar did not need a fault to appear.

`web/js/user.js` now replaces EspWebUI's `resetHeartbeat()` with one that waits
15 s: the longest `loop()` block the 10 s task watchdog lets through, plus one
heartbeat interval. It works because `user.js` loads after `lib.js` and the
later top-level function declaration wins; checked in Node by loading the
generated `web/output/lib.js` and `user.js` as two scripts in one global (15000
ms armed with the override, 5000 ms without). It depends on the library keeping
that function's name and the `ws` / `heartbeatTimeout` variables - check it on
an EspWebUI upgrade, or move the value into the library.

Not changed, but a second way to the same bar: AsyncTCP's ACK timeout
(`CONFIG_ASYNC_TCP_MAX_ACK_TIME=5000` in `platformio.ini`) makes
`AsyncWebSocketClient::_onTimeout()` close the socket with `close(true)`. It
measures from the last successful send while data is unacknowledged, so with a
heartbeat every 3 s it can only fire when sending stops for 5 s - `loop()` held
by a radio command on a link that is also stalling. If the bar still shows after
this change, that is the next suspect. Branch `fix/webui-heartbeat-tolerance`.
Builds warning-free; the bar itself can only be watched on the device.

### D15 � a web OTA that stops half-way leaves the controller stuck � `done`

Found flashing ocsaia.3 on 2026-12-28: two uploads from the WebUI in a row
logged `webOTA started`, the browser dropped off about 15 s later, and nothing
followed - no `OTA Update complete`, no error, no restart. EspWebUI's upload
handler (v0.0.4, `handleDoUpdate()`) only calls back on begin, progress, finish
and error; an upload that simply stops reaches neither of the last two. The
`OTA_BEGIN` branch in `webUISetup()` had already turned off the loop-task
watchdog and set `ota.isActive()`, which stops `webUIupdates()` refreshing the
page, and nothing ever undid either. `Update` kept the half-written image, so
the next upload failed in `Update.begin()` ("already running") until a restart.

`webUICyclic()` now gives up an upload that has reported nothing for 30 s: it
clears the OTA mark, turns the watchdog back on (not in setup mode, where it is
never on) and opens the failure dialog. It does not touch `Update` - that would
race the AsyncTCP task writing the image. Instead `OTA_BEGIN`, which runs on
that task just before `Update.begin()`, aborts an abandoned `Update`, unless
another update (ArduinoOTA, GitHub) is marked active. Why the uploads stopped is
not established. Branch `fix/ota-abort-recovery`. Builds warning-free; the
recovery itself can only be confirmed on the device.

---

## E. Build & infrastructure

| # | Item |
|---|------|
| E1 | **Git dependency pins are broken.** `EspWebUI @ 0.0.4` does not resolve — a plain git URL cannot be version-pinned this way, and upstream moved to 0.0.7, so a clean checkout fails to build. Fixed locally to `#v0.0.4`. `EspStrUtil @ 1.1.0` and `EspSysUtil @ 1.1.0` work only by accident (EspSysUtil's newest *tag* is v1.0.1; 1.1.0 is untagged HEAD), and `ESP_Git_OTA` has no constraint at all. Pin all four by tag or commit SHA. |
| E2 | Add `-Wformat=2 -Wno-format-nonliteral` to `build_flags`. `-Wall` alone misses **C3** entirely; with the flag the compiler flags all 13 sites and nothing else. |
| E3 | `release/*.bin` are tracked **and** rewritten by `scripts/build_release.py` on every build — building a single target deletes the other targets' binaries. Either gitignore them on this fork or `git checkout -- release/` after each build. |
| E4 | No `CLAUDE.md`. Add one covering: build commands, the **E3** trap, the **E1** pin syntax, `.clang-format`, and the task-context rule (AsyncTCP vs `loop()`) that **A2**/**B4** exist because of. |
| E5 | No continuous integration. Nothing stopped a change that only builds on one target, and the native tests had to be remembered. |
| E6 | Anyone with push rights, including the agent, could write straight to `main`, and there was no way to see the WebUI without flashing hardware. |
| E7 | Nothing checked that `configSaveToFile()` and `configLoadFromFile()` agree, and nothing checked what an older config file turns into on upgrade - the one path every existing device takes. |
| E8 | Nothing checked the MQTT command dispatch - the interface Home Assistant drives - including an aliasing invariant that only a source comment protected. |

Baseline measurements (`pio run -e esp32`, after the E1 fix):

| Build | Flash | Static RAM |
|-------|-------|------------|
| upstream v1.9.0 | 77.0 % (1 514 752 B) | 27.5 % |
| Banabas v1.21.4 | 78.1 % (1 534 912 B) | 32.9 % |

---

## F. Features available in the Banabas fork

Scope decision pending — see the note at the top of **B5**/**B6**.

| # | Feature | Fork release | Notes |
|---|---------|--------------|-------|
| F1 | Time-based position control (0–100 %) with two-phase calibration and independent up/down travel times per channel | v1.20.0 | Large. **Breaking:** v1.21.0 inverted the convention to 0 % = closed / 100 % = open to match HA. Supersedes **B5**, **B6**. |
| F2 | Timer rework: per-channel and per-group schedules, weekend override, astro modes (real/civil/nautical/astronomical/custom horizon) | v1.20.0 | Large. Supersedes **C4**. |
| F3 | `esp32s3_16mb` build target with matching partition table | v1.20.0 | Small. |
| F4 | Web log buffer 200 → 320 entries | v1.21.2 | Trivial. |
| F5 | Remote-signal log line written even when MQTT is disconnected (`mqttSendRemote()` returned early and skipped the log) | v1.21.1 | Small, useful independently of F1. |
| F6 | Remote-triggered UP/DOWN/STOP feed the position tracker | v1.21.3 | Depends on **F1**. |

---

## Suggested order

1. **E1, E2, E3, E4** — make the build reproducible and the traps documented first.
2. **C1, C2, C3, C4, C5, C6, C7, C8** — known-good fixes, each a small independent commit.
3. **A1, A3** — self-contained P0s, no design decision needed.
4. **A2 + B4 together** — one shared thread-safe command queue; do not solve twice.
5. **B1 + B2 + C5 together** — network resilience is one coherent change.
6. **B3, B7, D1–D7** — independent, parallelisable.
7. **F-items** — only after the scope decision; **F1/F2 must land after A2/B4**,
   because position control adds more cross-task producers to the command queue.

## Branch strategy

Fork from `dewenni/ESP32-Jarolift-Controller` via the GitHub UI so the common
ancestor is preserved (the Banabas fork lost this, which is why nothing can be
cherry-picked from it).

```bash
git remote rename origin upstream
git remote add origin https://github.com/<user>/ESP32-Jarolift-Controller.git
git fetch upstream && git push -u origin main
```

One branch per item off `upstream/main` so each stays independently PR-able:

```bash
git switch -c fix/rx-at-boot upstream/main
```

Keep a separate integration branch that merges them all for the firmware that
actually runs on the device.
