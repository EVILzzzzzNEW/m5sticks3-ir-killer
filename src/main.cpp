#include <M5Unified.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>

// Пин встроенного ИК-передатчика (для M5StickS3 это обычно GPIO 46; для StickC Plus2 — GPIO 19)
const uint16_t kIrLedPin = 46;
IRsend irsend(kIrLedPin);

struct IRCode {
  decode_type_t protocol;
  uint64_t value;
  uint16_t bits;
};

struct Brand {
  const char* name;
  const IRCode* codes;
  int count;
};

// ===== БАЗА КОДОВ ДЛЯ ТЕЛЕВИЗОРОВ =====
const IRCode tv_samsung[] = {
  {SAMSUNG, 0xE0E040BF, 32}, // Power
  {SAMSUNG, 0xE0E019E6, 32}, // Power Off
};
const IRCode tv_lg[] = {
  {NEC, 0x20DF10EF, 32}, // Power
  {NEC, 0x20DFA35C, 32}, // Power Off
};
const IRCode tv_sony[] = {
  {SONY, 0xA90, 12}, // Power 12-bit
  {SONY, 0xF50, 12}, // Power Off
  {SONY, 0x2E90, 15},
};
const IRCode tv_panasonic[] = {
  {PANASONIC, 0x40040100BCBD, 48},
};
const IRCode tv_philips[] = {
  {RC5, 0x0C, 13},
  {RC6, 0x1000C, 20},
};
const IRCode tv_sharp[] = {
  {SHARP, 0x41A2, 15},
  {SHARP, 0x4222, 15},
};
const IRCode tv_toshiba[] = {
  {NEC, 0x2FD48B7, 32},
  {NEC, 0x2FD7887, 32},
};
const IRCode tv_hisense[] = {
  {NEC, 0xFDB04F, 32},
  {NEC, 0x20DF10EF, 32},
};
const IRCode tv_tcl[] = {
  {NEC, 0x0E0E40BF, 32},
  {NEC, 0x4FB48B7, 32},
};

const Brand TV_BRANDS[] = {
  {"Samsung",   tv_samsung,   sizeof(tv_samsung)/sizeof(IRCode)},
  {"LG",        tv_lg,        sizeof(tv_lg)/sizeof(IRCode)},
  {"Sony",      tv_sony,      sizeof(tv_sony)/sizeof(IRCode)},
  {"Panasonic", tv_panasonic, sizeof(tv_panasonic)/sizeof(IRCode)},
  {"Philips",   tv_philips,   sizeof(tv_philips)/sizeof(IRCode)},
  {"Sharp",     tv_sharp,     sizeof(tv_sharp)/sizeof(IRCode)},
  {"Toshiba",   tv_toshiba,   sizeof(tv_toshiba)/sizeof(IRCode)},
  {"Hisense",   tv_hisense,   sizeof(tv_hisense)/sizeof(IRCode)},
  {"TCL",       tv_tcl,       sizeof(tv_tcl)/sizeof(IRCode)},
  {"ALL TVs",   nullptr,      0},
};
const int TV_COUNT = sizeof(TV_BRANDS) / sizeof(Brand);

// ===== БАЗА КОДОВ ДЛЯ ПРОЕКТОРОВ =====
const IRCode proj_epson[] = {
  {NEC, 0xC1AA09F6, 32}, // Power
  {NEC, 0xC1AA49B6, 32}, // Power Off
};
const IRCode proj_benq[] = {
  {NEC, 0x000CE21D, 32},
  {NEC, 0x000C40BF, 32},
};
const IRCode proj_optoma[] = {
  {NEC, 0x4CB3817E, 32},
  {NEC, 0x4CB340BF, 32},
};
const IRCode proj_acer[] = {
  {NEC, 0x10C8E11E, 32},
};
const IRCode proj_sony[] = {
  {SONY, 0x542A, 15},
  {SONY, 0x542C, 15},
};
const IRCode proj_panasonic[] = {
  {PANASONIC, 0x40040100BCBD, 48},
};
const IRCode proj_viewsonic[] = {
  {NEC, 0x83F410EF, 32},
};
const IRCode proj_nec[] = {
  {NEC, 0x181710EF, 32},
};

const Brand PROJ_BRANDS[] = {
  {"Epson",     proj_epson,     sizeof(proj_epson)/sizeof(IRCode)},
  {"BenQ",      proj_benq,      sizeof(proj_benq)/sizeof(IRCode)},
  {"Optoma",    proj_optoma,    sizeof(proj_optoma)/sizeof(IRCode)},
  {"Acer",      proj_acer,      sizeof(proj_acer)/sizeof(IRCode)},
  {"Sony",      proj_sony,      sizeof(proj_sony)/sizeof(IRCode)},
  {"Panasonic", proj_panasonic, sizeof(proj_panasonic)/sizeof(IRCode)},
  {"ViewSonic", proj_viewsonic, sizeof(proj_viewsonic)/sizeof(IRCode)},
  {"NEC",       proj_nec,       sizeof(proj_nec)/sizeof(IRCode)},
  {"ALL PROJ",  nullptr,        0},
};
const int PROJ_COUNT = sizeof(PROJ_BRANDS) / sizeof(Brand);

// ===== СОСТОЯНИЕ МЕНЮ =====
enum ScreenState { MENU_CATEGORY, MENU_BRAND, SCREEN_READY };
ScreenState state = MENU_CATEGORY;

int categoryIdx = 0; // 0 = TV, 1 = Projector
int brandIdx = 0;
bool sending = false;

void sendSingleCode(const IRCode& c) {
  switch (c.protocol) {
    case NEC:       irsend.sendNEC(c.value, c.bits); break;
    case SAMSUNG:   irsend.sendSAMSUNG(c.value, c.bits); break;
    case SONY:      irsend.sendSony(c.value, c.bits, 2); break;
    case PANASONIC: irsend.sendPanasonic64(c.value, c.bits); break;
    case RC5:       irsend.sendRC5(c.value, c.bits); break;
    case RC6:       irsend.sendRC6(c.value, c.bits); break;
    case SHARP:     irsend.sendSharpRaw(c.value, c.bits); break;
    default:        break;
  }
  delay(80);
}

void sendBrandPowerOff(const Brand* list, int count, int idx) {
  M5.Display.fillRect(0, 95, M5.Display.width(), 40, TFT_BLACK);
  M5.Display.setTextColor(TFT_ORANGE, TFT_BLACK);
  M5.Display.setTextSize(2);
  M5.Display.setCursor(15, 100);
  M5.Display.println("SENDING...");

  if (list[idx].codes == nullptr) {
    // Режим ALL — отправляем все бренды из категории
    for (int i = 0; i < count - 1; i++) {
      for (int j = 0; j < list[i].count; j++) {
        sendSingleCode(list[i].codes[j]);
      }
    }
  } else {
    // Отправляем коды выбранного бренда (2 раза для надёжности)
    for (int r = 0; r < 2; r++) {
      for (int j = 0; j < list[idx].count; j++) {
        sendSingleCode(list[idx].codes[j]);
      }
    }
  }

  M5.Display.fillRect(0, 95, M5.Display.width(), 40, TFT_BLACK);
  M5.Display.setTextColor(TFT_GREEN, TFT_BLACK);
  M5.Display.setTextSize(2);
  M5.Display.setCursor(15, 100);
  M5.Display.println("SENT!");
  delay(600);
}

void drawUI() {
  M5.Display.fillScreen(TFT_BLACK);

  if (state == MENU_CATEGORY) {
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
    M5.Display.setCursor(10, 8);
    M5.Display.println("IR REMOTE");

    const char* cats[2] = {"TV", "PROJECTOR"};
    for (int i = 0; i < 2; i++) {
      int y = 45 + i * 36;
      if (i == categoryIdx) {
        M5.Display.fillRoundRect(10, y, 220, 30, 6, TFT_DARKGREEN);
        M5.Display.setTextColor(TFT_WHITE, TFT_DARKGREEN);
      } else {
        M5.Display.drawRoundRect(10, y, 220, 30, 6, TFT_DARKGREY);
        M5.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
      }
      M5.Display.setTextSize(2);
      M5.Display.setCursor(22, y + 7);
      M5.Display.println(cats[i]);
    }
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_DARKGREY, TFT_BLACK);
    M5.Display.setCursor(10, 122);
    M5.Display.println("BtnB: Move  |  BtnA: Select");
  }
  else if (state == MENU_BRAND) {
    const Brand* list = (categoryIdx == 0) ? TV_BRANDS : PROJ_BRANDS;
    int count = (categoryIdx == 0) ? TV_COUNT : PROJ_COUNT;

    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_YELLOW, TFT_BLACK);
    M5.Display.setCursor(10, 8);
    M5.Display.println(categoryIdx == 0 ? "CATEGORY: TV" : "CATEGORY: PROJECTOR");

    // Показываем 3 пункта (текущий по центру)
    for (int offset = -1; offset <= 1; offset++) {
      int idx = (brandIdx + offset + count) % count;
      int y = 55 + offset * 28;
      if (offset == 0) {
        M5.Display.fillRoundRect(10, y - 3, 220, 26, 5, TFT_NAVY);
        M5.Display.setTextColor(TFT_WHITE, TFT_NAVY);
        M5.Display.setTextSize(2);
        M5.Display.setCursor(20, y);
        M5.Display.println(list[idx].name);
      } else {
        M5.Display.setTextColor(TFT_DARKGREY, TFT_BLACK);
        M5.Display.setTextSize(1);
        M5.Display.setCursor(25, y + 6);
        M5.Display.println(list[idx].name);
      }
    }
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_DARKGREY, TFT_BLACK);
    M5.Display.setCursor(10, 122);
    M5.Display.println("BtnB: Next  BtnA: OK  HoldB: Back");
  }
  else if (state == SCREEN_READY) {
    const Brand* list = (categoryIdx == 0) ? TV_BRANDS : PROJ_BRANDS;

    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
    M5.Display.setCursor(10, 10);
    M5.Display.println(categoryIdx == 0 ? "TV" : "PROJECTOR");

    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.setCursor(10, 32);
    M5.Display.println(list[brandIdx].name);

    M5.Display.fillRoundRect(10, 65, 220, 32, 6, TFT_RED);
    M5.Display.setTextColor(TFT_WHITE, TFT_RED);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(32, 73);
    M5.Display.println("[BtnA] OFF");

    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_DARKGREY, TFT_BLACK);
    M5.Display.setCursor(10, 122);
    M5.Display.println("Hold BtnB: Back to brands");
  }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);
  M5.Display.setBrightness(100);

  irsend.begin();
  drawUI();
}

void loop() {
  M5.update();

  // Удержание боковой кнопки (BtnB) — назад
  if (M5.BtnB.pressedFor(700)) {
    if (state == SCREEN_READY) {
      state = MENU_BRAND;
      drawUI();
    } else if (state == MENU_BRAND) {
      state = MENU_CATEGORY;
      drawUI();
    }
    while (M5.BtnB.isPressed()) { M5.update(); delay(10); }
    return;
  }

  // Короткое нажатие боковой кнопки (BtnB) — переключение
  if (M5.BtnB.wasClicked()) {
    if (state == MENU_CATEGORY) {
      categoryIdx = (categoryIdx + 1) % 2;
      drawUI();
    } else if (state == MENU_BRAND) {
      int count = (categoryIdx == 0) ? TV_COUNT : PROJ_COUNT;
      brandIdx = (brandIdx + 1) % count;
      drawUI();
    }
  }

  // Главная лицевая кнопка (BtnA) — выбор / отправка ИК
  if (M5.BtnA.wasPressed()) {
    if (state == MENU_CATEGORY) {
      brandIdx = 0;
      state = MENU_BRAND;
      drawUI();
    } else if (state == MENU_BRAND) {
      state = SCREEN_READY;
      drawUI();
    } else if (state == SCREEN_READY) {
      const Brand* list = (categoryIdx == 0) ? TV_BRANDS : PROJ_BRANDS;
      int count = (categoryIdx == 0) ? TV_COUNT : PROJ_COUNT;
      sendBrandPowerOff(list, count, brandIdx);
      drawUI();
    }
  }

  delay(15);
}
