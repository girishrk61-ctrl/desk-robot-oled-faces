#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

Adafruit_SH1106G display(128, 64, &Wire, -1);
const int BUTTON = 2;
const int LED = 8;

// Time between reminders. 10 seconds for testing. For one hour use 3600000UL
const unsigned long IDLE_MS = 3600000UL;

#define ON  SH110X_WHITE
#define OFF SH110X_BLACK

typedef void (*Scene)(unsigned long t);

bool pressed = false;    // remembers a button press
bool reminding = false;  // true while the water reminder is active

// ---- mood letters sent from the PC (Python) over USB ----
char mood = 'a';                 // a = awake, s = smiling, z = sleepy, e = excited
unsigned long lastLetter = 0;    // when the last letter arrived (0 = none yet)

// ---------- small drawing tools ----------

// eye height: small for a moment every few seconds = blink
int blinkH(unsigned long t, int full) {
  return (t % 2600 > 2420) ? 3 : full;
}

void eye(int cx, int cy, int w, int h) {
  display.fillRoundRect(cx - w / 2, cy - h / 2, w, h, min(8, h / 2), ON);
}

void happyEye(int cx, int cy, int r) {   // ^ shape
  display.fillCircle(cx, cy, r, ON);
  display.fillCircle(cx, cy + 6, r, OFF);
}

void smile(int cx, int cy, int r) {
  display.drawCircleHelper(cx, cy, r, 0x4 | 0x8, ON);
  display.drawCircleHelper(cx, cy, r - 1, 0x4 | 0x8, ON);
}

void openMouth(int cx, int cy, int r) {  // half circle, flat side up
  display.fillCircle(cx, cy, r, ON);
  display.fillRect(cx - r, cy - r, 2 * r + 1, r, OFF);
}

void droplet(int x, int y, int r) {
  display.fillCircle(x, y, r, ON);
  display.fillTriangle(x - r, y, x + r, y, x, y - 2 * r - 1, ON);
}

void sparkle(int x, int y, int s) {
  display.drawFastHLine(x - s, y, 2 * s + 1, ON);
  display.drawFastVLine(x, y - s, 2 * s + 1, ON);
}

// bottle is 26 wide and 52 tall, level is 0..100
void bottle(int x, int y, int level, unsigned long t) {
  display.fillRect(x + 8, y, 10, 5, ON);                  // cap
  display.drawRect(x + 9, y + 5, 8, 5, ON);               // neck
  display.drawRoundRect(x, y + 10, 26, 42, 6, ON);        // body
  int h = level * 36 / 100;
  int top = y + 49 - h;
  for (int i = 3; i < 23; i++) {                          // wavy water
    int wave = abs((int)((i + t / 90) % 8) - 4) / 2;
    if (h > 2) display.drawFastVLine(x + i, top + wave, y + 49 - top - wave, ON);
  }
}

void centerText(const char *s, int y, int size) {
  display.setTextSize(size);
  display.setTextColor(ON);
  display.setCursor(64 - (int)strlen(s) * 3 * size, y);
  display.print(s);
}

// ---------- faces and scenes ----------

void awakeFace(unsigned long t) {
  unsigned long p = t % 8000;
  if (p > 6000) {                        // happy for a moment
    happyEye(39, 30, 15);
    happyEye(89, 30, 15);
    smile(64, 46, 10);
    return;
  }
  int look = (p > 2800 && p < 3600) ? -8 : (p > 4000 && p < 4800) ? 8 : 0;
  int h = blinkH(t, 36);
  eye(39 + look, 30, 30, h);
  eye(89 + look, 30, 30, h);
  smile(64 + look, 50, 6);
}

void smilingFace(unsigned long t) {      // big happy smile (mood from PC)
  int bob = (t / 400) % 2;
  happyEye(39, 30 - bob, 15);
  happyEye(89, 30 - bob, 15);
  smile(64, 44 - bob, 13);
}

void sleepyFace(unsigned long t) {
  int h = (t % 1500 < 900) ? 7 : 3;      // heavy eyelids
  eye(36, 34, 28, h);
  eye(84, 34, 28, h);
  display.drawCircle(60, 52, 3 + (t / 500) % 2, ON);
  display.setTextColor(ON);
  for (int i = 0; i < 3; i++) {          // z z Z floating up
    int rise = (t / 90 + i * 8) % 24;
    display.setTextSize(i == 2 ? 2 : 1);
    display.setCursor(100 + i * 6, 28 - rise);
    display.print('z');
  }
}

void excitedFace(unsigned long t) {
  int jump = (t / 150) % 2 * 3;
  for (int x = 40; x <= 88; x += 48) {
    display.fillCircle(x, 24 - jump, 15, ON);
    display.fillCircle(x + 5, 19 - jump, 4, OFF);
  }
  openMouth(64, 46 - jump, 12);
  if ((t / 200) % 2) {
    sparkle(10, 10, 5);
    sparkle(118, 50, 4);
  } else {
    sparkle(116, 12, 5);
    sparkle(12, 50, 4);
  }
}

void thirstyFace(unsigned long t) {
  int h = blinkH(t, 22);
  eye(22, 24, 24, h);
  eye(58, 24, 24, h);
  display.fillTriangle(8, 10, 36, 10, 8, 24, OFF);     // droopy lids
  display.fillTriangle(72, 10, 44, 10, 72, 24, OFF);
  display.drawRoundRect(29, 44, 22, 12, 6, ON);        // open mouth
  int pant = (t / 250) % 2 * 3;
  display.fillRoundRect(35, 50, 10, 8 + pant, 4, ON);  // tongue
  droplet(75, 14 + (t / 60) % 20, 2);                  // sweat drop
  bottle(94, 8, 70, t);
}

void waterScene(unsigned long t) {
  bottle(8, 8, 25 + (t % 3000) * 70 / 3000, t);        // bottle filling
  for (int i = 0; i < 3; i++) {                        // falling drops
    int y = (t / 25 + i * 22) % 64;
    droplet(40 + i * 5, y, 2);
  }
  display.setTextSize(2);
  display.setTextColor(ON);
  display.setCursor(61, 14);
  display.print(F("Drink"));
  display.setCursor(56, 38);
  display.print(F("water!"));
}

void cheerFace(unsigned long t) {        // encouraging wink
  eye(32, 24, 24, blinkH(t, 28));
  happyEye(80, 26, 12);
  smile(56, 40, 14);
  int bob = (t / 200) % 2 * 2;
  droplet(112, 24 + bob, 7);
  centerText("You can do it!", 56, 1);
}

void drinkingScene(unsigned long t) {    // after the button
  int level = t < 1500 ? 90 - t * 80 / 1500 : 10;
  happyEye(24, 24, 12);
  happyEye(62, 24, 12);
  openMouth(43, 38, 10);
  bottle(94, 8, level, t);
}

void goodJob(unsigned long t) {
  centerText("Good", 8, 3);
  centerText("job!", 38, 3);
  int s = 3 + (t / 150) % 3;
  sparkle(12, 18, s);
  sparkle(116, 46, s);
}

// ---------- player ----------

// read letters from the PC: a, s, z or e
void readLetters() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'a' || c == 's' || c == 'z' || c == 'e') {
      mood = c;
      lastLetter = millis();
    }
  }
}

// send one frame; lid covers the screen from top and bottom (0 = fully open)
void present(int lid) {
  display.fillRect(0, 0, 128, lid, OFF);
  display.fillRect(0, 64 - lid, 128, lid, OFF);
  display.display();
  readLetters();
  if (digitalRead(BUTTON) == LOW) pressed = true;
  digitalWrite(LED, reminding ? (millis() / 300) % 2 : LOW);
  delay(15);
}

// play one scene with a soft blink in and out
void play(Scene scene, unsigned long ms, bool stopOnPress) {
  unsigned long start = millis();
  for (int lid = 24; lid > 0; lid -= 8) {
    display.clearDisplay();
    scene(millis() - start);
    present(lid);
  }
  while (millis() - start < ms && !(stopOnPress && pressed)) {
    display.clearDisplay();
    scene(millis() - start);
    present(0);
  }
  for (int lid = 8; lid <= 32; lid += 8) {
    display.clearDisplay();
    scene(millis() - start);
    present(lid);
  }
}

void waitForRelease() {
  while (digitalRead(BUTTON) == LOW) delay(10);
  delay(30);
  pressed = false;
}

// ---------- main ----------

void setup() {
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  Serial.begin(9600);
  display.begin(0x3C, true);
}

void loop() {
  // 1. waiting time: awake, then sleepy just before the reminder
  reminding = false;
  pressed = false;
  unsigned long start = millis();
  while (millis() - start < IDLE_MS - 3000) {
    display.clearDisplay();
    bool fromPC = (lastLetter != 0) && (millis() - lastLetter < 4000);
    unsigned long t = millis() - start;
    if (fromPC && mood == 's') smilingFace(t);
    else if (fromPC && mood == 'z') sleepyFace(t);
    else if (fromPC && mood == 'e') excitedFace(t);
    else awakeFace(t);
    present(0);
    if (pressed) {                       // a tap says hello
      play(excitedFace, 1200, false);
      waitForRelease();
    }
  }
  play(sleepyFace, 3000, false);

  // 2. reminder: repeats until the button is pressed
  reminding = true;
  pressed = false;
  while (!pressed) {
    play(thirstyFace, 3000, true);
    if (!pressed) play(waterScene, 3000, true);
    if (!pressed) play(cheerFace, 2000, true);
  }

  // 3. celebrate
  reminding = false;
  digitalWrite(LED, LOW);
  play(drinkingScene, 1800, false);
  play(excitedFace, 1200, false);
  play(goodJob, 2000, false);
  waitForRelease();
}