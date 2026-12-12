# Desk Robot: OLED Faces

A small desk robot companion built by a beginner in electronics. A 1.3" OLED shows an expressive face (awake, smiling, sleepy, excited), and a Python script on the PC can read my webcam expression and send the matching mood to the board.

Work in progress. See the status list below for what has been tested on real hardware.

![ESP32 showing a smiling face, then awake eyes, on the OLED](images/esp32-faces.gif)

![Arduino UNO OLED robot face](images/arduino-oled-face.jpg)

## Parts

- Arduino UNO (tested on COM4)
- ESP32 DevKit (tested on COM3)
- 1.3" I2C OLED, SH1106, address 0x3C (Adafruit SH110X library)
- Breadboard, jumper wires
- Push button, green LED, 220 ohm resistor (Arduino version)

## Wiring

**Arduino UNO**

| OLED | UNO |
|------|-----|
| VCC | 3.3V |
| GND | GND |
| SCL | A5 |
| SDA | A4 |

Button between pin 2 and GND. Green LED on pin 8 through a 220 ohm resistor to GND.

**ESP32**

| OLED | ESP32 |
|------|-------|
| VCC | 3V3 |
| GND | GND |
| SCL | D22 |
| SDA | D21 |

Always unplug the USB cable before moving a wire.

## What is in this repo

| Folder | What it does |
|--------|--------------|
| `arduino-uno/robot_face` | Water-reminder robot with expressive faces, plus mood letters over serial (9600 baud) |
| `esp32/esp32_mood_face` | ESP32 face display. Send `a`, `s`, `z` or `e` over serial (115200 baud) to change the mood |
| `python/face_test.py` | Webcam mood detector (MediaPipe FaceMesh). Prints the mood it sees |

## Mood letters

| Letter | Mood |
|--------|------|
| `a` | awake |
| `s` | smiling |
| `z` | sleepy |
| `e` | excited |

The face holds for about 4 seconds after the last letter, then returns to awake.

## Upload the ESP32 sketch

1. Install the Adafruit GFX and Adafruit SH110X libraries in the Arduino IDE.
2. Open `esp32/esp32_mood_face/esp32_mood_face.ino`.
3. Board: ESP32 Dev Module. Upload Speed: 115200. Pick your port.
4. If it says "Connecting...", hold the BOOT button on the ESP32.
5. Open the Serial Monitor at 115200 with no line ending and send `s`, `z`, `e` or `a`.

## Run the webcam detector

Use Python 3.12 (MediaPipe 0.10.14 does not support newer versions).

```
py -3.12 -m pip install -r python/requirements.txt
py -3.12 python/face_test.py
```

Keys: `c` recalibrates your neutral face, `q` quits.

## Status

- Arduino water-reminder faces: tested on real hardware.
- ESP32 mood faces over the Serial Monitor: tested on real hardware.
- Webcam detector: smile and awake confirmed. Excited and sleepy not yet tested.
- Mood letters on the Arduino sketch: not yet tested.
- Python sending moods to the ESP32 over USB: next step.

## Ideas

- Hand gestures to trigger faces
- A plant-moisture sensor for a "thirsty plant" face
- Sound with a DFPlayer Mini
