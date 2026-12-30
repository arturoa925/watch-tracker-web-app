# Wokwi rep-counter (ESP32-S3)

Firmware sketch that simulates Arturo's DIY wrist **rep tracker** in the
**Wokwi simulator inside Cursor** (VS Code extension). No physical M5StickS3
yet — this is the learning sandbox.

The workout JSON it prints to Serial matches the schema in the repo root
[`README.md`](../../README.md) / [`workouts.json`](../../workouts.json), so the
static history viewer can later read Stick data unchanged.

## Why PlatformIO (not Arduino CLI)?

We use **PlatformIO** because for this project it is simpler and more reliable
on an Apple Silicon Mac:

- One `platformio.ini` pins the board, Arduino framework, **and** library
  versions (`Adafruit MPU6050`, `ILI9341`, …). No separate
  `arduino-cli lib install` dance.
- `pio run` downloads the ESP32-S3 toolchain the first time and produces
  `firmware.bin` + `firmware.elf` exactly where `wokwi.toml` points.
- The [Wokwi VS Code docs](https://docs.wokwi.com/vscode/platformio) treat
  PlatformIO as a first-class path; the extension reloads after each rebuild.

Arduino CLI also works, but you would manage the esp32 core URL, board FQBN,
and every library version by hand. PlatformIO keeps that in one file.

## What you need (macOS Apple Silicon)

1. **Cursor** (or VS Code)
2. **Wokwi Simulator** extension (`Wokwi.wokwi-vscode`)
3. **PlatformIO Core** (`pio`) on your PATH
4. A free Wokwi license (one-time activation per machine; renewable)

---

## Exact setup on macOS (copy-paste)

### 1. Install PlatformIO Core

In **Terminal** (Apple Silicon Mac). Prefer Homebrew if you already use it:

```bash
brew install platformio
pio --version
```

Or with pip:

```bash
python3 -m pip install -U platformio

# Ensure `pio` is on your PATH (adjust 3.12 → your `python3` minor version):
echo 'export PATH="$HOME/Library/Python/3.12/bin:$HOME/.local/bin:$PATH"' >> ~/.zshrc
source ~/.zshrc

pio --version
```

If the binary is not found after pip install, you can always run:

```bash
python3 -m platformio --version
# alias if you want:  alias pio='python3 -m platformio'
```

### 2. Install the Wokwi extension in Cursor

1. Open Cursor
2. Extensions view: `Cmd+Shift+X`
3. Search **Wokwi Simulator** (publisher: **Wokwi**)
4. Click **Install**

### 3. Activate a free Wokwi license (one time)

1. `Cmd+Shift+P` (Command Palette)
2. Run **`Wokwi: Request a new License`**
3. Confirm opening the Wokwi site in your browser
4. Sign in (or create a free account) → click **GET YOUR LICENSE**
5. Confirm sending the license back to Cursor / VS Code  
   (you may have to confirm in the browser **and** in Cursor)
6. You should see: **License activated for …**

If the browser does not hand the key back automatically:

1. Copy the long license key from the browser
2. `Cmd+Shift+P` → **`Wokwi: Manually Enter License Key`** → paste

The free personal license lasts about 30 days and can be renewed the same way.

### 4. Open this project folder

Wokwi looks for `wokwi.toml` in the folder you opened. Open **this** directory
(not the repo root):

```bash
cd /path/to/this/repo/firmware/wokwi-rep-counter
cursor .
```

Or in Cursor: **File → Open Folder…** → select `firmware/wokwi-rep-counter`.

### 5. Build the firmware

```bash
cd /path/to/this/repo/firmware/wokwi-rep-counter
pio run
```

First build downloads the Espressif platform and Adafruit libraries — can take
a few minutes. Later builds are much faster.

Successful output ends with something like `SUCCESS` and writes:

- `.pio/build/esp32-s3-devkitc-1/firmware.bin`
- `.pio/build/esp32-s3-devkitc-1/firmware.elf`

Those paths are what [`wokwi.toml`](wokwi.toml) already points at:

```toml
[wokwi]
version = 1
firmware = '.pio/build/esp32-s3-devkitc-1/firmware.bin'
elf = '.pio/build/esp32-s3-devkitc-1/firmware.elf'
```

### 6. Start the simulator from Cursor

1. Make sure the latest build finished (`pio run`)
2. `Cmd+Shift+P`
3. Run **`Wokwi: Start Simulator`**

The diagram (ESP32-S3 + ILI9341 + MPU6050 + two buttons) appears. Open the
**Serial Monitor** inside the Wokwi panel to see logs and the final JSON.

After code changes: `pio run` again — Wokwi reloads the new firmware
automatically when the `.bin` updates.

### Making the simulator bigger

The Wokwi diagram opens as a normal Cursor/VS Code **editor tab**, so you can
give it more room with the usual editor layout tricks:

1. **Maximize the editor group** — double-click the diagram tab, or
   `Cmd+Shift+P` → **View: Toggle Maximize Editor Group**
   (default chord: `Cmd+K` then `Cmd+M`).
2. **Hide the sidebar** — `Cmd+B`, so the diagram can use the full width.
3. **Zoom the diagram** — click inside the diagram, then press **`+`** / **`-`**
   to zoom, or **`F`** to fit the circuit to the window
   ([Wokwi diagram shortcuts](https://docs.wokwi.com/guides/diagram-editor)).

You can also drag the diagram tab out into its own Cursor window if you want it
on a second monitor.

---

## How to simulate a workout

### Buttons

| Input | When | What it does |
| --- | --- | --- |
| **A** short | Choosing | Start the current set |
| **A** short | Counting | End the set (save reps) |
| **A** short | Set saved | Start the next set (same exercise) |
| **A** short | Done | Start a **new workout** (no sim reset) |
| **B** short | Choosing | Cycle to the next exercise |
| **B** short | Counting | Save set if reps > 0, then go to Choosing |
| **B** short | Set saved | Go to Choosing (pick another exercise) |
| **B** hold ~1 s | Choosing / Counting / Set saved | **End workout** (save in-progress set if reps > 0, print JSON) |

On-screen hints match this table. Long-press on B does **not** also fire the
short-press action.

Flow:

1. **Choose exercise** — `B` short cycles the list; `A` starts a set
2. **Counting** — move the IMU (below); `A` ends the set; `B` short switches
   exercises; `B` hold ends the whole workout
3. **Set saved** — `A` next set (same exercise); `B` short changes exercise
4. **Workout done** — summary on screen + JSON on Serial; `A` starts another
   workout without resetting the simulator

Every short/long press and state change is logged to Serial, for example:

```text
[btn] B short -> next exercise: flat bench press
[btn] A short -> start set 1
[state] COUNTING set 1 (flat bench press)
[rep] #1
[btn] A short -> end set (8 reps)
[btn] B long -> end workout
[state] DONE
[btn] A short -> new workout
```

If clicks feel ignored, watch Serial first — if you see `[btn]` lines, input is
working. This sketch uses hardware SPI + partial redraws so the loop stays
responsive.

### Simulate reps with the MPU6050

Wokwi has no BMI270. The **MPU6050** is the stand-in. Its acceleration
sliders are in **g** (1.0 = gravity), while the firmware works in m/s²
(`1 g ≈ 9.81 m/s²`). The orange **`dyn`** line is
`|accel_magnitude − 9.81|` after light smoothing.

**Recommended one-rep gesture (leave X=0, Y=0):**

1. Press **A** so you are on the **COUNTING** screen (reps only count there).
2. Click the MPU6050.
3. Drag **Z** from **1.0 → about 1.5** (dyn climbs past ~4.0 and a rep counts).
4. Drag **Z** back to **1.0** (dyn falls under ~1.5 — armed again).
5. Repeat for the next rep. Wait ~0.6 s between peaks.

| Z slider (g) | Approx `dyn` (m/s²) | What happens |
| --- | --- | --- |
| 1.0 (rest) | ~0 | Armed, waiting |
| ~1.5 | ~4.9 | Crosses peak → **+1 rep** |
| back to 1.0 | ~0 | Crosses valley → ready for next |

Do **not** leave Z parked above ~1.2 after a rep — hysteresis will wait until
motion settles near rest before counting again. Small X/Y wiggles also add to
magnitude; for predictable practice, keep X and Y at 0.

Tunables live in [`src/config.h`](src/config.h): `REP_PEAK_MS2` (4.0),
`REP_VALLEY_MS2` (1.5), `MIN_REP_MS` (600), `ACCEL_EMA_ALPHA` (0.35).

### End of workout → JSON

When you end the workout, Serial prints:

1. One **workout object**
2. A full **`{"schemaVersion":1,"workouts":[…]}`** document

Copy the full document into the viewer's `workouts.json` (or merge the workout
object into the existing `workouts` array) to browse it on the phone page.

Flash/LittleFS saving is **not** enabled here — Wokwi's default app image has
no LittleFS partition. See the TODO in [`src/workout_log.cpp`](src/workout_log.cpp).
Wi-Fi serving is intentionally out of scope for this sketch.

---

## How rep detection works

Kept intentionally simple and explainable:

1. Read accel X/Y/Z (m/s²) from the IMU wrapper
2. Magnitude = √(x² + y² + z²)
3. Smooth with an exponential moving average
4. `dynamic = |smoothed − 9.81|` (how far from gravity / “still”)
5. **Hysteresis**: count a rep when `dynamic` rises above `REP_PEAK_MS2` while
   armed; then wait until it falls below `REP_VALLEY_MS2` before arming again
6. **Debounce**: ignore peaks closer than `MIN_REP_MS`

All of that is in [`src/rep_detector.cpp`](src/rep_detector.cpp).

---

## Project layout

```
firmware/wokwi-rep-counter/
  platformio.ini     # board + pinned libs
  wokwi.toml         # points Wokwi at local .bin / .elf
  diagram.json       # ESP32-S3, ILI9341, MPU6050, buttons
  src/
    main.cpp         # state machine (choose → count → set → done)
    config.h         # pins, thresholds, exercise list
    imu_sensor.*     # MPU6050 wrapper  → swap for BMI270 later
    screen.*         # ILI9341 wrapper  → swap for Stick ST7789 later
    rep_detector.*   # threshold + hysteresis counter
    workout_log.*    # in-memory log → schema-matching JSON
```

---

## What changes for the real M5StickS3

| Simulation | Real Stick |
| --- | --- |
| `board-esp32-s3-devkitc-1` | M5StickS3 board support (e.g. M5Unified) |
| MPU6050 on I2C (`imu_sensor.*`) | BMI270 — keep the same `imuBegin` / `imuReadAccel` API |
| ILI9341 320×240 (`screen.*`) | 135×240 ST7789 / `M5.Lcd` — rewrite drawing only |
| Two Wokwi pushbuttons on GPIO 5/6 | Built-in Button A / B pins from the BSP |
| Timestamps from fixed date + `millis()` | NTP (or RTC) for real ISO-8601 times |
| JSON to Serial only | LittleFS (and later Wi-Fi serve) — still same schema |

Sensor and display are isolated on purpose: swapping hardware should only
touch `imu_sensor.*`, `screen.*`, and the pin constants in `config.h`.

---

## Exercises (starter list)

Names match the viewer samples:

- incline bench press
- flat bench press
- pull-ups
- chest-supported T-bar rows
- barbell squats
- RDLs
- seated calf raises
- standing cable crunches
- low back extensions
