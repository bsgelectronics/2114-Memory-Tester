/*
   Test 2114 memory chip tester - portable version (Uno R3 and Uno R4)

   Based on cpyne 2022, derived from Danjovic 2018.
   Released under GPL V2.0

   AVR port registers replaced with pinMode/digitalWrite/digitalRead
   so it runs on the Renesas-based Uno R4. Wiring is unchanged:

   2114   Arduino
    A0    A0
    A1    A1
    A2    A2
    A3    A3
    A4    A4
    A5    A5
    A6    8
    A7    9
    A8    10
    A9    11
    /WE   12
    /CE   13
    IO1   4
    IO2   5
    IO3   6
    IO4   7
   Fail LED: 2, OK LED: 3, Start button: 0, Stop button: 1
*/

const uint8_t ADDR_PINS[10] = {A0, A1, A2, A3, A4, A5, 8, 9, 10, 11};
const uint8_t DATA_PINS[4]  = {4, 5, 6, 7};

#define PIN_WE   12
#define PIN_CS   13

#define BTN_PIN       0
#define BTN_PIN_STOP  1
#define LED_FAIL      2
#define LED_OK        3

// ---------- low level helpers ----------

inline void disable_2114() {
  digitalWrite(PIN_CS, HIGH);
  digitalWrite(PIN_WE, HIGH);
}

void float_data_lines() {
  for (uint8_t i = 0; i < 4; i++) pinMode(DATA_PINS[i], INPUT_PULLUP);
}

void activate_data_lines() {
  for (uint8_t i = 0; i < 4; i++) pinMode(DATA_PINS[i], OUTPUT);
}

void Set_address(uint16_t address) {
  for (uint8_t i = 0; i < 10; i++) {
    digitalWrite(ADDR_PINS[i], (address >> i) & 1);
  }
}

void Set_data(uint8_t data) {
  for (uint8_t i = 0; i < 4; i++) {
    digitalWrite(DATA_PINS[i], (data >> i) & 1);
  }
}

uint8_t Read_data() {
  uint8_t d = 0;
  for (uint8_t i = 0; i < 4; i++) {
    if (digitalRead(DATA_PINS[i])) d |= (1 << i);
  }
  return d;
}

// ---------- 2114 cycles ----------

void Write_2114(uint16_t address, uint8_t data) {
  disable_2114();
  Set_address(address);
  activate_data_lines();
  Set_data(data);
  digitalWrite(PIN_CS, LOW);
  digitalWrite(PIN_WE, LOW);
  delayMicroseconds(1);          // WE pulse width
  digitalWrite(PIN_WE, HIGH);    // WE rises first, data still held
  digitalWrite(PIN_CS, HIGH);
  float_data_lines();
}

uint8_t Read_2114(uint16_t address) {
  disable_2114();
  float_data_lines();
  Set_address(address);
  digitalWrite(PIN_CS, LOW);     // WE stays high
  delayMicroseconds(1);          // access time (2114 up to 450 ns)
  uint8_t data = Read_data();
  digitalWrite(PIN_CS, HIGH);
  return data;
}

// ---------- test ----------

void Perform_test_2114(uint8_t pattern) {
  uint16_t address;

  for (address = 0; address < 1024; address++) {
    Write_2114(address, pattern);
  }

  for (address = 0; address < 1024; address++) {
    if (Read_2114(address) != pattern) {
      Serial.print("Fail at ");
      Serial.print(address, DEC);
      digitalWrite(LED_FAIL, HIGH);
      delay(110);
      break;
    }
  }

  if (address == 1024) {
    Serial.print("Ok");
    digitalWrite(LED_OK, HIGH);
    delay(10);
    digitalWrite(LED_OK, LOW);
    delay(10);
  }
}

void setup() {
  for (uint8_t i = 0; i < 10; i++) pinMode(ADDR_PINS[i], OUTPUT);
  pinMode(PIN_CS, OUTPUT);
  pinMode(PIN_WE, OUTPUT);
  disable_2114();
  float_data_lines();

  pinMode(LED_FAIL, OUTPUT);
  pinMode(LED_OK, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(BTN_PIN_STOP, INPUT_PULLUP);

  Serial.begin(9600);
  // On the R4, Serial is native USB; give the monitor a moment to connect
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) { }
  Serial.print("\nTest 2114");
}

void loop() {
  static uint8_t lastBtnState = HIGH;
  static uint8_t lastBtnStateStop = HIGH;

  uint8_t state = digitalRead(BTN_PIN);

  if (state != lastBtnState) {
    lastBtnState = state;
    if (state == LOW) {
      Serial.println("Button pressed!");

      unsigned long counter;
      for (counter = 2; counter <= 4000000000UL; counter++) {
        Serial.print("\n\nStarting...");
        Serial.print("\nTest pattern 0000: "); Perform_test_2114(0x0);
        Serial.print("\nTest pattern 0101: "); Perform_test_2114(0x5);
        Serial.print("\nTest pattern 1010: "); Perform_test_2114(0xA);
        Serial.print("\nTest pattern 1111: "); Perform_test_2114(0xF);
        Serial.print("\nTest pattern 0001: "); Perform_test_2114(0x1);
        Serial.print("\nTest pattern 0010: "); Perform_test_2114(0x2);
        Serial.print("\nTest pattern 0100: "); Perform_test_2114(0x4);
        Serial.print("\nTest pattern 1000: "); Perform_test_2114(0x8);

        uint8_t statestop = digitalRead(BTN_PIN_STOP);
        Serial.print(counter);

        if (statestop != lastBtnStateStop) {
          lastBtnStateStop = statestop;
          if (statestop == LOW) {
            Serial.println("Stop Button pressed!");
            digitalWrite(LED_FAIL, LOW);
            counter = 4000000000UL;
          }
        }
      }
    }
  }
  delay(100);
}
