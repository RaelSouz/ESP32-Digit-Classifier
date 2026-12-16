<h1 align="center">ESP32 Digit Classifier</h1>
 
<p align="center">
  Handwritten digit recognition running fully on-device: draw a digit on a touchscreen and get a
  prediction in 474 ms, powered by an int8-quantized convolutional neural network executed by
  TensorFlow Lite Micro on an ESP32.
</p>
 
<p align="center">
  <img src="docs/demo.gif" alt="Demo">
</p>
 
<p align="center">
  <img src="https://img.shields.io/badge/C++-17-blue" alt="C++17">
  <img src="https://img.shields.io/badge/PlatformIO-ESP32-orange" alt="PlatformIO">
  <a href="https://www.tensorflow.org/lite/microcontrollers"><img src="https://img.shields.io/badge/TFLite-Micro-orange" alt="TFLite Micro"></a>
  <img src="https://img.shields.io/badge/license-MIT-green" alt="License">
</p>
 
---
 
## Highlights
 
- **On-device inference**: the int8 model (~37 KB) runs entirely on the ESP32 with an 18 KB
  tensor arena. No cloud, no host-side preprocessing.
- **Measured on real hardware**: 474 ms per inference, ~852 KB flash and ~51 KB RAM for the
  whole firmware. The latency is a baseline, not a limit (see [Roadmap](#roadmap)).
- **Closing the MNIST-to-touchscreen gap**: the network scored 99.21% on MNIST but only 78% on
  digits drawn on the device. Deterministic data augmentation raised the on-device score to
  **92%**, measured on a second, independent set of hand-drawn digits (see [Results](#results)).
- **Reproducible training**: fixed seed (42) end to end, with metrics and figures committed to
  the repository (`docs/results.json`, `docs/images/`).
 
---
 
## Hardware
 
**ESP32-2432S028 ("CYD", Cheap Yellow Display)**: ESP32 + ILI9341 TFT (320×240) + XPT2046
resistive touch, powered and flashed over USB. Training runs on a regular computer (Python) and
is not needed to use the firmware.
 
**Board-specific notes**
 
- The display and the touch controller sit on **separate SPI buses**: TFT_eSPI drives the
  ILI9341 on **HSPI** (`USE_HSPI_PORT` in `lib/TFT_eSPI_Custom/User_Setup.h`, loaded through the
  `-DUSER_SETUP_LOADED` flag in `platformio.ini`), while the XPT2046 runs on an explicit **VSPI**
  instance created in `src/ui.cpp`.
- Touch calibration is not stored in NVS/EEPROM: raw ADC readings are mapped to screen
  coordinates with fixed `map()` bounds in `src/ui.cpp`, and `ts.setRotation(2)` keeps the touch
  orientation in sync with the display.
- Pins: **TFT (HSPI)** MISO 12 · MOSI 13 · SCLK 14 · CS 15 · DC 2 · BL 21 · RST unused.
  **Touch (VSPI)** CLK 25 · MOSI 32 · MISO 39 · CS 33 · IRQ 36.
 
---
 
## How It Works
 
```
Draw (LVGL canvas)  ──►  Pre-process (on MCU)  ──►  Inference (TFLM, int8)  ──►  UI
168×168, 8-bit gray      6×6 max-pool → 28×28       Conv16 → Conv32 → Dense32    digit, confidence,
white bg, soft brush     invert (ink = 1), int8     → Dense10 (softmax)          time, top-3 bars
```
 
1. **Draw** on the LVGL canvas (168×168, 8-bit luminance, white background, fixed-radius brush).
2. **Pre-process** in `src/model.cpp`: downscale to 28×28 with 6×6 block max-pooling, invert so
   ink becomes 1.0, and quantize to the model's int8 input scale. There is no bounding-box crop
   or center-of-mass centering (see [Limitations](#limitations)).
3. **Infer** with TFLite Micro (full-integer) and render the predicted digit, confidence,
   inference time and top-3 probability bars.
 
---
 
## Model
 
| Property | Value |
|---|---|
| Architecture | Conv2D(16, 3×3) → MaxPool → Conv2D(32, 3×3) → MaxPool → Flatten → Dense(32) → Dense(10, softmax) |
| Parameters | 30,762 |
| Quantization | Full int8 (TFLite converter, 300-sample representative set mixing clean and augmented data) |
| Size / arena | ~37 KB (C array) / 18 KB (`ARENA_SIZE` in `include/config.h`) |
| Training | MNIST, 90/10 train/validation split, Adam, batch 64, early stopping (best epoch 7 of 12) |
| Augmentation | Offline, deterministic (seed 42): translation ±3 px, zoom 0.85–1.15, rotation ±12°, shear ±0.15, stroke thickness (30% of samples), stroke intensity 0.5–1.0 |
 
The reported confidence tops out at **99.6%** by construction: the output quantization is
scale 1/256 with zero-point −128, so the largest representable probability is 255/256.
 
---
 
## Results
 
| Benchmark | Score |
|---|---|
| MNIST test, Keras float | 99.21% |
| MNIST test, int8 (TFLite) | 99.21% |
| Keras ↔ int8 agreement | 99.96% |
| **On-device, 100 hand-drawn digits, no augmentation** | 78% (95% CI 68.9–85.0) |
| **On-device, 100 different hand-drawn digits, with augmentation** | **92%** (95% CI 85.0–95.9) |
 
![Confusion matrix](docs/images/confusion_matrix.png)
 
Top MNIST confusions: 9→8, 7→2, 3→5, 9→4, 7→4. Full metrics:
[`docs/results.json`](docs/results.json) · figures: [`docs/images/`](docs/images/).
 
**On-device evaluation protocol.** Each model was evaluated on its own set of 100 digits, drawn
on the same CYD unit: 200 drawings in total, with no drawing shared between the two evaluations,
so the two scores are independent samples. The +14 pp difference is statistically significant
(two-proportion z-test, p ≈ 0.006; 95% CI of the difference: +4 to +24 pp), although the interval
is wide because of the sample size. The drawings were made by a single author and are not
published.
 
---
 
## Limitations
 
- **Limited generalization**: single writer and a small evaluation set; the model may not handle
  every writing style.
- **No normalization before inference**: unlike MNIST preprocessing, the canvas is not cropped to
  the stroke's bounding box or centered by center of mass. Small, off-center or border-touching
  digits are the likeliest failures, and very thin strokes are weakened by the max-pool downscale.
- **Blocking inference**: `inference()` runs synchronously in the LVGL event handler, so the UI
  freezes for ~474 ms per classification and touch input during that window is dropped.
- **Hard-coded touch calibration**: the raw ADC bounds in `src/ui.cpp` were tuned on a single
  unit; resistive panels vary with pressure and per-device drift.
- **Always returns a top-1**: there is no confidence threshold or reject option, so an uncertain
  drawing still gets a definite answer (the top-3 bars are the only hint of ambiguity).
 
---
 
## Roadmap
 
- **Reduce inference latency.** 474 ms is high for a 30k-parameter network. It comes mostly from
  the old TFLite Micro snapshot bundled in `TensorFlowLite_ESP32` 1.0.0; moving to a newer
  runtime is the first planned improvement.
 
---
 
## Project Structure
 
```
include/   config.h (screen, canvas, arena, touch pins), model/ui/theme headers, models/
src/       main.cpp · ui.cpp (LVGL UI, touch) · model.cpp (TFLM + pre-processing) · models/ (int8 C array)
lib/       lv_conf.h · TFT_eSPI_Custom/User_Setup.h (CYD pinout)
training/  train.ipynb · sample_gen.ipynb · model_int8.tflite
test/      sample_inference.cpp (inference smoke test)
docs/      demo.gif · results.json · images/
```
 
---
 
## Getting Started
 
### Firmware (ESP32)
 
1. Clone the repository and open it in **PlatformIO** (VS Code or CLI).
2. Set your serial port in `platformio.ini` (`upload_port`).
3. Build and upload:
   ```bash
   pio run -t upload
   pio device monitor
   ```
4. Draw a digit on the screen and tap **Classify**.
 
**Tested versions** (pinned in `platformio.ini`):
 
| Item | Version |
|---|---|
| PlatformIO platform `espressif32` | 7.0.0 (Arduino-ESP32 core 3.x) |
| TensorFlowLite_ESP32 | 1.0.0 |
| LVGL | 9.2.0 |
| TFT_eSPI | 2.5.43 (custom `User_Setup.h` in `lib/`) |
| XPT2046_Touchscreen | v1.4 (GitHub `release/v1.4`) |
 
> **Note:** the firmware assumes a 28×28 int8 input and the 18 KB arena. If you change the
> architecture or input size, update `include/config.h`. The model was exported with TensorFlow
> 2.22.0 and runs on the TFLM snapshot bundled in TensorFlowLite_ESP32 1.0.0; a newer converter
> may produce ops that this runtime does not support.
 
### Training the model (optional)
 
1. Install the pinned dependencies: `pip install -r requirements.txt` (Python 3.14,
   TensorFlow 2.22.0, NumPy 2.5.5).
2. Run `training/train.ipynb` end to end: it trains, evaluates (float + int8), exports
   `src/models/model_int8.cc` and writes `docs/results.json` and the figures in `docs/images/`.
   `training/sample_gen.ipynb` generates the MNIST sample used by `test/sample_inference.cpp`.
3. Rebuild the firmware to embed the new model.
 
---
 
## License
 
[MIT](LICENSE)