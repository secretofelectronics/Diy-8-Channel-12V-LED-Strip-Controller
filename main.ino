const int NUM_CHANNELS = 8;   // Using all 8 outputs of 74HC595

// 74HC595 pins (to ATtiny85)
const int DATA_PIN  = 0;  // PB0
const int CLOCK_PIN = 1;  // PB1
const int LATCH_PIN = 2;  // PB2

// Buttons (optional)
const int effectButtonPin = 3; // PB3
const int modeButtonPin   = 4; // PB4

int currentEffect = 0;
bool autoMode = true;
int lastEffectButtonState = 0;
int lastModeButtonState   = 0;

unsigned long lastAutoSwitch = 0;
const unsigned long AUTO_INTERVAL = 10000UL; // 10s auto switch

// -----------------------------
// Shift Register Functions
// -----------------------------
void shiftOut595(uint16_t data) {
  digitalWrite(LATCH_PIN, LOW);
  for (int i = NUM_CHANNELS - 1; i >= 0; i--) {
    digitalWrite(CLOCK_PIN, LOW);
    digitalWrite(DATA_PIN, (data >> i) & 1);
    digitalWrite(CLOCK_PIN, HIGH);
  }
  digitalWrite(LATCH_PIN, HIGH);
}

void allOff() { shiftOut595(0); }
void allOn()  { shiftOut595((1 << NUM_CHANNELS) - 1); }
void setLed(int idx) { shiftOut595(1 << idx); }

// -----------------------------
// Effects
// -----------------------------
void effect1_chase_forward(int d=100) {
  for (int i=0; i<NUM_CHANNELS; i++) { setLed(i); delay(d); }
}

void effect2_chase_backward(int d=100) {
  for (int i=NUM_CHANNELS-1; i>=0; i--) { setLed(i); delay(d); }
}

void effect3_bounce(int d=100) {
  for (int i=0; i<NUM_CHANNELS; i++) { setLed(i); delay(d); }
  for (int i=NUM_CHANNELS-2; i>0; i--) { setLed(i); delay(d); }
}

void effect4_fill_unfill(int d=100) {
  uint16_t mask=0;
  for (int i=0; i<NUM_CHANNELS; i++) { mask |= (1<<i); shiftOut595(mask); delay(d); }
  for (int i=NUM_CHANNELS-1; i>=0; i--) { mask &= ~(1<<i); shiftOut595(mask); delay(d); }
}

void effect5_alternate(int d=300) {
  for (int s=0; s<4; s++) {
    uint16_t mask=0;
    for (int i=0; i<NUM_CHANNELS; i++) if (i%2==s%2) mask|=(1<<i);
    shiftOut595(mask); delay(d);
  }
}

void effect6_sparkle(int d=50) {
  allOff();
  for (int k=0;k<30;k++) {
    int idx=random(NUM_CHANNELS);
    setLed(idx); delay(d); allOff();
  }
}

void effect7_blink_all(int d=300) {
  allOn(); delay(d); allOff(); delay(d);
}

void effect8_center_out(int d=150) {
  allOff(); int mid=NUM_CHANNELS/2;
  for (int i=0;i<=mid;i++) {
    uint16_t mask=0;
    if (mid-i>=0) mask|=(1<<(mid-i));
    if (mid+i<NUM_CHANNELS) mask|=(1<<(mid+i));
    shiftOut595(mask); delay(d);
  }
  allOff();
}

void effect9_out_to_center(int d=150) {
  allOff();
  for (int i=0;i<NUM_CHANNELS/2;i++) {
    uint16_t mask=(1<<i)|(1<<(NUM_CHANNELS-1-i));
    shiftOut595(mask); delay(d);
  }
  allOff();
}

void effect10_running_pairs(int d=100) {
  for (int i=0;i<NUM_CHANNELS-1;i++) {
    uint16_t mask=(1<<i)|(1<<(i+1));
    shiftOut595(mask); delay(d);
  }
}

void effect11_knight_rider(int d=100) {
  int length=3;
  for (int i=0;i<=NUM_CHANNELS-length;i++) {
    uint16_t mask=0;
    for (int j=0;j<length;j++) mask|=(1<<(i+j));
    shiftOut595(mask); delay(d);
  }
  for (int i=NUM_CHANNELS-length;i>0;i--) {
    uint16_t mask=0;
    for (int j=0;j<length;j++) mask|=(1<<(i+j-1));
    shiftOut595(mask); delay(d);
  }
}

void effect12_random_fill(int d=150) {
  allOff();
  int order[NUM_CHANNELS];
  for (int i=0;i<NUM_CHANNELS;i++) order[i]=i;
  for (int i=NUM_CHANNELS-1;i>0;i--) {
    int j=random(i+1); int tmp=order[i]; order[i]=order[j]; order[j]=tmp;
  }
  uint16_t mask=0;
  for (int k=0;k<NUM_CHANNELS;k++) {
    mask|=(1<<order[k]);
    shiftOut595(mask); delay(d);
  }
  delay(500); allOff();
}

void effect13_wave(int d=100) {
  for (int s=0;s<NUM_CHANNELS*2;s++) {
    uint16_t mask=0;
    for (int i=0;i<NUM_CHANNELS;i++) if (((i+s)%2)==0) mask|=(1<<i);
    shiftOut595(mask); delay(d);
  }
}

void effect14_snake(int d=100) {
  int length=4;
  for (int i=0;i<NUM_CHANNELS;i++) {
    uint16_t mask=0;
    for (int j=0;j<length;j++) if (i-j>=0) mask|=(1<<(i-j));
    shiftOut595(mask); delay(d);
  }
}

void effect15_double_bounce(int d=100) {
  for (int i=0;i<NUM_CHANNELS/2;i++) {
    uint16_t mask=(1<<i)|(1<<(NUM_CHANNELS-1-i));
    shiftOut595(mask); delay(d);
  }
  for (int i=NUM_CHANNELS/2;i>=0;i--) {
    uint16_t mask=0;
    if (i<NUM_CHANNELS) mask|=(1<<i);
    if (NUM_CHANNELS-1-i>=0) mask|=(1<<(NUM_CHANNELS-1-i));
    shiftOut595(mask); delay(d);
  }
}

void effect16_progressive_fill(int d=100) {
  allOff(); uint16_t mask=0;
  for (int i=0;i<NUM_CHANNELS;i++) { mask|=(1<<i); shiftOut595(mask); delay(d); }
  delay(500); allOff();
}

void effect17_fade_like(int d=50) {
  for (int k=1;k<=5;k++) { allOn(); delay(d*k); allOff(); delay(d*(5-k)); }
}

void effect18_ripple(int d=150) {
  for (int i=0;i<NUM_CHANNELS;i++) {
    uint16_t mask=(1<<i);
    if (i>0) mask|=(1<<(i-1));
    if (i<NUM_CHANNELS-1) mask|=(1<<(i+1));
    shiftOut595(mask); delay(d);
  }
}

void effect19_random_blink(int d=200) {
  for (int k=0;k<20;k++) {
    uint16_t mask=0;
    for (int i=0;i<NUM_CHANNELS;i++) if (random(2)) mask|=(1<<i);
    shiftOut595(mask); delay(d);
  }
}

void effect20_chase_twos(int d=150) {
  for (int i=0;i<NUM_CHANNELS;i+=2) {
    uint16_t mask=(1<<i);
    if (i+1<NUM_CHANNELS) mask|=(1<<(i+1));
    shiftOut595(mask); delay(d);
  }
}

// -----------------------------
// Setup & Loop
// -----------------------------
void setup() {
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  pinMode(effectButtonPin, INPUT_PULLUP);
  pinMode(modeButtonPin, INPUT_PULLUP);
  randomSeed(analogRead(0));
}

void loop() {
  // --- Mode button ---
  int modeBtn = digitalRead(modeButtonPin)==LOW;
  if (modeBtn && !lastModeButtonState) {
    autoMode=!autoMode;
    delay(300);
    lastAutoSwitch=millis();
  }
  lastModeButtonState=modeBtn;

  // --- Effect button (manual only) ---
  int effBtn = digitalRead(effectButtonPin)==LOW;
  if (!autoMode && effBtn && !lastEffectButtonState) {
    currentEffect=(currentEffect+1)%20;
    delay(300);
  }
  lastEffectButtonState=effBtn;

  // --- Auto mode ---
  if (autoMode && millis()-lastAutoSwitch>=AUTO_INTERVAL) {
    currentEffect=(currentEffect+1)%20;
    lastAutoSwitch=millis();
  }

  // --- Run effect ---
  switch(currentEffect) {
    case 0: effect1_chase_forward(); break;
    case 1: effect2_chase_backward(); break;
    case 2: effect3_bounce(); break;
    case 3: effect4_fill_unfill(); break;
    case 4: effect5_alternate(); break;
    case 5: effect6_sparkle(); break;
    case 6: effect7_blink_all(); break;
    case 7: effect8_center_out(); break;
    case 8: effect9_out_to_center(); break;
    case 9: effect10_running_pairs(); break;
    case 10: effect11_knight_rider(); break;
    case 11: effect12_random_fill(); break;
    case 12: effect13_wave(); break;
    case 13: effect14_snake(); break;
    case 14: effect15_double_bounce(); break;
    case 15: effect16_progressive_fill(); break;
    case 16: effect17_fade_like(); break;
    case 17: effect18_ripple(); break;
    case 18: effect19_random_blink(); break;
    case 19: effect20_chase_twos(); break;
  }
}
