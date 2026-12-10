#include <Servo.h>

const uint8_t PIN[3] = {10, 9, 6};
const char KEY[3] = {'a', 'h', 'k'};
const char *NAME[3] = {"ABDUCTION (pin 10)", "HIP (pin 9)", "KNEE (pin 6)"};

const int MAX_OFFSET_US[3] = {450, 450, 450};
const int MAX_PULSE_MS[3] = {1000, 3000, 3000};
const int DEFAULT_PULSE_MS[3] = {200, 300, 300};
const int RUN_LIMIT_MS[3] = {1000, 0, 5000};
const unsigned long ARM_WAIT_MS = 4000;

Servo esc;
int sel = -1;
const int stopUs = 1000;
unsigned long armedAtMs = 0;
long pulseEndMs = -1;
bool running = false;
char buf[32];
uint8_t len = 0;

void noSignal(uint8_t pin) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
}

void stopSel() {
  if (sel >= 0) esc.writeMicroseconds(stopUs);
  pulseEndMs = -1;
  running = false;
}

void show() {
  Serial.print(F("Stop = 1000 us (stock SimonK starts above ~1060 us). "));
  if (sel < 0) {
    Serial.println(F("No ESC selected: no signal on any pin."));
    return;
  }
  Serial.print(F("Selected: "));
  Serial.print(NAME[sel]);
  Serial.print(F(". Max +"));
  Serial.print(MAX_OFFSET_US[sel]);
  Serial.print(F(" us, max "));
  Serial.print(MAX_PULSE_MS[sel]);
  Serial.println(F(" ms."));
}

void use(char *s) {
  int j = -1;
  for (uint8_t k = 0; k < 3; k++) {
    if (strchr(s + 3, KEY[k])) j = k;
  }
  if (j < 0) { Serial.println(F("Type  use k  (or use h / use a)")); return; }
  stopSel();
  if (sel >= 0) {
    esc.detach();
    noSignal(PIN[sel]);
  }
  sel = j;
  esc.writeMicroseconds(stopUs);
  esc.attach(PIN[sel]);
  esc.writeMicroseconds(stopUs);
  armedAtMs = millis();
  Serial.print(F("Selected "));
  Serial.print(NAME[sel]);
  Serial.print(F(". Sending STOP ("));
  Serial.print(stopUs);
  Serial.println(F(" us). Other pins: no signal."));
  Serial.println(F("Power that ESC ON now if it isn't. Wait for the arming tune. Pulses unlock in 4 s."));
}

void pulse(char *p) {
  if (sel < 0) { Serial.println(F("Select an ESC first:  use k")); return; }
  if (millis() - armedAtMs < ARM_WAIT_MS) {
    Serial.println(F("Still arming, wait a few seconds."));
    return;
  }
  long off = strtol(p, &p, 10);
  long ms = strtol(p, &p, 10);
  if (off == 0) { stopSel(); Serial.println(F("STOP")); return; }
  if (off < 0) { stopSel(); Serial.println(F("Forward only: no negative values. STOP")); return; }
  if (off > MAX_OFFSET_US[sel]) off = MAX_OFFSET_US[sel];
  if (ms <= 0) ms = DEFAULT_PULSE_MS[sel];
  if (ms > MAX_PULSE_MS[sel]) ms = MAX_PULSE_MS[sel];
  esc.writeMicroseconds(stopUs + off);
  pulseEndMs = millis() + ms;
  Serial.print(F("Pulse "));
  Serial.print(NAME[sel]);
  Serial.print(F(": "));
  Serial.print(stopUs + off);
  Serial.print(F(" us (+"));
  Serial.print(off);
  Serial.print(F(") for "));
  Serial.print(ms);
  Serial.println(F(" ms"));
}

void run(char *p) {
  if (sel < 0) { Serial.println(F("Select an ESC first:  use k")); return; }
  if (millis() - armedAtMs < ARM_WAIT_MS) {
    Serial.println(F("Still arming, wait a few seconds."));
    return;
  }
  long off = strtol(p, &p, 10);
  if (off <= 0) { stopSel(); Serial.println(F("STOP")); return; }
  if (off > MAX_OFFSET_US[sel]) off = MAX_OFFSET_US[sel];
  running = true;
  pulseEndMs = RUN_LIMIT_MS[sel] > 0 ? (long)(millis() + RUN_LIMIT_MS[sel]) : -1;
  esc.writeMicroseconds(stopUs + off);
  Serial.print(F("RUNNING "));
  Serial.print(NAME[sel]);
  Serial.print(F(" at "));
  Serial.print(stopUs + off);
  Serial.print(F(" us. Type  r <number>  to change speed, anything else (e.g. s) to STOP."));
  if (RUN_LIMIT_MS[sel] > 0) {
    Serial.print(F(" Auto-stop in "));
    Serial.print(RUN_LIMIT_MS[sel]);
    Serial.print(F(" ms."));
  }
  Serial.println();
}

void handle(char *s) {
  if (running && s[0] != 'r') { stopSel(); Serial.println(F("STOPPED")); return; }
  if (s[0] == 'r') { run(s + 1); return; }
  if (strncmp(s, "use", 3) == 0) { use(s); return; }
  if (s[0] == 'p') { pulse(s + 1); return; }
  if (s[0] == '?') { show(); return; }
  stopSel();
  Serial.println(F("STOP"));
}

void setup() {
  for (uint8_t j = 0; j < 3; j++) noSignal(PIN[j]);
  Serial.begin(115200);
  Serial.println(F("\nBagheera ESC spin test. No signal on any pin."));
  Serial.println(F("Next: type  use k  (knee first). Then pulses from about  p 100  upward."));
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (len) { buf[len] = 0; handle(buf); len = 0; }
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = c;
    }
  }
  if (pulseEndMs >= 0 && (long)(millis() - pulseEndMs) >= 0) {
    stopSel();
    Serial.println(F("  -> stopped"));
  }
}
