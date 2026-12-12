// ESP32 desk robot - mood face from the PC (Python)
// Board: ESP32 Dev Module   Port: COM3   Upload Speed: 115200
// OLED: GND-GND, VCC-3V3, SCL-D22, SDA-D21 (address 0x3C)
// Letters from the PC at 115200:  a = awake, s = smiling, z = sleepy, e = excited
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

Adafruit_SH1106G display(128, 64, &Wire, -1);

#define ON  SH110X_WHITE
#define OFF SH110X_BLACK

char mood = 'a';
unsigned long lastLetter = 0;   // 0 = no letter yet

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

// ---------- faces ----------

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

// ---------- main ----------

void readLetters() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'a' || c == 's' || c == 'z' || c == 'e') {
      mood = c;
      lastLetter = millis();
      Serial.print("mood: ");
      Serial.println(c);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);               // SDA = D21, SCL = D22
  display.begin(0x3C, true);
  Serial.println("Desk robot ready. Send a, s, z or e.");
}

void loop() {
  readLetters();
  // after 4 seconds without a letter, go back to the normal awake face
  bool fromPC = (lastLetter != 0) && (millis() - lastLetter < 4000);
  char m = fromPC ? mood : 'a';
  unsigned long t = millis();
  display.clearDisplay();
  if (m == 's') smilingFace(t);
  else if (m == 'z') sleepyFace(t);
  else if (m == 'e') excitedFace(t);
  else awakeFace(t);
  display.display();
  delay(15);
}
