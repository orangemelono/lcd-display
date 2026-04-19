#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <avr/pgmspace.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const unsigned long REF_DURATION  = 1500;
const unsigned long PAGE_DURATION = 2500;
constexpr int LCD_COLS = 16;

// All strings in flash to preserve the Uno's 2 KB of RAM
const char WELCOME_L1[] PROGMEM = "Welcome to St.";
const char WELCOME_L2[] PROGMEM = "Patrick Liturgy";
const char EMPTY[]     PROGMEM = "";

const char ref0[] PROGMEM = "Isaiah 52:7";
const char txt0[] PROGMEM = "How beautiful are the feet of those who bring good news, "
                            "who proclaim peace, who proclaim salvation.";
const char ref1[] PROGMEM = "Mark 16:15";
const char txt1[] PROGMEM = "Go into all the world and preach the gospel to all creation.";
const char ref2[] PROGMEM = "Acts 26:18";
const char txt2[] PROGMEM = "To open their eyes and turn them from darkness to light, "
                            "and from the power of Satan to God, so that they may receive "
                            "forgiveness of sins.";

struct Verse { const char* ref; const char* text; };
const Verse verses[] PROGMEM = { {ref0, txt0}, {ref1, txt1}, {ref2, txt2} };
constexpr int NUM_VERSES = sizeof(verses) / sizeof(verses[0]);

// PROGMEM strings → LCD (refs, welcome)
void showPgmPage(const char* l1, const char* l2, unsigned long ms) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print((__FlashStringHelper*)l1);
  if (pgm_read_byte(l2)) {
    lcd.setCursor(0, 1);
    lcd.print((__FlashStringHelper*)l2);
  }
  delay(ms);
}

// RAM buffers → LCD (word-wrap output)
void showRamPage(char page[][LCD_COLS + 1], unsigned long ms) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(page[0]);
  if (page[1][0]) {
    lcd.setCursor(0, 1);
    lcd.print(page[1]);
  }
  delay(ms);
}

void showVersePages(const char* text) {
  char page[2][LCD_COLS + 1];
  int lineIdx = 0, linePos = 0;
  memset(page, 0, sizeof(page));

  const char* p = text;
  while (pgm_read_byte(p)) {
    while (pgm_read_byte(p) == ' ') p++;
    if (!pgm_read_byte(p)) break;

    const char* wStart = p;
    while (pgm_read_byte(p) && pgm_read_byte(p) != ' ') p++;
    int wLen = (int)(p - wStart);

    if (linePos > 0 && linePos + 1 + wLen > LCD_COLS) {
      lineIdx++;
      linePos = 0;
      if (lineIdx == 2) {
        showRamPage(page, PAGE_DURATION);
        memset(page, 0, sizeof(page));
        lineIdx = 0;
      }
    }

    if (linePos > 0) page[lineIdx][linePos++] = ' ';

    int copyLen = (wLen < LCD_COLS - linePos) ? wLen : LCD_COLS - linePos;
    for (int i = 0; i < copyLen; i++)
      page[lineIdx][linePos + i] = pgm_read_byte(wStart + i);
    page[lineIdx][linePos + copyLen] = '\0';
    linePos += copyLen;
  }

  if (linePos > 0 || lineIdx > 0)
    showRamPage(page, PAGE_DURATION);
}

void setup() {
  lcd.init();
  lcd.backlight();
}

void loop() {
  showPgmPage(WELCOME_L1, WELCOME_L2, PAGE_DURATION);

  for (int i = 0; i < NUM_VERSES; i++) {
    const char* ref  = (const char*)pgm_read_ptr(&verses[i].ref);
    const char* text = (const char*)pgm_read_ptr(&verses[i].text);
    showPgmPage(ref, EMPTY, REF_DURATION);
    showVersePages(text);
  }
}
