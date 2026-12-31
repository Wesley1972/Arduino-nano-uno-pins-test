// Safe Arduino Pin Self-Test (Uno / Classic Nano)
const int ANCHOR = 2;  // Probe pin (change to 3 later to test D2)
const int FIRST_PIN = 2;
const int LAST_PIN = 21;  // Pins 14-21 are A0-A7 on Nano

void setup() {
  Serial.begin(9600);
  Serial.println(F("=== Arduino Digital Self-Test Ready ==="));
  Serial.println(F("Connect D2 to any pin (D3-D13 or A0-A7) one at a time."));
  Serial.println(F("Do NOT connect D2 to 5V, 3.3V, VIN, or GND."));
  Serial.println();
}

void printPinName(int p) {
  if (p >= 14) {
    Serial.print("A");
    Serial.print(p - 14);
  } else {
    Serial.print("D");
    Serial.print(p);
  }
}

void loop() {
  for (int p = FIRST_PIN; p <= 19; p++) {  // Only D2-A5 support INPUT_PULLUP
    pinMode(p, INPUT_PULLUP);
  }
  delay(5);

  for (int p = FIRST_PIN; p <= LAST_PIN; p++) {
    if (p == ANCHOR) continue;

    // A6 (20) and A7 (21) are analog-input only on Nano
    if (p >= 20) {
      pinMode(ANCHOR, OUTPUT);
      digitalWrite(ANCHOR, LOW);
      bool low1 = analogRead(p) < 50;
      digitalWrite(ANCHOR, HIGH);
      bool high = analogRead(p) > 970;
      digitalWrite(ANCHOR, LOW);
      bool low2 = analogRead(p) < 50;
      pinMode(ANCHOR, INPUT_PULLUP);

      if (low1 && high && low2) {
        printPinName(p);
        Serial.println(F(": PASS (Analog Input OK)"));
        delay(1000);
      }
      continue;
    }

    pinMode(ANCHOR, INPUT_PULLUP);
    delay(2);
    if (digitalRead(p) != HIGH) continue;

    // 1. Anchor drives LOW, target reads LOW
    pinMode(ANCHOR, OUTPUT);
    digitalWrite(ANCHOR, LOW);
    delay(2);
    bool inLow = (digitalRead(p) == LOW);

    if (inLow) {
      // 2. Anchor drives HIGH, target reads HIGH
      pinMode(p, INPUT);
      digitalWrite(ANCHOR, HIGH);
      delay(2);
      bool inHigh = (digitalRead(p) == HIGH);

      // 3. Reverse safely: release ANCHOR before driving target
      pinMode(ANCHOR, INPUT_PULLUP);
      pinMode(p, OUTPUT);
      digitalWrite(p, LOW);
      delay(2);
      bool outLow = (digitalRead(ANCHOR) == LOW);

      // 4. Target drives HIGH, Anchor reads HIGH
      pinMode(ANCHOR, INPUT);
      digitalWrite(p, HIGH);
      delay(2);
      bool outHigh = (digitalRead(ANCHOR) == HIGH);

      // Return both pins to safe idle state
      pinMode(p, INPUT_PULLUP);
      pinMode(ANCHOR, INPUT_PULLUP);

      printPinName(p);
      if (inLow && inHigh && outLow && outHigh) {
        Serial.println(F(": PASS (Input & Output OK)"));
        if (p == 3) Serial.println(F("D2: PASS (Input & Output OK)"));
      } else {
        Serial.print(F(": FAIL - "));
        if (!inHigh) Serial.print(F("[In HIGH] "));
        if (!outLow) Serial.print(F("[Out LOW] "));
        if (!outHigh) Serial.print(F("[Out HIGH] "));
        Serial.println();
      }
      delay(1000);
    }
  }
}
/*
================================================================================
DOCUMENTATION: SAFE ARDUINO PIN SELF-TEST (UNO / CLASSIC NANO)
================================================================================

1. OVERVIEW & HOW TO USE
------------------------
This sketch runs a single-wire loopback self-test using pin D2 (ANCHOR) as a
live probe to verify that every other usable I/O pin can properly read and drive
signals without risking an internal short circuit.

Steps to run:
  1. Upload this sketch to an Arduino Uno or Classic Nano.
  2. Open the Serial Monitor at 9600 baud.
  3. Connect one end of a jumper wire to D2.
  4. Touch the other end of the jumper wire to any pin (D3-D13 or A0-A7) one at
     a time. The sketch automatically detects the pin and prints PASS or FAIL.

WARNING:
  Do NOT connect D2 (ANCHOR) to 5V, 3.3V, VIN, or GND. Because D2 actively
  switches to OUTPUT HIGH and OUTPUT LOW during every loop cycle, touching a
  power rail or ground creates an immediate short circuit that can permanently
  damage pin D2.


2. PIN GROUPS & MAPPING
-----------------------
- D0 and D1 (Skipped):
    Reserved for USB Serial communication, so scanning begins at FIRST_PIN = 2.
- D2-D13 and A0-A5 (Pins 2-19):
    Full 5V digital I/O pins with internal pull-up resistors. Arduino numbers
    A0 through A5 as pins 14 through 19; printPinName() converts them back to
    A0-A5 for readable Serial output.
- A6 and A7 (Pins 20-21):
    Analog-input only on the Classic Nano. They lack digital output drivers and
    internal pull-up resistors, so they are tested separately using analogRead().


3. HOW STANDARD DIGITAL PINS ARE TESTED (D3-D13, A0-A5)
-------------------------------------------------------
At the start of each loop(), pins 2 through 19 are set to INPUT_PULLUP so every
unconnected pin rests gently at HIGH (5V). The loop then scans each target pin p:

- Idle Check:
    If digitalRead(p) != HIGH while pulled up, the pin is stuck LOW or grounded
    externally and is skipped.
- Wire Detection & 4-Way Handshake:
    ANCHOR (D2) switches to OUTPUT and drives LOW. If a jumper wire connects D2
    to pin p, D2 overpowers p's internal pull-up, triggering all four checks:

    Step 1 (inLow)   : ANCHOR = OUTPUT LOW  | Target = INPUT_PULLUP -> reads LOW
                       Confirms jumper connection and that target can read LOW.
    Step 2 (inHigh)  : ANCHOR = OUTPUT HIGH | Target = INPUT -> reads HIGH
                       Confirms target reads HIGH without its own pull-up.
    Step 3 (outLow)  : ANCHOR = INPUT_PULLUP -> reads LOW | Target = OUTPUT LOW
                       Confirms target can actively pull a line LOW.
    Step 4 (outHigh) : ANCHOR = INPUT -> reads HIGH | Target = OUTPUT HIGH
                       Confirms target can actively drive a line HIGH.

Note on INPUT vs. INPUT_PULLUP in Steps 2 and 4:
  Disabling the receiver's internal pull-up ensures it is genuinely reading the
  HIGH voltage driven by the transmitter, rather than reading its own pull-up.

After the test, both pins return to INPUT_PULLUP, the result is printed, and a
1000 ms delay prevents flooding the Serial Monitor.


4. HOW ANALOG-ONLY PINS ARE TESTED (A6 & A7)
--------------------------------------------
Because A6 (20) and A7 (21) have no internal pull-ups or output drivers, they
float when disconnected. Checking a single reading would cause false positives
from electrical noise. Instead, the sketch checks a 3-state handshake pattern:

  1. ANCHOR drives LOW  -> analogRead(p) must be < 50  (near 0V)
  2. ANCHOR drives HIGH -> analogRead(p) must be > 970 (near 5V)
  3. ANCHOR drives LOW  -> analogRead(p) must be < 50  (near 0V)

A floating pin will not track 0V -> 5V -> 0V in lockstep with D2. Passing all
three checks confirms both the physical wire connection and a healthy ADC input.


5. SAFETY DESIGN (BREAK-BEFORE-MAKE)
------------------------------------
The easiest way to damage an Arduino pin is bus contention: connecting two pins
that are both set to OUTPUT, with one driving HIGH (5V) and the other LOW (GND).

This sketch prevents bus contention by guaranteeing:
  - All pins idle in high-impedance INPUT_PULLUP mode.
  - Only one pin is ever configured as an OUTPUT at any given time.
  - Before reversing direction in Step 3, ANCHOR is explicitly released back to
    INPUT_PULLUP before the target pin is switched to OUTPUT.


6. KNOWN QUIRKS & NOTES
-----------------------
- Silent Failures:
    Because inLow serves as both the first test and the jumper-detection trigger
    (and pins stuck LOW are skipped earlier), a pin with a completely dead input
    circuit or a short to ground will print nothing when touched instead of
    printing FAIL. FAIL is only printed when inLow passes and at least one of
    inHigh, outLow, or outHigh fails.
- Verifying D2 Itself:
    You do not need to change ANCHOR to 3 to verify D2. For D3 (or any digital
    pin) to pass all four checks, D2 must also drive and read both HIGH and LOW
    correctly. That is why the sketch automatically prints "D2: PASS" when D3
    passes.
- Arduino Uno Compatibility:
    The Uno uses the same ATmega328P chip without A6/A7 broken out to headers.
    The p >= 20 block still runs harmlessly and stays silent because nothing
    drives those channels through the LOW -> HIGH -> LOW sequence.
================================================================================
*/
