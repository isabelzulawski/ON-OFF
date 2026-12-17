# ON/OFF

**An interactive introduction to digital logic, built around a real breadboard circuit.**

ON/OFF combines a physical electronics demonstration with a minimal, scrolling website. Visitors learn about binary states, breadboards, inputs, logic gates, and brightness control by pressing a button, changing a DIP switch, and turning a potentiometer. The website presents the lesson while the hardware demonstrates it.

**[Explore the website preview](https://isabelzulawski.github.io/ON-OFF/)**

The public preview includes the lessons and illustrations. Live hardware readings are marked unavailable because GitHub Pages is not connected to the circuit. The hardware-connected version runs directly on the microcontroller.

![ON/OFF breadboard circuit with labeled components](assets/labeled-circuit.jpg)

[View the original circuit photo](onoff_bb.jpeg). The chips in the labeled photo are, from top to bottom: **CD4081 (AND), CD4071 (OR), CD4069 (NOT)**.

## Pixel art video demo

The 36-second clip shows the physical circuit controlling the pixel-art canvas at 2× speed.

[![Watch the ON/OFF pixel art demo](assets/on-off-demo-poster.jpg)](https://github.com/isabelzulawski/ON-OFF/blob/main/assets/on-off-demo.mp4)

[Watch the demo on GitHub](https://github.com/isabelzulawski/ON-OFF/blob/main/assets/on-off-demo.mp4) · [Download the MP4](https://raw.githubusercontent.com/isabelzulawski/ON-OFF/main/assets/on-off-demo.mp4)

[Watch the second demo on GitHub](https://github.com/isabelzulawski/ON-OFF/blob/main/assets/on-off-second-demo.mp4) · [Download the MP4](https://raw.githubusercontent.com/isabelzulawski/ON-OFF/main/assets/on-off-second-demo.mp4)

## Implementation overview

The project has three connected layers:

1. **Physical circuit:** a pushbutton and DIP switch supply binary inputs to three logic ICs. The ICs calculate AND, OR, and NOT outputs electrically.
2. **ESP8266 firmware:** the microcontroller reads those real outputs, chooses which one controls the LED, reads the potentiometer, and hosts the website over its own Wi-Fi network.
3. **Website:** a single HTML page introduces the components and selects the appropriate gate as the visitor scrolls into a hardware exercise. Minimal live feedback displays the physical input and output states.

> **Board clarification:** the firmware in this repository targets an **ESP8266 NodeMCU 1.0 (ESP-12E Module)**, not an ESP32. It includes `ESP8266WiFi.h` and `ESP8266WebServer.h` and uses NodeMCU `D` pin names. Using an ESP32 would require a separate port with revised libraries and pin/PWM configuration.

```mermaid
flowchart TD
    A[Pushbutton: input A] --> G[Physical AND, OR, and NOT chips]
    B[DIP switch 1: input B] --> G
    G -->|Three separate output signals| E[ESP8266]
    P[Potentiometer] -->|A0 reading| E
    E -->|Selected gate output and PWM brightness| L[LED]
    W[Browser on CircuitQuest Wi-Fi] -->|Scroll selects a gate| E
    E -->|HTML page and live readings| W
```

The NOT gate uses input A only. All three chips operate continuously; selecting a gate changes which output the firmware reads for LED control. It does not rewire the circuit or simulate the gate in software.

## Components

| Component | Role |
| --- | --- |
| ESP8266 NodeMCU board | Reads the circuit, controls LED PWM, and hosts the local website |
| Breadboard and jumper wires | Connect the components without soldering |
| CD4081 | Physical AND gate |
| CD4071 | Physical OR gate |
| CD4069 | Physical NOT gate |
| Momentary pushbutton | Binary input A |
| Four-position DIP switch | Position 1 provides binary input B; positions 2–4 are unused in this demo |
| LED and 330 Ω series resistor | Visible output |
| Potentiometer | Adjusts LED brightness through the A0 measurement |
| Two 10 kΩ pull-down resistors | Hold A and B low when their switches are open |
| 330 kΩ and 100 kΩ resistors | Protected potentiometer input network documented in the sketch |
| USB cable/power source | Powers and programs the NodeMCU |

The sketch also recommends a 100 nF bypass capacitor across each IC's supply pins and defined logic levels for unused CMOS inputs. The wiring below describes the implementation documented in the firmware; confirm component orientation and the exact parts before reproducing it.

## Physical wiring

### Breadboard and common supply

The circuit uses the NodeMCU's **3V3** and **GND** connections as its shared supply and reference. Each IC has pin 14 connected to 3V3 and pin 7 connected to GND. All components share a common ground.

The voltage rails distribute these connections along the board. Each group of five connected holes forms a separate horizontal connection; the center gap separates the two halves. Rail continuity can differ between breadboards, so do not assume separated or split rails are already linked.

### Microcontroller pin map

| Signal | NodeMCU pin | ESP8266 GPIO | Configuration |
| --- | --- | --- | --- |
| Pushbutton A | D1 | GPIO5 | Input, external pull-down |
| DIP switch 1 / B | D2 | GPIO4 | Input, external pull-down |
| CD4071 OR output | D5 | GPIO14 | Input |
| CD4081 AND output | D7 | GPIO13 | Input |
| CD4069 NOT output | D0 | GPIO16 | Input |
| LED | D6 | GPIO12 | PWM output |
| Potentiometer | A0 | ADC input | Analog measurement |

The D1/D2/D5 labels are NodeMCU board labels, not raw GPIO numbers.

### Pushbutton and DIP switch inputs

Input A connects to D1. A 10 kΩ resistor connects this signal to GND, and pressing the button connects it to 3V3. Released is `0`; pressed is `1`.

Input B connects to D2. A second 10 kΩ resistor connects it to GND, and turning DIP switch 1 ON connects it to 3V3. OFF is `0`; ON is `1`.

These pull-down resistors prevent the inputs from floating when their switches are open. Firmware uses `INPUT`, preserving the external pull-down arrangement.

### Logic chip connections

The same A signal feeds the selected gate input on all three chips. B feeds the AND and OR chips.

| IC | Supply | Input connections | Output connection |
| --- | --- | --- | --- |
| CD4081 AND | Pin 14 → 3V3; pin 7 → GND | Pin 1 → A/D1; pin 2 → B/D2 | Pin 3 → D7 |
| CD4071 OR | Pin 14 → 3V3; pin 7 → GND | Pin 1 → A/D1; pin 2 → B/D2 | Pin 3 → D5 |
| CD4069 NOT | Pin 14 → 3V3; pin 7 → GND | Pin 1 → A/D1 | Pin 2 → D0 |

These connections use one gate from each IC. The remaining gates are not part of the lesson. Verify the pinout and supply requirements of the exact chip variants used. Keep unused CMOS inputs at defined levels.

### LED output

D6 connects through a **330 Ω series resistor** to the LED anode. The LED cathode connects to GND.

The LED is driven by the ESP8266, rather than being connected directly to a chip output. The firmware reads the selected physical chip output and uses that value to enable or disable PWM on D6. This allows the potentiometer to adjust brightness while preserving the gate's ON/OFF behavior.

### Potentiometer input

The sketch documents the potentiometer outer terminals connected to 3V3 and GND, with the wiper connected to A0 through a **330 kΩ series resistor**, plus **100 kΩ from A0 to GND**.

The firmware maps the measured ADC range **0–555** to PWM values **0–1023**, clamping readings outside that range. This uses the project's approximate measured endpoint rather than assuming the knob reaches an ADC reading of 1023.

```cpp
const int ADC_DIM = 0;
const int ADC_BRIGHT = 555;
brightness = constrain(map(lastAdc, ADC_DIM, ADC_BRIGHT, 0, 1023), 0L, 1023L);
```

The intended behavior is fully counterclockwise = dimmest. This mapping assumes the ADC reading increases clockwise; confirm the physical wiring and endpoints when reproducing the project. The original CircuitQuest sketch supplied for the redesign displayed A0 readings but did not implement PWM brightness control; PWM was added during the ON/OFF implementation.

Do not connect an arbitrary potentiometer voltage directly to A0: the permitted input depends on the exact board and its onboard input network. Disconnect power before changing wiring, and do not apply 5 V to the ESP8266 GPIO pins.

## Firmware implementation

The Arduino sketch is [ON_OFF_slayyy/ON_OFF_slayyy.ino](ON_OFF_slayyy/ON_OFF_slayyy.ino).

### Wi-Fi and web server

The ESP8266 operates in access-point mode:

```cpp
WiFi.mode(WIFI_AP);
WiFi.softAP("CircuitQuest", "<Wi-Fi password configured in the sketch>");
```

A phone or computer joins that network and opens **http://192.168.4.1**. The server listens on port 80. Internet access is not needed for the local lesson, and joining the microcontroller's network may cause the device to report that the network has no internet.

The original CircuitQuest access-point approach, server library, pin assignments, external pull-down inputs, and physical gate-reading functions were retained during the redesign.

### HTTP endpoints

| Endpoint | Method | Purpose |
| --- | --- | --- |
| `/` | GET | Serves the complete HTML/CSS/JavaScript page from flash |
| `/state` | GET | Returns physical inputs, physical gate outputs, selected gate, and latest ADC reading |
| `/select?gate=AND` | POST | Selects the physical AND output for LED control |
| `/select?gate=OR` | POST | Selects the physical OR output for LED control |
| `/select?gate=NOT` | POST | Selects the physical NOT output for LED control |
| `/favicon.ico` | GET | Returns an empty response |

`/state` returns `a`, `b`, `or`, `and`, `not`, `led`, `adc`, and `selected`. The `led` field represents the selected chip's logical output, not a measured LED brightness. At minimum PWM brightness, the LED can be dark even when that logical output is `1`.

The JSON response is formatted into a bounded `char[512]` buffer using `snprintf`, avoiding repeated dynamic `String` concatenation. The server library and selection argument handling still use their normal internal allocations.

### Physical output selection and PWM

`readSelectedOutput()` reads D7 for AND, D5 for OR, or D0 for NOT. It never calculates the output from A and B in software.

PWM is explicitly configured for a **0–1023 range at 1 kHz**. The loop samples A0 every **40 ms**, then sets PWM to the mapped brightness when the selected chip output is high, or to zero when it is low. It writes a new PWM value only when the required value changes.

The loop also calls `server.handleClient()` and `yield()`. Timing uses `millis()` rather than blocking delays, so brightness control and physical output selection continue without browser polling.

## Website implementation

The hardware website is embedded in the sketch as a single `const char PAGE[] PROGMEM` string and served with `server.send_P()`. The page lives in flash rather than being assembled into a large RAM string for each visitor.

It uses HTML, CSS, minimal vanilla JavaScript, inline SVG drawings, and system monospace text. The ON/OFF title uses small SVG rectangles for its pixel lettering. There are no frameworks, downloaded fonts, external images, CDNs, or external runtime dependencies.

The visual design uses a black background, white text, simple outlines, large live input/output digits, and red accents. Ground labels have black text on white backing; power labels have red text on white backing. Responsive sizing and wrapping adapt the page to phones and computers.

### Lesson sequence

The continuous page covers:

1. Welcome
2. Digital logic
3. Binary states
4. Breadboard connections
5. LED and pushbutton
6. DIP switch
7. Logic gates
8. Inputs and chips
9. AND gate
10. OR gate
11. NOT gate
12. Potentiometer
13. Pixel-art canvas
14. Conclusion

The physical circuit is the main interaction. There are no quizzes, forms, or locked lessons.

### Scrolling selects a real gate

The browser checks which section crosses a line at roughly 45% of the viewport height. A section must remain the candidate for at least **450 ms** before becoming active, which reduces gate changes caused by small scroll movements.

| Exercise | Selected physical output | Intended interaction |
| --- | --- | --- |
| LED and pushbutton | CD4071 OR | Set B OFF, then press A to light the LED |
| AND | CD4081 AND | Turn B ON and press A |
| OR | CD4071 OR | Turn B ON or press A |
| NOT | CD4069 NOT | Press A to make the output low |
| Potentiometer | CD4069 NOT | Release A so the output is high, then turn the knob |

The LED exercise still needs B OFF even though the small `DIP 1: OFF` label was removed from the page. With B ON, the OR output stays high regardless of the button. The potentiometer exercise uses a real high NOT output; firmware does not override a chip output to force the LED on.

### Conservative live updates

The five original hardware exercises and the pixel-art activity request live data. During an active exercise, requests normally occur **one second after the previous request sequence finishes**. Requests are serialized, each has a **3.5-second timeout**, and failures back off to a maximum **eight-second retry interval**. Hidden tabs stop polling.

The browser reads `/state` first and posts to `/select` only if the selected gate differs from the lesson's gate. After a selection it reads the state again. Outside an exercise, polling stops and the last selected gate remains in control.

The educational content remains readable during a temporary disconnect. Live feedback changes to an offline/retrying status rather than preventing progress. Very short button presses may happen between readings and therefore may not appear on screen.

Use one active lesson browser at a time: multiple browsers share the same hardware selection and can compete to change it.

## Pixel-art canvas

After the potentiometer lesson, visitors can paint an **8 × 8 pixel canvas** with the physical controls:

- **Potentiometer:** selects one of 64 cells, scanning left to right across each row from the top row to the bottom row.
- **Pushbutton A:** paints the selected cell once per press. Holding the button does not repeatedly paint.
- **DIP switch 1 / B:** OFF paints white; ON paints red. Painting an existing cell replaces its color.
- **Clear canvas:** resets the drawing in the current browser.

The canvas starts black. Drawings stay in browser memory while the page is open; they are not stored on the ESP8266 and reset on page reload. The selected row, column, and color appear below the canvas.

The firmware debounces the button for 25 ms without a blocking delay. It records each rising edge with the latest A0 sample and physical DIP value in a fixed eight-event ring buffer. `/state?art=1` adds `pressSeq` and `presses` (ordered `[sequence, adc, dip]` entries) to the normal JSON response. Regular `/state` requests keep the existing fields. Button events continue to be recorded even outside the canvas; the browser establishes a fresh event baseline when entering or returning to the activity so earlier lesson presses are not replayed.

The canvas polls at 500 ms after a request sequence finishes, only while its section is active and the tab is visible. Other exercises retain their one-second cadence. Failed requests back off to eight seconds. Buffering retains up to eight recent presses between successful reads; longer disconnects or faster input can lose earlier events, and the page reports missed taps when it detects a gap. Potentiometer selection uses the existing approximate 0–555 ADC calibration. The same physical NOT output remains selected during this activity, and LED brightness still follows the original PWM mapping.

The GitHub Pages preview offers a separate, clearly labeled **click/tap demo** with a Color button. Keyboard users can focus the canvas, move with arrow keys, and paint with Space or Enter. It makes no hardware requests and does not claim its pixels are live circuit measurements.

## Public preview and GitHub Pages

The repository's [index.html](index.html) is a standalone presentation of the website. GitHub Pages publishes it from the **root of the `main` branch** at:

**https://isabelzulawski.github.io/ON-OFF/**

The preview includes the labeled circuit photo immediately before “What is a breadboard?”. The photo is responsive, loads lazily, and opens at full size when selected. It is stored locally in this repository at `assets/labeled-circuit.jpg`; it is not embedded in the ESP8266 firmware.

The preview preserves the lessons and drawings, removes the hardware JavaScript and network requests, and adds a local click/tap pixel-art demo. Its input/output values are dashes, and a visible notice says live hardware readings are unavailable. It does not simulate measurements or remotely control the breadboard.

The two versions are maintained separately:

| Version | Location | Hardware connection |
| --- | --- | --- |
| Hardware website | HTML inside the `.ino`; served at `192.168.4.1` | Reads and selects real gates over CircuitQuest Wi-Fi |
| Public preview | Repository `index.html`; served by GitHub Pages | Static lesson preview, no circuit connection |

Changing the firmware's embedded HTML does not automatically update `index.html`, and changing `index.html` does not update the firmware. Keep both versions aligned when revising the lesson.

## Upload and run

1. Install Arduino IDE and the ESP8266 board support package.
2. Open `ON_OFF_slayyy/ON_OFF_slayyy.ino`. Keep the sketch file inside its matching `ON_OFF_slayyy` folder.
3. Select **NodeMCU 1.0 (ESP-12E Module)** and the board's serial port.
4. Upload the sketch using a USB data cable.
5. Power the assembled circuit and join **CircuitQuest** on a phone or computer using the Wi-Fi password configured in the sketch.
6. Open **http://192.168.4.1** and scroll through the lessons.
7. If needed, open Serial Monitor at **115200 baud** to see the access-point address and gate-selection messages.

The Wi-Fi name remains CircuitQuest even though the educational website is named ON/OFF.

## Verification and limitations

Checks performed during development included JavaScript syntax checks, mocked tests for section dwell and serialized polling/selection, static checks for the lesson count and offline assets, flash-serving and PWM configuration checks, and preservation of the original sketch backup in the development deliverables. The GitHub Pages build completed successfully, and its public HTTPS page was fetched to verify the original 13 sections and the hardware-unavailable notice; the pixel-art activity brings the page to 14 sections.

The pixel-art extension passed JavaScript syntax checks, mocked tests for captured positions/colors, duplicate events, reboot baselines, missed-tap reporting, polling isolation, and preview controls; and C++ host tests with stubbed ESP8266 interfaces for button debouncing, event buffering, bounded JSON, and the physical-output/PWM path. Its click/tap demo was also checked in a browser at desktop and 390-pixel phone widths, including painting, color switching, keyboard input, and clearing. The C++ host checks are not an ESP8266 toolchain compilation. These checks do **not** establish real-hardware performance. Arduino compilation, device rendering, measured RAM/flash usage, physical gate behavior, knob direction, and long-term Wi-Fi stability were not independently verified in this development session.

For hardware validation, check the following on the assembled circuit:

- With B OFF, pressing A lights the LED in the pushbutton lesson.
- AND produces a high output only when both inputs are high.
- OR produces a high output when either input is high.
- NOT follows A only, becoming low when A is pressed.
- With A released in the potentiometer lesson, the knob changes LED brightness in the intended direction.
- Wi-Fi remains stable through a full lesson, and live feedback recovers after a temporary disconnect.

## Repository contents

```text
ON-OFF/
├── ON_OFF_slayyy/
│   └── ON_OFF_slayyy.ino   # ESP8266 firmware and hardware-connected website
├── assets/
│   └── labeled-circuit.jpg # Labeled circuit photograph
├── index.html             # Public, hardware-free website preview
├── onoff_bb.jpeg           # Circuit photograph
└── README.md              # Project implementation and setup
```

