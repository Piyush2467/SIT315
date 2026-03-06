// ---------------- PIN DEFINITIONS ----------------
const byte BUTTON_PIN = 10;     // Push button (PCI)
const byte TILT_PIN   = 11;     // Tilt sensor (PCI)
const byte PIR_PIN    = 2;      // PIR sensor (External Interrupt)

const byte TRIG_PIN   = 7;      // Ultrasonic trigger
const byte ECHO_PIN   = 6;      // Ultrasonic echo

const byte LED_PIN    = 12;     // Breadboard LED


// ---------------- INTERRUPT FLAGS ----------------
volatile bool buttonTriggered = false;
volatile bool tiltTriggered   = false;
volatile bool pirTriggered    = false;
volatile bool timerTriggered  = false;


// Used to detect which PCI pin changed
volatile uint8_t previousPortBState;


// Ultrasonic timing
unsigned long lastUltrasonicTime = 0;
const unsigned long ultrasonicInterval = 1000;


// ---------------- SETUP ----------------
void setup() {

  Serial.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(TILT_PIN, INPUT_PULLUP);
  pinMode(PIR_PIN, INPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(LED_PIN, OUTPUT);

  setupMotionInterrupt();
  setupPinChangeInterrupt();
  setupTimerInterrupt();

  Serial.println("Interrupt Driven System Started");
}


// ---------------- PIR EXTERNAL INTERRUPT ----------------
void setupMotionInterrupt() {

  attachInterrupt(digitalPinToInterrupt(PIR_PIN), pirISR, RISING);

}

void pirISR() {

  pirTriggered = true;

}


// ---------------- PIN CHANGE INTERRUPT ----------------
void setupPinChangeInterrupt() {

  cli();

  PCICR |= (1 << PCIE0);     // Enable PORTB interrupt group

  PCMSK0 |= (1 << PCINT2);   // D10
  PCMSK0 |= (1 << PCINT3);   // D11

  previousPortBState = PINB;

  sei();
}


ISR(PCINT0_vect) {

  uint8_t currentState = PINB;
  uint8_t changedPins = currentState ^ previousPortBState;

  // Button on D10 (PB2)
  if (changedPins & (1 << PB2)) {
    if (!(currentState & (1 << PB2))) {
      buttonTriggered = true;
    }
  }

  // Tilt sensor on D11 (PB3)
  if (changedPins & (1 << PB3)) {
    if (!(currentState & (1 << PB3))) {
      tiltTriggered = true;
    }
  }

  previousPortBState = currentState;

}


// ---------------- TIMER1 INTERRUPT ----------------
void setupTimerInterrupt() {

  cli();

  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;

  OCR1A = 15624;   // 1 second interval

  TCCR1B |= (1 << WGM12);

  TCCR1B |= (1 << CS12) | (1 << CS10);

  TIMSK1 |= (1 << OCIE1A);

  sei();

}


ISR(TIMER1_COMPA_vect) {

  timerTriggered = true;

}


// ---------------- ULTRASONIC FUNCTION ----------------
float getDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  float distance = duration * 0.034 / 2;

  return distance;

}


// ---------------- MAIN LOOP ----------------
void loop() {

  // Button interrupt event
  if (buttonTriggered) {

    buttonTriggered = false;

    Serial.println("Button Press Interrupt Detected");

    digitalWrite(LED_PIN, !digitalRead(LED_PIN));

  }


  // Tilt sensor event
  if (tiltTriggered) {

    tiltTriggered = false;

    Serial.println("Tilt Sensor Activated");

    for (int i = 0; i < 3; i++) {
      digitalWrite(LED_PIN, HIGH);
      delay(150);
      digitalWrite(LED_PIN, LOW);
      delay(150);
    }

  }


  // PIR motion event
  if (pirTriggered) {

    pirTriggered = false;

    Serial.println("Motion Detected by PIR");

    digitalWrite(LED_PIN, HIGH);

  }


  // Timer interrupt event
  if (timerTriggered) {

    timerTriggered = false;

    Serial.println("Timer1 Event Triggered");

  }


  // Periodic ultrasonic reading
  if (millis() - lastUltrasonicTime >= ultrasonicInterval) {

    lastUltrasonicTime = millis();

    float distance = getDistance();

    Serial.print("Distance measured: ");
    Serial.print(distance);
    Serial.println(" cm");

    if (distance > 0 && distance < 20) {

      Serial.println("Object detected close!");

      digitalWrite(LED_PIN, HIGH);

    }

  }

}
