# Custom MeshCore firmware — RAK4631 + RAK19007 / Heltec T096

Branch `custom-rak4631`, build environments (BLE companion radio for the
MeshCore phone app, with custom features added):

- **`RAK_4631_companion_ble_custom`** — RAK4631 core + RAK19007 base,
  RAK12500 GPS (I2C u-blox ZOE-M8Q), RAK1921 OLED (SSD1306), user button on
  WB_IO1 (pin 9) / analog button on pin 31.
- **`Heltec_t096_companion_ble_custom`** — Heltec T096 (nRF52840 + SX1262 with
  PA, 0.96" ST7735 colour TFT, onboard GPS, onboard user button). All features
  below work identically; the GPS duty-cycle drives the T096's GPS enable/reset
  pins instead of the WisBlock standby pin.

## Build & flash

```
pio run -e RAK_4631_companion_ble_custom
pio run -e Heltec_t096_companion_ble_custom
```

Both boards flash the same way (serial DFU):

```
pio run -e <env> -t upload --upload-port <COMx>
```

Artifacts land in `.pio/build/<env>/`:

- `firmware.uf2` (via `-t create_uf2`) — double-tap the reset button → a USB
  drive appears → drag the UF2 onto it. The board reboots into the new firmware.
- `firmware.zip` — the DFU package used for serial flashing.

Settings and contacts stored on the device survive re-flashing (they live in the
internal LittleFS, not in the firmware image).

## Feature 1 — GPS duty-cycle (battery saver)

The stock firmware can only switch the GPS on/off; while "on" the receiver draws
~30 mA continuously. This firmware adds a true duty-cycle: the GPS sleeps between
fixes (standby pin low ≈ back-up mode, hot-start capable) and wakes periodically.

New settings, visible in the MeshCore app under the node's **Custom Vars**
(alongside the existing `gps` and `gps_interval`):

| Setting | Meaning | Default |
|---|---|---|
| `gps_cycle` | Seconds the GPS sleeps between fixes. `0` = always on (stock behaviour). Max 86400. | 0 |
| `gps_timeout` | Max seconds to wait for a fix after each wake before giving up until the next cycle. 5–600. | 120 |

Example: `gps` = 1, `gps_cycle` = 600, `gps_timeout` = 90 → every 10 minutes the
GPS wakes, gets a fix (usually a few seconds from hot start), stores the position
and goes back to sleep. Telemetry/location queries keep reporting the last stored
position while the GPS sleeps.

**On the device:** long-press on the GPS status page opens a **GPS settings**
subscreen with four rows — `GPS on/off`, `Fix every` (always on → 1m → 5m →
10m → 30m → 1h → 6h), `Fix timeout` (30s → 1m → 2m → 5m → 10m) and `< Back >`.
Click = next row, long-press = toggle/step the highlighted value. Changes are
applied immediately and saved.

All values persist across reboots (and sync with the app's Custom Vars).

## Feature 2 — Preset (canned) messages

Up to 20 stored messages (120 chars each) that can be sent to a group channel
using only the device button — no phone needed.

**On the device:** click through the home pages to **Preset messages** → long-press
to open the picker → click = next preset (last entry is `< Cancel >`) →
long-press = select. Then a channel picker appears listing your group channels
(click = next, long-press = send, `< Back >` returns to the message list).
A "Sent!" alert (plus buzzer/vibration if fitted) confirms it.

The channel picker starts on the channel configured with `preset.ch` (default
0 = the Public channel). Messages are signed with your node name like any
normal channel message.

**Editing the presets** (USB serial CLI, see below):

```
presets                  list stored presets and target channel
preset 2 On summit, all good     set slot 2
preset 2                 clear slot 2
preset.ch 1              send presets to channel index 1 instead of Public
```

Defaults shipped: `Hi`, `Bye`, `Yes`, `No`, `Are you OK?`, `I'm OK`, `Ok`, `ILY`,
`See you home`, `Come find me`, `I need help`, `I'll be late`, `On my way`,
`Low battery`, `Safe here`, `Send location`, `Need supplies` (slots 0–16; slots
17–19 free).
Presets are stored in `/presets` on the device filesystem and survive reboots
and re-flashing.

To reach the CLI: connect USB serial (115200), then long-press the user button
within the first 8 seconds after boot (this is the stock "CLI rescue" mode).

## Feature 3 — Tracker mode

Periodic position reports to a group channel until cancelled — like an SOS
beacon but for routine tracking. The home screen has a **TRK** page showing
tracker state, target channel and interval; long-press opens the setup menu:

- `Tracker on/off` — starts/stops reporting (starting auto-enables the GPS if
  it was off)
- `Channel` — steps through your configured group channels
- `Every` — report interval: 1m → 2m → 5m → 10m → 15m → 30m → 1h

While active, the node sends `loc: <lat>,<lon> batt: <pct>%` to the chosen
channel at the set interval (first report immediately on start). Each report forces a **fresh
fix**: the tracker wakes the GPS (even if duty-cycle-sleeping), waits for a fix
newer than the request, then sends. If no fix arrives within `gps_timeout`, it
sends the last known position instead of staying silent. Channel and interval
persist; the running state resets on reboot. Reporting continues with the
display off and without a phone connected.

## Feature 4 — TX power quick-select on device

The Radio page of the OLED (FQ/BW/SF/CR page) now changes TX power with a
long-press: it cycles 2 → 5 → 10 → 14 → 17 → 20 → 22 dBm and wraps around.
The new value is applied to the SX1262 immediately, saved to flash, and shown
in an alert. (TX power can still be set from the app under Radio settings, as
in stock firmware — both write the same preference.)

## Feature 5 — LED feedback (RAK4631)

Both onboard LEDs are used for glanceable status (the BLE stack's automatic
control of the blue LED is disabled — check your phone for connection state):

**Green** (status): a 20 ms blip every 4 s = alive; a long 200 ms blink every
4 s = unread messages waiting.

**Blue** (events):

| Pattern | Meaning |
|---|---|
| 3 quick blinks | tracker started |
| 2 quick blinks | tracker report sent |
| 1 long blink (300 ms) | preset message sent |
| 1 long blink (400 ms) | tracker stopped |

Enabled by `PIN_STATUS_LED`, `PIN_FEEDBACK_LED` and `DISABLE_BLE_CONN_LED` in
the RAK env. The T096 env leaves LED behaviour stock.

## Notes

- All custom code is gated behind `ENABLE_PRESET_MESSAGES` / runtime settings,
  so the stock environments in this repo still build unchanged.
- Messages sent from the device do not appear in the phone app's chat history
  (the app only records messages it sent itself).
- To pull upstream MeshCore updates: `git fetch origin && git merge origin/main`
  on the `custom-rak4631` branch.
