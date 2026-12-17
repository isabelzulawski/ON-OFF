#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

/*
  CircuitQuest — Select a REAL logic gate from your phone
  Board: NodeMCU 1.0 (ESP-12E Module) / ESP8266

  ACTIVE-HIGH INPUTS (EXTERNAL PULL-DOWNS REQUIRED):
    D1: button signal, 10k resistor from D1 to GND; button connects D1 to 3V3 when pressed
    D2: DIP switch signal, 10k resistor from D2 to GND; switch connects D2 to 3V3 when ON

  CMOS ICs (verify your exact chip variants support 3.3 V):
    CD4071 OR:  pin 14 -> 3V3, pin 7 -> GND, pin 1 -> D1, pin 2 -> D2, pin 3 -> D5
    CD4081 AND: pin 14 -> 3V3, pin 7 -> GND, pin 1 -> D1, pin 2 -> D2, pin 3 -> D7
    CD4069 NOT: pin 14 -> 3V3, pin 7 -> GND, pin 1 -> D1, pin 2 -> D0

  D6 -> 330-ohm resistor -> LED anode; LED cathode -> GND
  A0: existing protected potentiometer connection (330k series from wiper;
      100k from A0 to GND; potentiometer outer terminals at 3V3 and GND)

  All ICs share GND. Tie UNUSED CMOS INPUTS to a defined logic level.
  Add 100 nF bypass capacitor from VDD to VSS per IC if available.
  Disconnect USB before rewiring. Never apply 5 V to GPIO.

  IMPORTANT: All physical gates operate in parallel. Selecting a gate on the
  webpage only chooses which REAL gate output the ESP8266 uses for the LED
  and which gate the webpage highlights. No physical wires are switched.
*/

const uint8_t BUTTON_PIN = D1;
const uint8_t DIP_PIN = D2;
const uint8_t OR_PIN = D5;
const uint8_t AND_PIN = D7;
const uint8_t NOT_PIN = D0;
const uint8_t LED_PIN = D6;

ESP8266WebServer server(80);
enum Gate : uint8_t { GATE_AND = 0, GATE_OR = 1, GATE_NOT = 2 };
Gate selectedGate = GATE_OR;

// ADC calibration supplied by the user; confirm direction on the physical board.
const int ADC_DIM = 0;
const int ADC_BRIGHT = 555;
int lastAdc = 0;
int brightness = 0;

struct PixelPress { uint32_t seq; uint16_t adc; uint8_t b; };
PixelPress pixelPresses[8] = {};
uint32_t pressSeq = 0;
uint8_t pressHead = 0, pressCount = 0;
bool buttonCandidate = false, buttonStable = false;
unsigned long buttonChangedAt = 0;

void sampleArtButton() {
  const bool raw = digitalRead(BUTTON_PIN) != LOW;
  const unsigned long now = millis();
  if (raw != buttonCandidate) {
    buttonCandidate = raw;
    buttonChangedAt = now;
  }
  if (buttonCandidate != buttonStable && now - buttonChangedAt >= 25) {
    buttonStable = buttonCandidate;
    if (buttonStable) {
      PixelPress &event = pixelPresses[pressHead];
      event.seq = ++pressSeq;
      event.adc = static_cast<uint16_t>(lastAdc);
      event.b = digitalRead(DIP_PIN) ? 1 : 0;
      pressHead = (pressHead + 1) % 8;
      if (pressCount < 8) ++pressCount;
    }
  }
}

const char PAGE[] PROGMEM = R"PAGE(
<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><link rel="icon" href="data:,"><title>ON/OFF</title><style>*{box-sizing:border-box}html{color-scheme:dark}body{margin:0;background:#000;color:#fff;font-family:monospace;font-size:18px;line-height:1.65}main{max-width:1000px;margin:auto;padding:0 7%}section{min-height:85vh;padding:90px 0;border-bottom:1px solid #444;display:flex;flex-direction:column;justify-content:center}h1,h2,.end,.binary b{font-family:monospace;font-weight:900;letter-spacing:-.055em;line-height:1.08}h1{font-size:clamp(72px,17vw,160px);margin:0}h2{font-size:clamp(32px,6vw,64px);margin:0 0 28px}p{max-width:720px;margin:12px 0}#welcome{min-height:100svh;text-align:center;align-items:center;position:relative}#welcome p{font-size:clamp(16px,3vw,24px)}a{color:inherit}.scroll{position:absolute;bottom:35px;text-decoration:none;font-size:14px}.binary{display:grid;grid-template-columns:1fr 1fr;gap:18px;margin:25px 0}.binary>div{border:1px solid white;padding:28px;line-height:1.8}.binary>div+div{background:#d71920;border-color:#d71920}.binary b{display:block;font-size:100px;margin-bottom:15px}.try{font-size:clamp(23px,3vw,32px);font-weight:bold;border-left:3px solid white;padding-left:20px;margin:28px 0}.gate{width:150px;height:120px;margin:20px 0}.symbols{display:flex;gap:25px;flex-wrap:wrap}.board{width:100%;max-width:420px;margin:25px auto}li{margin:15px 0}.live,small{font-size:14px}.live{min-height:28px}.live .one{color:#ff3038}meter{width:100%;max-width:300px;margin-top:15px;accent-color:white}.end{font-size:48px;margin-top:70px}@media(max-width:420px){.binary{grid-template-columns:1fr}section{padding:65px 0}body{font-size:16px}}figure{margin:0}figcaption{text-align:center;font-size:18px;font-weight:bold}.gate{width:min(100%,350px);height:auto;margin:24px 0}.gate svg{display:block;width:100%}.symbols{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:16px}.symbols .gate{width:100%}.components{display:flex;gap:30px;flex-wrap:wrap;margin:20px 0}.component{display:block;width:180px;max-width:100%;height:130px}.live{display:flex;flex-wrap:wrap;gap:16px;margin:24px 0;min-height:120px;font-size:16px}.live>div{flex:1;min-width:75px;border:1px solid #666;padding:12px;text-align:center}.live small{display:block;font-size:14px}.live span{display:block;font-size:clamp(64px,12vw,104px);font-weight:bold;line-height:1.1}meter{height:32px}.end{max-width:800px}.word-ground{color:#000;background:#fff;padding:0 .16em;box-decoration-break:clone;-webkit-box-decoration-break:clone}.word-power{color:#ff3038;background:#fff;padding:0 .16em;box-decoration-break:clone;-webkit-box-decoration-break:clone}.chips{display:flex;flex-wrap:wrap;gap:16px;margin:20px 0}.chips .component{width:160px}u{text-underline-offset:.16em;text-decoration-thickness:2px}#art-canvas{display:block;width:100%;max-width:480px;height:auto;aspect-ratio:1;border:1px solid #777;margin:24px 0 0;image-rendering:pixelated;touch-action:manipulation}#art .live{font-size:16px;min-height:28px;margin:12px 0} .art-controls{display:flex;gap:12px;flex-wrap:wrap;margin:16px 0}.art-controls button{background:#000;color:#fff;border:1px solid #fff;font:inherit;font-size:16px;padding:12px 16px;cursor:pointer}.art-controls button:focus-visible,#art-canvas:focus-visible{outline:3px solid white;outline-offset:4px}</style><body><main><section id="welcome"><h1 aria-label="ON/OFF" style="width:100%"><svg viewBox="0 0 24 5" aria-hidden="true" style="width:100%;height:auto;fill:currentColor;shape-rendering:crispEdges"><rect x="0" y="0" width="1" height="1"/><rect x="1" y="0" width="1" height="1"/><rect x="2" y="0" width="1" height="1"/><rect x="0" y="1" width="1" height="1"/><rect x="2" y="1" width="1" height="1"/><rect x="0" y="2" width="1" height="1"/><rect x="2" y="2" width="1" height="1"/><rect x="0" y="3" width="1" height="1"/><rect x="2" y="3" width="1" height="1"/><rect x="0" y="4" width="1" height="1"/><rect x="1" y="4" width="1" height="1"/><rect x="2" y="4" width="1" height="1"/><rect x="4" y="0" width="1" height="1"/><rect x="7" y="0" width="1" height="1"/><rect x="4" y="1" width="1" height="1"/><rect x="5" y="1" width="1" height="1"/><rect x="7" y="1" width="1" height="1"/><rect x="4" y="2" width="1" height="1"/><rect x="6" y="2" width="1" height="1"/><rect x="7" y="2" width="1" height="1"/><rect x="4" y="3" width="1" height="1"/><rect x="7" y="3" width="1" height="1"/><rect x="4" y="4" width="1" height="1"/><rect x="7" y="4" width="1" height="1"/><rect x="11" y="0" width="1" height="1"/><rect x="11" y="1" width="1" height="1"/><rect x="10" y="2" width="1" height="1"/><rect x="9" y="3" width="1" height="1"/><rect x="9" y="4" width="1" height="1"/><rect x="13" y="0" width="1" height="1"/><rect x="14" y="0" width="1" height="1"/><rect x="15" y="0" width="1" height="1"/><rect x="13" y="1" width="1" height="1"/><rect x="15" y="1" width="1" height="1"/><rect x="13" y="2" width="1" height="1"/><rect x="15" y="2" width="1" height="1"/><rect x="13" y="3" width="1" height="1"/><rect x="15" y="3" width="1" height="1"/><rect x="13" y="4" width="1" height="1"/><rect x="14" y="4" width="1" height="1"/><rect x="15" y="4" width="1" height="1"/><rect x="17" y="0" width="1" height="1"/><rect x="18" y="0" width="1" height="1"/><rect x="19" y="0" width="1" height="1"/><rect x="17" y="1" width="1" height="1"/><rect x="17" y="2" width="1" height="1"/><rect x="18" y="2" width="1" height="1"/><rect x="17" y="3" width="1" height="1"/><rect x="17" y="4" width="1" height="1"/><rect x="21" y="0" width="1" height="1"/><rect x="22" y="0" width="1" height="1"/><rect x="23" y="0" width="1" height="1"/><rect x="21" y="1" width="1" height="1"/><rect x="21" y="2" width="1" height="1"/><rect x="22" y="2" width="1" height="1"/><rect x="21" y="3" width="1" height="1"/><rect x="21" y="4" width="1" height="1"/></svg></h1><p>Learn the basics of Digital Logic.</p><a href="#logic" class="scroll">scroll down to begin ↓</a></section><section id="logic"><h2>What is digital logic?</h2><p><strong>Digital logic</strong> is a system of rules and electronic circuits that processes information using two discrete binary states: <strong>0 (FALSE/low voltage/<span class="word-ground">ground</span>)</strong> and <strong>1 (TRUE/high voltage/<span class="word-power">power</span>)</strong>.</p></section><section><h2>Everything is just 0s and 1s.</h2><div class="binary"><div><b>0</b><span class="word-ground">GROUND</span><br>OFF / LOW</div><div><b>1</b><span class="word-power">POWER</span><br>ON / HIGH</div></div><p>Digital circuits use two states, 0 and 1, to represent and process information. By combining these simple signals, computers can perform complex operations.</p></section><section><h2>What is a breadboard?</h2><p>Inspect the breadboard in front of you. There are a lot of cool components wired onto it, but let's first focus on the board itself.</p><p>A breadboard lets you build and test circuits without soldering. Its holes contain hidden metal connections, allowing electricity to flow between components.</p><svg class="board" viewBox="0 0 340 240" role="img" aria-label="Breadboard: four separate vertical rails and separate horizontal groups of five holes"><g fill="none" stroke="white"><path d="M15 35V220"/><path d="M35 35V220"/><path d="M305 35V220"/><path d="M325 35V220"/><path d="M65 45h80"/><circle cx="65" cy="45" r="3" fill="black"/><circle cx="85" cy="45" r="3" fill="black"/><circle cx="105" cy="45" r="3" fill="black"/><circle cx="125" cy="45" r="3" fill="black"/><circle cx="145" cy="45" r="3" fill="black"/><path d="M195 45h80"/><circle cx="195" cy="45" r="3" fill="black"/><circle cx="215" cy="45" r="3" fill="black"/><circle cx="235" cy="45" r="3" fill="black"/><circle cx="255" cy="45" r="3" fill="black"/><circle cx="275" cy="45" r="3" fill="black"/><path d="M65 70h80"/><circle cx="65" cy="70" r="3" fill="black"/><circle cx="85" cy="70" r="3" fill="black"/><circle cx="105" cy="70" r="3" fill="black"/><circle cx="125" cy="70" r="3" fill="black"/><circle cx="145" cy="70" r="3" fill="black"/><path d="M195 70h80"/><circle cx="195" cy="70" r="3" fill="black"/><circle cx="215" cy="70" r="3" fill="black"/><circle cx="235" cy="70" r="3" fill="black"/><circle cx="255" cy="70" r="3" fill="black"/><circle cx="275" cy="70" r="3" fill="black"/><path d="M65 95h80"/><circle cx="65" cy="95" r="3" fill="black"/><circle cx="85" cy="95" r="3" fill="black"/><circle cx="105" cy="95" r="3" fill="black"/><circle cx="125" cy="95" r="3" fill="black"/><circle cx="145" cy="95" r="3" fill="black"/><path d="M195 95h80"/><circle cx="195" cy="95" r="3" fill="black"/><circle cx="215" cy="95" r="3" fill="black"/><circle cx="235" cy="95" r="3" fill="black"/><circle cx="255" cy="95" r="3" fill="black"/><circle cx="275" cy="95" r="3" fill="black"/><path d="M65 120h80"/><circle cx="65" cy="120" r="3" fill="black"/><circle cx="85" cy="120" r="3" fill="black"/><circle cx="105" cy="120" r="3" fill="black"/><circle cx="125" cy="120" r="3" fill="black"/><circle cx="145" cy="120" r="3" fill="black"/><path d="M195 120h80"/><circle cx="195" cy="120" r="3" fill="black"/><circle cx="215" cy="120" r="3" fill="black"/><circle cx="235" cy="120" r="3" fill="black"/><circle cx="255" cy="120" r="3" fill="black"/><circle cx="275" cy="120" r="3" fill="black"/><path d="M65 145h80"/><circle cx="65" cy="145" r="3" fill="black"/><circle cx="85" cy="145" r="3" fill="black"/><circle cx="105" cy="145" r="3" fill="black"/><circle cx="125" cy="145" r="3" fill="black"/><circle cx="145" cy="145" r="3" fill="black"/><path d="M195 145h80"/><circle cx="195" cy="145" r="3" fill="black"/><circle cx="215" cy="145" r="3" fill="black"/><circle cx="235" cy="145" r="3" fill="black"/><circle cx="255" cy="145" r="3" fill="black"/><circle cx="275" cy="145" r="3" fill="black"/><path d="M65 170h80"/><circle cx="65" cy="170" r="3" fill="black"/><circle cx="85" cy="170" r="3" fill="black"/><circle cx="105" cy="170" r="3" fill="black"/><circle cx="125" cy="170" r="3" fill="black"/><circle cx="145" cy="170" r="3" fill="black"/><path d="M195 170h80"/><circle cx="195" cy="170" r="3" fill="black"/><circle cx="215" cy="170" r="3" fill="black"/><circle cx="235" cy="170" r="3" fill="black"/><circle cx="255" cy="170" r="3" fill="black"/><circle cx="275" cy="170" r="3" fill="black"/><path d="M65 195h80"/><circle cx="65" cy="195" r="3" fill="black"/><circle cx="85" cy="195" r="3" fill="black"/><circle cx="105" cy="195" r="3" fill="black"/><circle cx="125" cy="195" r="3" fill="black"/><circle cx="145" cy="195" r="3" fill="black"/><path d="M195 195h80"/><circle cx="195" cy="195" r="3" fill="black"/><circle cx="215" cy="195" r="3" fill="black"/><circle cx="235" cy="195" r="3" fill="black"/><circle cx="255" cy="195" r="3" fill="black"/><circle cx="275" cy="195" r="3" fill="black"/><path d="M65 220h80"/><circle cx="65" cy="220" r="3" fill="black"/><circle cx="85" cy="220" r="3" fill="black"/><circle cx="105" cy="220" r="3" fill="black"/><circle cx="125" cy="220" r="3" fill="black"/><circle cx="145" cy="220" r="3" fill="black"/><path d="M195 220h80"/><circle cx="195" cy="220" r="3" fill="black"/><circle cx="215" cy="220" r="3" fill="black"/><circle cx="235" cy="220" r="3" fill="black"/><circle cx="255" cy="220" r="3" fill="black"/><circle cx="275" cy="220" r="3" fill="black"/></g><g fill="white" font-family="monospace" font-size="14"><text x="10" y="20">+</text><text x="30" y="20">−</text><text x="300" y="20">+</text><text x="320" y="20">−</text></g></svg><h2>How is a breadboard connected?</h2><ul><li><strong>Voltage rails (+ and −):</strong> The long strips along the sides are electrically connected <strong>vertically</strong>, supplying <span class="word-power">power</span> and <span class="word-ground">ground</span>.</li><li><strong>Rows:</strong> Groups of five holes are electrically connected <strong>horizontally</strong>.</li><li><strong>Center gap:</strong> Separates the two sides.</li></ul></section><section data-gate="OR"><h2>Meet the LED and Pushbutton</h2><div class="components"><figure><svg class="component" viewBox="0 0 180 130" role="img" aria-label="LED"><g fill="none" stroke="currentColor" stroke-width="2"><path d="M65 75V45A25 25 0 0 1 115 45V75ZM60 75H120V83H60ZM77 83V120M103 83V110M73 47V64M122 26L140 8M133 40L155 25"/></g></svg><figcaption>LED</figcaption></figure><figure><svg class="component" viewBox="0 0 180 130" role="img" aria-label="Pushbutton"><g fill="none" stroke="currentColor" stroke-width="2"><path d="M45 50L65 30H120L140 50V95H45ZM45 50H140M58 95V118M125 95V118M45 65H28M140 65H157"/><ellipse cx="92" cy="40" rx="18" ry="10"/></g></svg><figcaption>Pushbutton</figcaption></figure></div><p><strong>LED:</strong> A small light that turns on when current flows through it.</p><p><strong>Pushbutton:</strong> A switch that completes a connection when pressed.</p><p class="try">Try pressing the button to make the LED light up.</p><div class="live" aria-live="polite">—</div></section><section><h2>Meet the DIP Switch</h2><svg class="component" viewBox="0 0 180 130" role="img" aria-label="DIP switch, position 1 highlighted"><g fill="none" stroke="currentColor" stroke-width="2"><rect x="22" y="23" width="136" height="85"/><path d="M41 23V12M41 108V120"/><rect x="35" y="46" width="12" height="42"/><rect x="35" y="48" width="12" height="12" fill="currentColor"/><path d="M73 23V12M73 108V120"/><rect x="67" y="46" width="12" height="42"/><rect x="67" y="74" width="12" height="12"/><path d="M105 23V12M105 108V120"/><rect x="99" y="46" width="12" height="42"/><rect x="99" y="74" width="12" height="12"/><path d="M137 23V12M137 108V120"/><rect x="131" y="46" width="12" height="42"/><rect x="131" y="74" width="12" height="12"/></g><g fill="currentColor" font-family="monospace" font-size="12"><text x="37" y="102">1</text><text x="69" y="102">2</text><text x="101" y="102">3</text><text x="133" y="102">4</text></g></svg><p><strong>DIP Switch:</strong> A set of small switches that can each be turned ON or OFF.</p><p>We'll use this later!</p></section><section><h2>What is a logic gate?</h2><p>A <strong>logic gate</strong> is an electronic circuit that takes one or more binary inputs (0 or 1) and produces a binary output based on a specific rule.</p><p>We'll explore three types:</p><p><strong>AND — OR — NOT</strong></p><div class="symbols"><figure class="gate"><svg viewBox="0 0 250 100" role="img" aria-label="AND gate, inputs A and B and output"><g fill="none" stroke="currentColor" stroke-width="2"><path d="M95 20H135A30 30 0 0 1 135 80H95Z"/><path d="M65 33H98M65 67H98M165 50H190"/></g><g fill="currentColor" font-family="monospace" font-size="12"><text x="2" y="37">Input A</text><text x="2" y="71">Input B</text><text x="195" y="54">Output</text></g></svg><figcaption>AND</figcaption></figure><figure class="gate"><svg viewBox="0 0 250 100" role="img" aria-label="OR gate, inputs A and B and output"><g fill="none" stroke="currentColor" stroke-width="2"><path d="M90 20Q135 17 165 50Q135 83 90 80Q112 50 90 20Z"/><path d="M65 33H98M65 67H98M165 50H190"/></g><g fill="currentColor" font-family="monospace" font-size="12"><text x="2" y="37">Input A</text><text x="2" y="71">Input B</text><text x="195" y="54">Output</text></g></svg><figcaption>OR</figcaption></figure><figure class="gate"><svg viewBox="0 0 250 100" role="img" aria-label="NOT gate, input A and output"><g fill="none" stroke="currentColor" stroke-width="2"><path d="M95 20L155 50L95 80Z"/><circle cx="161" cy="50" r="6"/><path d="M65 50H95M167 50H190"/></g><g fill="currentColor" font-family="monospace" font-size="12"><text x="2" y="54">Input A</text><text x="195" y="54">Output</text></g></svg><figcaption>NOT</figcaption></figure></div></section><section><h2>Meet Your Inputs</h2><p>Think of the <strong>push button as input A</strong> and <strong>Switch 1 on the DIP switch as input B</strong>. While there are four switches, this demo will only use Switch 1.</p><p>The three small black components on your breadboard are called <strong>chips</strong>. Each contains tiny electronic circuits that perform a specific function.</p><div class="chips"><svg class="component" viewBox="0 0 180 130" role="img" aria-label="CD4081 chip"><g fill="none" stroke="currentColor" stroke-width="2"><rect x="45" y="18" width="90" height="95"/><path d="M80 18a10 10 0 0 0 20 0"/><path d="M28 30H45M135 30H152"/><path d="M28 42H45M135 42H152"/><path d="M28 54H45M135 54H152"/><path d="M28 66H45M135 66H152"/><path d="M28 78H45M135 78H152"/><path d="M28 90H45M135 90H152"/><path d="M28 102H45M135 102H152"/></g><text x="90" y="72" fill="currentColor" text-anchor="middle" font-family="monospace" font-size="15">CD4081</text></svg><svg class="component" viewBox="0 0 180 130" role="img" aria-label="CD4071 chip"><g fill="none" stroke="currentColor" stroke-width="2"><rect x="45" y="18" width="90" height="95"/><path d="M80 18a10 10 0 0 0 20 0"/><path d="M28 30H45M135 30H152"/><path d="M28 42H45M135 42H152"/><path d="M28 54H45M135 54H152"/><path d="M28 66H45M135 66H152"/><path d="M28 78H45M135 78H152"/><path d="M28 90H45M135 90H152"/><path d="M28 102H45M135 102H152"/></g><text x="90" y="72" fill="currentColor" text-anchor="middle" font-family="monospace" font-size="15">CD4071</text></svg><svg class="component" viewBox="0 0 180 130" role="img" aria-label="CD4069 chip"><g fill="none" stroke="currentColor" stroke-width="2"><rect x="45" y="18" width="90" height="95"/><path d="M80 18a10 10 0 0 0 20 0"/><path d="M28 30H45M135 30H152"/><path d="M28 42H45M135 42H152"/><path d="M28 54H45M135 54H152"/><path d="M28 66H45M135 66H152"/><path d="M28 78H45M135 78H152"/><path d="M28 90H45M135 90H152"/><path d="M28 102H45M135 102H152"/></g><text x="90" y="72" fill="currentColor" text-anchor="middle" font-family="monospace" font-size="15">CD4069</text></svg></div><p>Our three chips contain the <strong>AND, OR, and NOT gates</strong>. Each follows a different rule to process 0s and 1s.</p></section><section data-gate="AND"><h2>Meet the AND Gate</h2><p>The <strong>AND gate</strong> outputs <strong>1 only when both inputs are 1</strong>. Otherwise, it outputs 0.</p><figure class="gate"><svg viewBox="0 0 250 100" role="img" aria-label="AND gate, inputs A and B and output"><g fill="none" stroke="currentColor" stroke-width="2"><path d="M95 20H135A30 30 0 0 1 135 80H95Z"/><path d="M65 33H98M65 67H98M165 50H190"/></g><g fill="currentColor" font-family="monospace" font-size="12"><text x="2" y="37">Input A</text><text x="2" y="71">Input B</text><text x="195" y="54">Output</text></g></svg><figcaption>AND</figcaption></figure><p class="try">Try turning the DIP switch ON <u>AND</u> try pressing the button to light up the LED.</p><div class="live" aria-live="polite">—</div></section><section data-gate="OR"><h2>Meet the OR Gate</h2><p>The <strong>OR gate</strong> outputs <strong>1 when at least one input is 1</strong>. It only outputs 0 when both inputs are 0.</p><figure class="gate"><svg viewBox="0 0 250 100" role="img" aria-label="OR gate, inputs A and B and output"><g fill="none" stroke="currentColor" stroke-width="2"><path d="M90 20Q135 17 165 50Q135 83 90 80Q112 50 90 20Z"/><path d="M65 33H98M65 67H98M165 50H190"/></g><g fill="currentColor" font-family="monospace" font-size="12"><text x="2" y="37">Input A</text><text x="2" y="71">Input B</text><text x="195" y="54">Output</text></g></svg><figcaption>OR</figcaption></figure><p class="try">Try turning the DIP switch ON <u>OR</u> try pressing the button to light up the LED.</p><div class="live" aria-live="polite">—</div></section><section data-gate="NOT"><h2>Meet the NOT Gate</h2><p>The <strong>NOT gate</strong> outputs the opposite of the input. If the input is 1, the output is 0. If the input is 0, the output is 1.</p><figure class="gate"><svg viewBox="0 0 250 100" role="img" aria-label="NOT gate, input A and output"><g fill="none" stroke="currentColor" stroke-width="2"><path d="M95 20L155 50L95 80Z"/><circle cx="161" cy="50" r="6"/><path d="M65 50H95M167 50H190"/></g><g fill="currentColor" font-family="monospace" font-size="12"><text x="2" y="54">Input A</text><text x="195" y="54">Output</text></g></svg><figcaption>NOT</figcaption></figure><p class="try">Try pressing the button to <u>NOT</u> turn on the LED.</p><div class="live" aria-live="polite">—</div></section><section id="pot" data-gate="NOT"><h2>Meet the Potentiometer</h2><svg class="component" viewBox="0 0 180 130" role="img" aria-label="Potentiometer with a turning knob and three terminals"><g fill="none" stroke="currentColor" stroke-width="2"><circle cx="90" cy="58" r="38"/><circle cx="90" cy="58" r="27"/><path d="M90 58L106 38M68 90V119M90 96V119M112 90V119M39 58A51 51 0 0 1 141 58M135 50L141 58L147 50"/></g></svg><p>A <strong>potentiometer</strong> is a variable resistor that lets you control how much voltage is sent to a circuit.</p><p class="try">Try turning the potentiometer to adjust the brightness of the LED.</p><div class="live" aria-live="polite">—</div><small>Button: RELEASED</small><meter min="0" max="555" value="0" aria-label="Potentiometer brightness"></meter></section><section id="art" data-gate="NOT"><h2>Make pixel art</h2><p>Turn the potentiometer to choose a pixel. Press the button to paint it.</p><p>DIP switch 1: OFF = white. ON = red.</p><canvas id="art-canvas" width="320" height="320" role="img" aria-label="8 by 8 pixel art canvas">8 by 8 pixel art canvas</canvas><div class="live" role="status" aria-live="polite">Waiting for hardware…</div><div class="art-controls"><button type="button" id="art-clear">Clear canvas</button></div></section><section><h2>Look how much you can do with just a few components!</h2><p>These simple circuits form the foundation of how all digital electronics work.</p><div class="end" role="img" aria-label="ON/OFF"><svg viewBox="0 0 24 5" aria-hidden="true" style="width:100%;height:auto;fill:currentColor;shape-rendering:crispEdges"><rect x="0" y="0" width="1" height="1"/><rect x="1" y="0" width="1" height="1"/><rect x="2" y="0" width="1" height="1"/><rect x="0" y="1" width="1" height="1"/><rect x="2" y="1" width="1" height="1"/><rect x="0" y="2" width="1" height="1"/><rect x="2" y="2" width="1" height="1"/><rect x="0" y="3" width="1" height="1"/><rect x="2" y="3" width="1" height="1"/><rect x="0" y="4" width="1" height="1"/><rect x="1" y="4" width="1" height="1"/><rect x="2" y="4" width="1" height="1"/><rect x="4" y="0" width="1" height="1"/><rect x="7" y="0" width="1" height="1"/><rect x="4" y="1" width="1" height="1"/><rect x="5" y="1" width="1" height="1"/><rect x="7" y="1" width="1" height="1"/><rect x="4" y="2" width="1" height="1"/><rect x="6" y="2" width="1" height="1"/><rect x="7" y="2" width="1" height="1"/><rect x="4" y="3" width="1" height="1"/><rect x="7" y="3" width="1" height="1"/><rect x="4" y="4" width="1" height="1"/><rect x="7" y="4" width="1" height="1"/><rect x="11" y="0" width="1" height="1"/><rect x="11" y="1" width="1" height="1"/><rect x="10" y="2" width="1" height="1"/><rect x="9" y="3" width="1" height="1"/><rect x="9" y="4" width="1" height="1"/><rect x="13" y="0" width="1" height="1"/><rect x="14" y="0" width="1" height="1"/><rect x="15" y="0" width="1" height="1"/><rect x="13" y="1" width="1" height="1"/><rect x="15" y="1" width="1" height="1"/><rect x="13" y="2" width="1" height="1"/><rect x="15" y="2" width="1" height="1"/><rect x="13" y="3" width="1" height="1"/><rect x="15" y="3" width="1" height="1"/><rect x="13" y="4" width="1" height="1"/><rect x="14" y="4" width="1" height="1"/><rect x="15" y="4" width="1" height="1"/><rect x="17" y="0" width="1" height="1"/><rect x="18" y="0" width="1" height="1"/><rect x="19" y="0" width="1" height="1"/><rect x="17" y="1" width="1" height="1"/><rect x="17" y="2" width="1" height="1"/><rect x="18" y="2" width="1" height="1"/><rect x="17" y="3" width="1" height="1"/><rect x="17" y="4" width="1" height="1"/><rect x="21" y="0" width="1" height="1"/><rect x="22" y="0" width="1" height="1"/><rect x="23" y="0" width="1" height="1"/><rect x="21" y="1" width="1" height="1"/><rect x="21" y="2" width="1" height="1"/><rect x="22" y="2" width="1" height="1"/><rect x="21" y="3" width="1" height="1"/><rect x="21" y="4" width="1" height="1"/></svg></div></section></main><script>const artCanvas=document.getElementById('art-canvas'),artContext=artCanvas.getContext('2d');
const pixels=new Uint8Array(64);let cursor=-1,artSeq=null;
const pixelFor=adc=>Math.min(63,Math.max(0,Math.floor(Number(adc)*64/556)));
function drawArt(){
 artContext.fillStyle='#000';artContext.fillRect(0,0,320,320);
 for(let i=0;i<64;i++){const x=i%8*40,y=Math.floor(i/8)*40;
  if(pixels[i]){artContext.fillStyle=pixels[i]===2?'#d71920':'#fff';artContext.fillRect(x+1,y+1,38,38)}
  artContext.strokeStyle='#444';artContext.lineWidth=1;artContext.strokeRect(x+.5,y+.5,39,39);
 }
 if(cursor>=0){const x=cursor%8*40,y=Math.floor(cursor/8)*40;artContext.strokeStyle='#fff';artContext.lineWidth=2;artContext.strokeRect(x+4,y+4,32,32)}
}
document.getElementById('art-clear').addEventListener('click',()=>{pixels.fill(0);drawArt()});
drawArt();
function updateArt(s){
 cursor=pixelFor(s.adc);
 if(!Number.isInteger(s.pressSeq)||!Array.isArray(s.presses)){drawArt();document.querySelector('#art .live').textContent='Upload the latest sketch to paint.';return}
 let missed=false;
 if(artSeq!==null&&s.pressSeq>=artSeq){
  const fresh=s.presses.filter(p=>p[0]>artSeq);
  missed=fresh.length>0&&fresh[0][0]>artSeq+1;
  for(const p of fresh)pixels[pixelFor(p[1])]=p[2]?2:1;
 }
 artSeq=s.pressSeq;drawArt();
 const color=s.b?'Red':'White',row=Math.floor(cursor/8)+1,column=cursor%8+1;
 document.querySelector('#art .live').textContent='Row '+row+' · Column '+column+' · '+color+(missed?' · Some taps missed':'');
 artCanvas.setAttribute('aria-label','8 by 8 pixel art canvas. Selected row '+row+', column '+column+'. Color '+color+'.');
}
const sections=[...document.querySelectorAll('section')];
let active=null,candidate=null,since=0,busy=false,timer=0,failures=0;
const pause=()=>{clearTimeout(timer);timer=0};
function locate(){
 if(document.hidden)return;
 const line=innerHeight*.45;
 const next=sections.find(s=>{const r=s.getBoundingClientRect();return r.top<=line&&r.bottom>line})||null;
 if(next!==candidate){candidate=next;since=Date.now()}
 if(next!==active&&Date.now()-since>=450){active=next;artSeq=null;pause();failures=0;if(active?.dataset.gate&&!busy)tick()}
}
function status(text){if(active?.dataset.gate)active.querySelector('.live').textContent=text}
async function request(url,method='GET'){
 const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),3500);
 try{const r=await fetch(url,{method,cache:'no-store',signal:controller.signal});if(!r.ok)throw Error();return method==='GET'?await r.json():null}finally{clearTimeout(timeout)}
}
async function tick(){
 if(busy||document.hidden||!active?.dataset.gate)return;
 busy=true;const target=active,g=target.dataset.gate,isArt=target.id==='art',url=isArt?'/state?art=1':'/state';
 try{
  let s=await request(url);
  if(document.hidden||target!==active)return;
  if(s.selected!==g){await request('/select?gate='+g,'POST');s=await request(url)}
  if(document.hidden||target!==active)return;
  if(isArt){updateArt(s);failures=0;return}
  const box=target.querySelector('.live');
  box.replaceChildren();
  for(const [label,value] of [['Input A',s.a],...(g==='NOT'?[]:[['Input B',s.b]]),['Output',s[g.toLowerCase()]]]){
   const cell=document.createElement('div'),name=document.createElement('small'),span=document.createElement('span');name.textContent=label;span.textContent=value;span.className=value===1?'one':'';cell.append(name,span);box.append(cell)
  }
  const meter=target.querySelector('meter');if(meter)meter.value=s.adc;
  failures=0;
 }catch(e){failures++;status('Offline · retrying')}
 finally{busy=false;pause();if(!document.hidden&&active?.dataset.gate)timer=setTimeout(tick,Math.min(8000,(active.id==='art'?500:1000)*2**Math.min(failures,4)))}
}
setInterval(locate,200);
document.addEventListener('visibilitychange',()=>{artSeq=null;pause();if(!document.hidden){locate();if(!busy&&active?.dataset.gate)tick()}});
locate();</script></body></html>
)PAGE";

const char* gateName(Gate gate) {
  if (gate == GATE_AND) return "AND";
  if (gate == GATE_NOT) return "NOT";
  return "OR";
}

uint8_t readSelectedOutput() {
  if (selectedGate == GATE_AND) return digitalRead(AND_PIN);
  if (selectedGate == GATE_NOT) return digitalRead(NOT_PIN);
  return digitalRead(OR_PIN);
}

void handleState() {
  int a = digitalRead(BUTTON_PIN);
  int b = digitalRead(DIP_PIN);
  int physicalOr = digitalRead(OR_PIN);
  int physicalAnd = digitalRead(AND_PIN);
  int physicalNot = digitalRead(NOT_PIN);
  int led = readSelectedOutput();
  // Worst-case response, including all eight events, fits this fixed buffer.
  char json[512];
  size_t used = snprintf(json, sizeof(json),
           "{\"a\":%d,\"b\":%d,\"or\":%d,\"and\":%d,\"not\":%d,\"led\":%d,\"adc\":%d,\"selected\":\"%s\"",
           a, b, physicalOr, physicalAnd, physicalNot, led, lastAdc, gateName(selectedGate));
  if (server.hasArg("art")) {
    used += snprintf(json + used, sizeof(json) - used,
                     ",\"pressSeq\":%lu,\"presses\":[", static_cast<unsigned long>(pressSeq));
    for (uint8_t i = 0; i < pressCount; ++i) {
      const PixelPress &event = pixelPresses[(pressHead + 8 - pressCount + i) % 8];
      used += snprintf(json + used, sizeof(json) - used, "%s[%lu,%u,%u]",
                       i ? "," : "", static_cast<unsigned long>(event.seq),
                       static_cast<unsigned>(event.adc), static_cast<unsigned>(event.b));
    }
    json[used++] = ']';
  }
  json[used++] = '}';
  json[used] = '\0';
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleSelect() {
  if (!server.hasArg("gate")) {
    server.send(400, "text/plain", "Missing gate parameter");
    return;
  }
  String requested = server.arg("gate");
  if (requested == "AND") selectedGate = GATE_AND;
  else if (requested == "OR") selectedGate = GATE_OR;
  else if (requested == "NOT") selectedGate = GATE_NOT;
  else {
    server.send(400, "text/plain", "Unknown gate");
    return;
  }
  Serial.print("Selected gate: ");
  Serial.println(gateName(selectedGate));
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT);  // External 10k pull-down
  pinMode(DIP_PIN, INPUT);     // External 10k pull-down
  pinMode(OR_PIN, INPUT);
  pinMode(AND_PIN, INPUT);
  pinMode(NOT_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  analogWriteRange(1023);
  analogWriteFreq(1000);
  lastAdc = analogRead(A0);
  brightness = constrain(map(lastAdc, ADC_DIM, ADC_BRIGHT, 0, 1023), 0L, 1023L);
  buttonCandidate = buttonStable = digitalRead(BUTTON_PIN) != LOW;
  buttonChangedAt = millis();

  WiFi.mode(WIFI_AP);
  WiFi.softAP("CircuitQuest", "circuit123");
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", PAGE); });
  server.on("/state", HTTP_GET, handleState);
  server.on("/select", HTTP_POST, handleSelect);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204); });
  server.begin();
  Serial.println();
  Serial.println("CircuitQuest — select physical logic gates");
  Serial.println("Wi-Fi: CircuitQuest | password: circuit123");
  Serial.print("Open http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  sampleArtButton();
  server.handleClient();
  // Sample ADC at 25 Hz; no HTTP request is needed for physical brightness control.
  static unsigned long lastSample = 0;
  const unsigned long now = millis();
  if (now - lastSample >= 40) {
    lastSample = now;
    lastAdc = analogRead(A0);
    brightness = constrain(map(lastAdc, ADC_DIM, ADC_BRIGHT, 0, 1023), 0L, 1023L);
  }
  // PWM follows only the selected physical chip output.
  static int previousPwm = -1;
  const int pwm = readSelectedOutput() ? brightness : 0;
  if (pwm != previousPwm) {
    analogWrite(LED_PIN, pwm);
    previousPwm = pwm;
  }
  yield();
}

