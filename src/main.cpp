#include <M5Unified.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Daikin.h>
#include <ir_Mitsubishi.h>
#include <ir_Panasonic.h>
#include <ir_LG.h>
#include <ir_Samsung.h>
#include <ir_Gree.h>
#include <ir_Toshiba.h>
#include <ir_Midea.h>

// Пин встроенного ИК-передатчика (для M5StickS3 это обычно GPIO 46; для StickC Plus2 — GPIO 19)
const uint16_t kIrLedPin = 46;
IRsend irsend(kIrLedPin);

// ===== СИНЕ-ЧЁРНАЯ ПАЛИТРА FLASH =====
constexpr uint16_t COL_BG          = 0x0842; // Почти чёрный с холодным оттенком
constexpr uint16_t COL_HEADER      = 0x08E5; // Тёмно-синяя шапка
constexpr uint16_t COL_CARD        = 0x10A6; // Фон невыбранной карточки
constexpr uint16_t COL_CARD_ACTIVE = 0x02B3; // Глубокий синий (выбранная карточка)
constexpr uint16_t COL_ACCENT      = 0x055F; // Яркий электрик-синий акцент
constexpr uint16_t COL_ACCENT_SOFT = 0x3DDF; // Светло-голубой текст/рамка
constexpr uint16_t COL_BORDER      = 0x2148; // Тонкая рамка
constexpr uint16_t COL_TEXT        = 0xFFFF; // Белый
constexpr uint16_t COL_MUTED       = 0x84B3; // Серо-голубой для подписей
constexpr uint16_t COL_OK          = 0x07E8; // Зелёный (успех)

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
  {SAMSUNG, 0xE0E040BF, 32},
  {SAMSUNG, 0xE0E019E6, 32},
};
const IRCode tv_lg[] = {
  {NEC, 0x20DF10EF, 32},
  {NEC, 0x20DFA35C, 32},
};
const IRCode tv_sony[] = {
  {SONY, 0xA90, 12},
  {SONY, 0xF50, 12},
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
  {NEC, 0xC1AA09F6, 32},
  {NEC, 0xC1AA49B6, 32},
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

// ===== СПИСОК БРЕНДОВ КОНДИЦИОНЕРОВ =====
const char* AC_BRANDS[] = {
  "Daikin",
  "Mitsubishi",
  "Panasonic",
  "LG",
  "Samsung",
  "Gree",
  "Toshiba",
  "Midea",
  "ALL ACs"
};
const int AC_COUNT = sizeof(AC_BRANDS) / sizeof(AC_BRANDS[0]);

// ===== СОСТОЯНИЕ МЕНЮ =====
enum ScreenState { MENU_CATEGORY, MENU_BRAND, SCREEN_READY };
ScreenState state = MENU_CATEGORY;

int categoryIdx = 0; // 0 = TV, 1 = Projector, 2 = AC
int brandIdx = 0;

const char* getCategoryName(int idx) {
  if (idx == 0) return "TV";
  if (idx == 1) return "PROJECTOR";
  return "AC";
}

const char* getCategorySub(int idx) {
  if (idx == 0) return "10 brands";
  if (idx == 1) return "9 brands";
  return "9 brands";
}

int getBrandCount() {
  if (categoryIdx == 0) return TV_COUNT;
  if (categoryIdx == 1) return PROJ_COUNT;
  return AC_COUNT;
}

const char* getBrandName(int idx) {
  if (categoryIdx == 0) return TV_BRANDS[idx].name;
  if (categoryIdx == 1) return PROJ_BRANDS[idx].name;
  return AC_BRANDS[idx];
}

void drawBootSplash() {
  int w = M5.Display.width();
  int h = M5.Display.height();

  M5.Display.fillScreen(COL_BG);

  // Небольшая синяя полоса сверху и снизу
  M5.Display.fillRect(0, 0, w, 3, COL_ACCENT);
  M5.Display.fillRect(0, h - 3, w, 3, COL_ACCENT);

  M5.Display.setTextDatum(MC_DATUM);
  M5.Display.setTextColor(COL_ACCENT_SOFT, COL_BG);
  M5.Display.setTextSize(3);
  M5.Display.drawString("FLASH", w / 2, h / 2 - 10);

  M5.Display.setTextColor(COL_MUTED, COL_BG);
  M5.Display.setTextSize(1);
  M5.Display.drawString("IR CONTROLLER", w / 2, h / 2 + 18);

  // Анимация полоски загрузки
  int barW = 120;
  int barX = (w - barW) / 2;
  int barY = h / 2 + 34;
  M5.Display.drawRoundRect(barX, barY, barW, 6, 3, COL_BORDER);
  for (int i = 0; i <= barW - 4; i += 6) {
    M5.Display.fillRoundRect(barX + 2, barY + 2, i, 2, 1, COL_ACCENT);
    delay(18);
  }
  delay(220);
  M5.Display.setTextDatum(TL_DATUM);
}

void drawHeader(const char* rightLabel) {
  int w = M5.Display.width();
  M5.Display.fillRect(0, 0, w, 24, COL_HEADER);
  M5.Display.drawFastHLine(0, 24, w, COL_ACCENT);

  // Логотип слева
  M5.Display.fillCircle(12, 12, 3, COL_ACCENT);
  M5.Display.setTextSize(1);
  M5.Display.setTextDatum(ML_DATUM);
  M5.Display.setTextColor(COL_TEXT, COL_HEADER);
  M5.Display.drawString("FLASH", 20, 12);

  // Правый текст + батарея
  int bat = M5.Power.getBatteryLevel();
  String status = String(rightLabel);
  if (bat >= 0 && bat <= 100) {
    status += "  " + String(bat) + "%";
  }
  M5.Display.setTextDatum(MR_DATUM);
  M5.Display.setTextColor(COL_ACCENT_SOFT, COL_HEADER);
  M5.Display.drawString(status, w - 8, 12);
  M5.Display.setTextDatum(TL_DATUM);
}

void drawFooter(const char* hint) {
  int w = M5.Display.width();
  int h = M5.Display.height();
  M5.Display.fillRect(0, h - 18, w, 18, COL_HEADER);
  M5.Display.drawFastHLine(0, h - 18, w, COL_BORDER);

  M5.Display.setTextDatum(MC_DATUM);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(COL_MUTED, COL_HEADER);
  M5.Display.drawString(hint, w / 2, h - 9);
  M5.Display.setTextDatum(TL_DATUM);
}

void drawProgressBar(int current, int total) {
  int w = M5.Display.width();
  int barW = w - 28;
  int barX = 14;
  int barY = 104;
  int fillW = (total > 0) ? (barW - 4) * current / total : barW - 4;

  M5.Display.fillRoundRect(barX, barY, barW, 8, 4, COL_CARD);
  M5.Display.drawRoundRect(barX, barY, barW, 8, 4, COL_ACCENT_SOFT);
  if (fillW > 0) {
    M5.Display.fillRoundRect(barX + 2, barY + 2, fillW, 4, 2, COL_ACCENT);
  }
}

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

void sendACOffSingle(int idx) {
  switch (idx) {
    case 0: { IRDaikinESP ac(kIrLedPin); ac.begin(); ac.off(); ac.send(); break; }
    case 1: { IRMitsubishiAC ac(kIrLedPin); ac.begin(); ac.off(); ac.send(); break; }
    case 2: { IRPanasonicAc ac(kIrLedPin); ac.begin(); ac.off(); ac.send(); break; }
    case 3: { IRLgAc ac(kIrLedPin); ac.begin(); ac.off(); ac.send(); break; }
    case 4: { IRSamsungAc ac(kIrLedPin); ac.begin(); ac.off(); ac.send(); break; }
    case 5: { IRGreeAC ac(kIrLedPin); ac.begin(); ac.off(); ac.send(); break; }
    case 6: { IRToshibaAC ac(kIrLedPin); ac.begin(); ac.off(); ac.send(); break; }
    case 7: { IRMideaAC ac(kIrLedPin); ac.begin(); ac.off(); ac.send(); break; }
    default: break;
  }
  delay(120);
}

void sendPowerOff() {
  int w = M5.Display.width();
  M5.Display.fillRoundRect(14, 62, w - 28, 36, 8, COL_CARD_ACTIVE);
  M5.Display.drawRoundRect(14, 62, w - 28, 36, 8, COL_ACCENT);
  M5.Display.setTextDatum(MC_DATUM);
  M5.Display.setTextSize(2);
  M5.Display.setTextColor(COL_TEXT, COL_CARD_ACTIVE);
  M5.Display.drawString("SENDING...", w / 2, 80);
  M5.Display.setTextDatum(TL_DATUM);

  if (categoryIdx == 2) {
    if (brandIdx == AC_COUNT - 1) {
      int total = AC_COUNT - 1;
      for (int i = 0; i < total; i++) {
        sendACOffSingle(i);
        drawProgressBar(i + 1, total);
      }
    } else {
      sendACOffSingle(brandIdx);
      drawProgressBar(1, 2);
      sendACOffSingle(brandIdx);
      drawProgressBar(2, 2);
    }
  } else {
    const Brand* list = (categoryIdx == 0) ? TV_BRANDS : PROJ_BRANDS;
    int count = (categoryIdx == 0) ? TV_COUNT : PROJ_COUNT;

    if (list[brandIdx].codes == nullptr) {
      int total = count - 1;
      for (int i = 0; i < total; i++) {
        for (int j = 0; j < list[i].count; j++) {
          sendSingleCode(list[i].codes[j]);
        }
        drawProgressBar(i + 1, total);
      }
    } else {
      int totalSteps = list[brandIdx].count * 2;
      int step = 0;
      for (int r = 0; r < 2; r++) {
        for (int j = 0; j < list[brandIdx].count; j++) {
          sendSingleCode(list[brandIdx].codes[j]);
          step++;
          drawProgressBar(step, totalSteps);
        }
      }
    }
  }

  irsend.begin();

  M5.Display.fillRoundRect(14, 62, w - 28, 36, 8, 0x0320);
  M5.Display.drawRoundRect(14, 62, w - 28, 36, 8, COL_OK);
  M5.Display.setTextDatum(MC_DATUM);
  M5.Display.setTextSize(2);
  M5.Display.setTextColor(COL_TEXT, 0x0320);
  M5.Display.drawString("SENT!", w / 2, 80);
  M5.Display.setTextDatum(TL_DATUM);
  delay(550);
}

void drawUI() {
  int w = M5.Display.width();
  M5.Display.fillScreen(COL_BG);

  if (state == MENU_CATEGORY) {
    drawHeader("MENU");

    for (int i = 0; i < 3; i++) {
      int y = 31 + i * 27;
      bool active = (i == categoryIdx);
      uint16_t bg = active ? COL_CARD_ACTIVE : COL_CARD;
      uint16_t br = active ? COL_ACCENT : COL_BORDER;

      M5.Display.fillRoundRect(10, y, w - 20, 23, 6, bg);
      M5.Display.drawRoundRect(10, y, w - 20, 23, 6, br);
      if (active) {
        M5.Display.fillRoundRect(13, y + 4, 4, 15, 2, COL_ACCENT);
      }

      M5.Display.setTextDatum(ML_DATUM);
      M5.Display.setTextSize(2);
      M5.Display.setTextColor(active ? COL_TEXT : COL_MUTED, bg);
      M5.Display.drawString(getCategoryName(i), 24, y + 12);

      M5.Display.setTextDatum(MR_DATUM);
      M5.Display.setTextSize(1);
      M5.Display.setTextColor(active ? COL_ACCENT_SOFT : COL_MUTED, bg);
      M5.Display.drawString(getCategorySub(i), w - 18, y + 12);
    }
    M5.Display.setTextDatum(TL_DATUM);
    drawFooter("BtnB: Move  |  BtnA: Select");
  }
  else if (state == MENU_BRAND) {
    int count = getBrandCount();
    char pos[16];
    snprintf(pos, sizeof(pos), "%s %d/%d", getCategoryName(categoryIdx), brandIdx + 1, count);
    drawHeader(pos);

    int listW = w - 26;
    for (int offset = -1; offset <= 1; offset++) {
      int idx = (brandIdx + offset + count) % count;
      if (offset == 0) {
        int y = 55;
        M5.Display.fillRoundRect(10, y, listW, 28, 7, COL_CARD_ACTIVE);
        M5.Display.drawRoundRect(10, y, listW, 28, 7, COL_ACCENT);
        M5.Display.fillRoundRect(13, y + 5, 4, 18, 2, COL_ACCENT_SOFT);

        M5.Display.setTextDatum(ML_DATUM);
        M5.Display.setTextSize(2);
        M5.Display.setTextColor(COL_TEXT, COL_CARD_ACTIVE);
        M5.Display.drawString(getBrandName(idx), 24, y + 14);
      } else {
        int y = (offset < 0) ? 31 : 89;
        M5.Display.fillRoundRect(14, y, listW - 8, 20, 5, COL_CARD);
        M5.Display.setTextDatum(ML_DATUM);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(COL_MUTED, COL_CARD);
        M5.Display.drawString(getBrandName(idx), 26, y + 10);
      }
    }

    // Скроллбар справа
    int trackX = w - 10;
    int trackY = 32;
    int trackH = 76;
    M5.Display.fillRoundRect(trackX, trackY, 4, trackH, 2, COL_CARD);
    int thumbH = max(14, trackH / count);
    int thumbY = trackY + (trackH - thumbH) * brandIdx / max(1, count - 1);
    M5.Display.fillRoundRect(trackX, thumbY, 4, thumbH, 2, COL_ACCENT);

    M5.Display.setTextDatum(TL_DATUM);
    drawFooter("BtnB: Next  A: OK  HoldB: Back");
  }
  else if (state == SCREEN_READY) {
    drawHeader(getCategoryName(categoryIdx));

    // Карточка бренда
    M5.Display.setTextDatum(MC_DATUM);
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(COL_TEXT, COL_BG);
    M5.Display.drawString(getBrandName(brandIdx), w / 2, 43);

    // Главная синяя кнопка OFF
    M5.Display.fillRoundRect(14, 62, w - 28, 36, 8, COL_ACCENT);
    M5.Display.drawRoundRect(14, 62, w - 28, 36, 8, COL_ACCENT_SOFT);
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(COL_BG, COL_ACCENT);
    M5.Display.drawString("POWER OFF", w / 2, 80);

    M5.Display.setTextDatum(TL_DATUM);
    drawFooter("BtnA: Send  |  HoldB: Back");
  }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);
  M5.Display.setBrightness(110);

  irsend.begin();
  drawBootSplash();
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
      categoryIdx = (categoryIdx + 1) % 3;
      drawUI();
    } else if (state == MENU_BRAND) {
      brandIdx = (brandIdx + 1) % getBrandCount();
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
      sendPowerOff();
      drawUI();
    }
  }

  delay(15);
}
