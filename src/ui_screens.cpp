#include "ui_screens.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include "config.h"
#include "display.h"
#include "geo.h"
#include "ui_format.h"

namespace ui {

namespace {
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
constexpr uint16_t kBg = rgb(0x10, 0x14, 0x18);
constexpr uint16_t kBlock = rgb(0x24, 0x30, 0x40);
constexpr uint16_t kSel = rgb(0xFF, 0xD4, 0x00);
constexpr uint16_t kGrey = rgb(0x88, 0x88, 0x88);
constexpr uint16_t kText = rgb(0xDD, 0xDD, 0xDD);
constexpr uint16_t kGreen = rgb(0x2E, 0x6B, 0x2E);
constexpr uint16_t kRed = rgb(0xE0, 0x30, 0x30);
constexpr int16_t kRowH = 30;

// Corta `s` com "..." até caber em `maxW` pixels na fonte atual.
void fitWidth(TFT_eSprite& f, char* s, size_t cap, int16_t maxW) {
  if (f.textWidth(s) <= maxW) return;
  size_t n = strlen(s);
  while (n > 3) {
    s[--n] = 0;
    char tmp[72];
    int m = snprintf(tmp, sizeof tmp, "%s...", s);
    if (m > 0 && (size_t)m < cap && f.textWidth(tmp) <= maxW) {
      memcpy(s, tmp, (size_t)m + 1);
      return;
    }
  }
}

// Linha de lista; sel = fundo amarelo.
void row(TFT_eSprite& f, int16_t y, const char* text, bool sel, uint16_t fg = kText,
         int16_t h = kRowH) {
  f.fillRect(0, y, SCREEN_W, h, sel ? kSel : kBg);
  f.setTextFont(2);
  f.setTextSize(1);
  f.setTextColor(sel ? TFT_BLACK : fg);
  f.setTextDatum(ML_DATUM);
  f.drawString(text, 10, y + h / 2);
}

void back(TFT_eSprite& f, bool sel) { row(f, 0, "<- Voltar", sel, kGrey, 28); }

// Seta apontando para `deg` (0 = cima, horário), centro (cx, cy), tamanho r.
void arrow(TFT_eSprite& f, int16_t cx, int16_t cy, int16_t r, double deg, uint16_t color) {
  const double a = deg * M_PI / 180.0;
  auto pt = [&](double ang, double len, double side, int16_t& x, int16_t& y) {
    // `len` ao longo da direção `ang`, `side` perpendicular a ela
    x = (int16_t)std::lround(cx + len * std::sin(ang) + side * std::cos(ang));
    y = (int16_t)std::lround(cy - len * std::cos(ang) + side * std::sin(ang));
  };
  int16_t tx, ty, lx, ly, rx, ry;
  pt(a, r, 0, tx, ty);              // ponta
  pt(a, 0, -r * 0.55, lx, ly);      // base da cabeça
  pt(a, 0, r * 0.55, rx, ry);
  f.fillTriangle(tx, ty, lx, ly, rx, ry, color);
  int16_t x1, y1, x2, y2, x3, y3, x4, y4;  // haste: retângulo atrás da cabeça
  const double w = r * 0.18;
  pt(a, 0, -w, x1, y1);
  pt(a, 0, w, x2, y2);
  pt(a, -r * 0.9, w, x3, y3);
  pt(a, -r * 0.9, -w, x4, y4);
  f.fillTriangle(x1, y1, x2, y2, x3, y3, color);
  f.fillTriangle(x1, y1, x3, y3, x4, y4, color);
}

// Direção e distância até o amigo. Retorna false se faltar posição.
struct FriendVec {
  bool ok;
  double dist, arrowDeg, rel;
  bool relative, stale;
};

FriendVec friendVec(const SharedState& s) {
  FriendVec v{};
  if (!s.peerKnown || !s.myPosKnown) return v;
  v.ok = true;
  v.dist = distanceM(s.lat, s.lon, s.peerLat, s.peerLon);
  double b = bearingDeg(s.lat, s.lon, s.peerLat, s.peerLon);
  if (s.headingKnown) {
    v.relative = true;
    v.rel = relativeBearingDeg(b, s.headingDeg);
    v.arrowDeg = v.rel;
    v.stale = s.headingStale;
  } else {
    v.arrowDeg = b;  // norte para cima
  }
  return v;
}

void centered(TFT_eSprite& f, const char* t, int16_t y, uint8_t font, uint8_t size,
              uint16_t color) {
  f.setTextFont(font);
  f.setTextSize(size);
  f.setTextColor(color);
  f.setTextDatum(MC_DATUM);
  f.drawString(t, SCREEN_W / 2, y);
}
}  // namespace

uint16_t cBg() { return kBg; }
uint16_t cBlock() { return kBlock; }
uint16_t cSel() { return kSel; }

const char* const kQuick[kQuickCount] = {"Estou bem",     "Preciso de ajuda", "Onde voce esta?",
                                         "Venha ate mim", "Ok",               "Ferido"};

void drawMenu(TFT_eSprite& f, uint8_t sel) {
  static const char* const kNames[6] = {"Amigo", "Mensagens", "Mapa", "GPS", "Scanner", "Config."};
  f.fillSprite(kBg);
  const int16_t gap = 6;
  const int16_t x = 8, w = SCREEN_W - 16;
  const int16_t h = (SCREEN_H - gap * 7) / 6;  // 6 itens verticais grandes em 320 px
  for (uint8_t i = 0; i < 6; ++i) {
    const int16_t y = gap + i * (h + gap);
    const bool s = (i == sel);
    const uint16_t bg = s ? kSel : kBlock, fg = s ? TFT_BLACK : kText;
    f.fillRoundRect(x, y, w, h, 8, bg);
    const int16_t cx = x + 28, cy = y + h / 2;
    switch (i) {  // ícones à esquerda
      case 0: arrow(f, cx, cy, 15, 45, fg); break;
      case 1:
        f.drawRect(cx - 15, cy - 10, 30, 20, fg);
        f.drawLine(cx - 15, cy - 10, cx, cy + 2, fg);
        f.drawLine(cx + 15, cy - 10, cx, cy + 2, fg);
        break;
      case 2:
        for (int k = 0; k < 3; ++k) f.drawRect(cx - 15 + k * 10, cy - 12, 10, 24, fg);
        break;
      case 3:
        f.drawCircle(cx, cy, 11, fg);
        f.drawFastHLine(cx - 15, cy, 30, fg);
        f.drawFastVLine(cx, cy - 15, 30, fg);
        break;
      case 4:
        for (int k = 0; k < 5; ++k) {
          int16_t bh = 5 + k * 5;
          f.fillRect(cx - 15 + k * 7, cy + 12 - bh, 5, bh, fg);
        }
        break;
      case 5:
        f.drawCircle(cx, cy, 10, fg);
        f.fillCircle(cx, cy, 4, fg);
        for (int k = 0; k < 8; ++k) {
          double a = k * M_PI / 4;
          f.fillCircle(cx + (int16_t)(12 * std::cos(a)), cy + (int16_t)(12 * std::sin(a)), 2, fg);
        }
        break;
    }
    f.setTextFont(4);
    f.setTextSize(1);
    f.setTextColor(fg);
    f.setTextDatum(ML_DATUM);
    f.drawString(kNames[i], x + 58, cy);
  }
}

void drawFriend(TFT_eSprite& f, const SharedState& s, uint32_t now) {
  f.fillSprite(kBg);
  back(f, true);
  FriendVec v = friendVec(s);
  char buf[40];
  if (!v.ok) {
    centered(f, s.peerKnown ? "Sem minha" : "Sem posicao", 92, 4, 1, kText);
    centered(f, s.peerKnown ? "posicao" : "do amigo", 122, 4, 1, kText);
  } else {
    // Seta grande centralizada em cima
    arrow(f, SCREEN_W / 2, 96, 48, v.arrowDeg, kSel);
    f.setTextFont(2);
    f.setTextSize(1);
    f.setTextColor(kGrey);
    f.setTextDatum(MC_DATUM);
    if (!v.relative) snprintf(buf, sizeof buf, "N^ (sem rumo)");
    else snprintf(buf, sizeof buf, "%+.0f deg do rumo", v.rel);
    f.drawString(buf, SCREEN_W / 2, 156);
    if (v.relative && v.stale) {
      f.setTextColor(kSel);
      f.drawString("rumo antigo - ande", SCREEN_W / 2, 174);
    }
    fmtDistance(v.dist, buf, sizeof buf);
    centered(f, buf, 200, 4, 1, TFT_WHITE);
  }

  // Bloco de telemetria do amigo embaixo
  f.drawFastHLine(10, 220, SCREEN_W - 20, kBlock);
  f.setTextFont(2);
  f.setTextSize(1);
  f.setTextColor(kText);
  f.setTextDatum(TL_DATUM);
  int16_t y = 228;
  if (s.hasRssi) {
    uint8_t bars = signalBars(true, s.rssi);
    snprintf(buf, sizeof buf, "Sinal: %d dBm", s.rssi);
    f.drawString(buf, 12, y);
    const int16_t bx = SCREEN_W - 44;
    for (uint8_t i = 0; i < 4; ++i) {
      int16_t bh = 4 + i * 4;
      if (i < bars) f.fillRect(bx + i * 8, y + 16 - bh, 6, bh, kText);
      else f.drawRect(bx + i * 8, y + 16 - bh, 6, bh, kGrey);
    }
  } else {
    f.drawString("Sinal: --", 12, y);
  }
  y += 22;
  char age[20];
  fmtAgeLong(s.peerRxMs != 0, now - s.peerRxMs, age, sizeof age);
  snprintf(buf, sizeof buf, "Ult. msg: %s", age);
  f.drawString(buf, 12, y);
  y += 22;
  fmtAgeLong(s.peerKnown, now - s.peerPosMs, age, sizeof age);
  snprintf(buf, sizeof buf, "Posicao: %s", age);
  f.drawString(buf, 12, y);
  y += 22;
  if (s.peerKnown || s.peerRxMs) {
    snprintf(buf, sizeof buf, "Bat. amigo: %u%%", s.peerBat);
    f.drawString(buf, 12, y);
  }
}

void drawTrendArrow(TFT_eSprite& f, int16_t x, int16_t y, PressureTrend t) {
  const uint16_t col = (t == PressureTrend::Falling) ? kRed
                       : (t == PressureTrend::Rising) ? kGreen
                                                      : kText;
  switch (t) {
    case PressureTrend::Rising:
      f.fillTriangle(x + 5, y + 2, x, y + 10, x + 10, y + 10, col);
      f.fillRect(x + 4, y + 10, 3, 5, col);
      break;
    case PressureTrend::Falling:
      f.fillRect(x + 4, y + 2, 3, 5, col);
      f.fillTriangle(x + 5, y + 15, x, y + 7, x + 10, y + 7, col);
      break;
    case PressureTrend::Steady:
      f.fillRect(x, y + 7, 6, 3, col);
      f.fillTriangle(x + 11, y + 8, x + 6, y + 4, x + 6, y + 12, col);
      break;
    case PressureTrend::Unknown:
      break;
  }
}

void drawGps(TFT_eSprite& f, const SharedState& s) {
  f.fillSprite(kBg);
  back(f, true);
  f.setTextFont(2);
  f.setTextSize(1);
  f.setTextColor(kText);
  f.setTextDatum(TL_DATUM);
  char b[56];
  int16_t y = 34;
  const int16_t step = s.pressureRapidDrop ? 23 : 25;
  auto line = [&](const char* t, uint16_t col = kText) {
    f.setTextColor(col);
    f.drawString(t, 10, y);
    y += step;
  };
  snprintf(b, sizeof b, "Fix: %s  Sats: %u  HDOP: %.1f", s.gpsFix ? "sim" : "nao", s.sats,
           s.gpsHdop < 50.0f ? s.gpsHdop : 0.0f);
  line(b);
  if (s.myPosKnown) {
    snprintf(b, sizeof b, "%s %.5f, %.5f", s.gpsFix ? "Pos:" : "Ult:", s.lat, s.lon);
    fitWidth(f, b, sizeof b, SCREEN_W - 20);
    line(b);
  } else {
    line("Pos: desconhecida");
  }
  if (s.bmeOk && s.baroAltValid) {
    snprintf(b, sizeof b, "Alt: %.0f m (%s)", s.baroAltM, s.baroCalibrated ? "baro" : "baro*");
  } else {
    snprintf(b, sizeof b, "Alt: %.0f m (GPS)", s.altM);
  }
  line(b);
  snprintf(b, sizeof b, "Vel: %.1f km/h", s.speedKmh);
  line(b);
  if (s.headingKnown) {
    snprintf(b, sizeof b, "Rumo: %.0f deg (%s)", s.headingDeg, headingSourceName(s.headingSource));
  } else {
    snprintf(b, sizeof b, "Rumo: --");
  }
  line(b);
  if (s.bmeOk) {
    snprintf(b, sizeof b, "Temp: %.1f C  Umid: %.0f%%", s.tempC, s.humidityPct);
    line(b);
    snprintf(b, sizeof b, "Press: %.1f hPa", s.pressureHpa);
    const int16_t ty = y;
    line(b);
    drawTrendArrow(f, 14 + f.textWidth(b), ty, s.pressureTrend);
  } else {
    line("Temp: --   Umid: --", kGrey);
    line("Press: --", kGrey);
  }
  if (s.pressureRapidDrop) {
    line("Alerta: queda rapida pressao!", kRed);
  }
  if (s.timeValid) {
    const DateTime& t = s.localTime;
    snprintf(b, sizeof b, "%02u/%02u/%04u %02u:%02u:%02u", t.day, t.month, t.year, t.hour,
             t.minute, t.second);
    line(b);
    snprintf(b, sizeof b, "Hora: UTC-3 (%s)", timeSourceName(s.timeSource));
    line(b, kGrey);
  } else {
    line("Hora: -- (sem fonte)", kGrey);
  }
  snprintf(b, sizeof b, "Bat: %u%% (%lu mV)%s", s.batteryPct, (unsigned long)s.batteryMv,
           s.batteryLow ? " BAIXA" : "");
  line(b, s.batteryLow ? kRed : kText);
  fmtTrackStatus(b, sizeof b, s.sdOk, s.trackRecording, s.trackPoints, s.timeValid, s.gpsFix);
  fitWidth(f, b, sizeof b, SCREEN_W - 20);
  line(b);
}

void drawSoon(TFT_eSprite& f, const char* title, const char* msg) {
  f.fillSprite(kBg);
  back(f, true);
  centered(f, title, SCREEN_H / 2 - 20, 4, 1, kText);
  centered(f, msg, SCREEN_H / 2 + 16, 2, 1, kGrey);
}

void drawMessages(TFT_eSprite& f, const MsgHistory& h, uint8_t cursor, uint32_t) {
  f.fillSprite(kBg);
  const uint8_t total = 2 + kQuickCount + h.size();
  const uint8_t visible = (uint8_t)((SCREEN_H - 28) / kRowH);  // 9 linhas em 320 px
  // Rolagem: mantém o cursor visível (item 0 = Voltar fica fixo no topo).
  uint8_t first = 1;
  if (cursor > visible) first = cursor - visible + 1;
  back(f, cursor == 0);
  char b[64];
  for (uint8_t i = 0; i < visible; ++i) {
    uint8_t item = first + i;
    if (item >= total) break;
    int16_t y = 28 + i * kRowH;
    if (item == 1) {
      row(f, y, "Escrever mensagem...", cursor == item);
    } else if (item < 2 + kQuickCount) {
      snprintf(b, sizeof b, "> %s", kQuick[item - 2]);
      row(f, y, b, cursor == item);
    } else {
      const MsgEntry& e = h.at(item - 2 - kQuickCount);
      const char* mark = e.mine ? (e.status == MsgStatus::Delivered ? " ok"
                                   : e.status == MsgStatus::Failed  ? " X"
                                                                    : " ...")
                                : "";
      char hm[8] = "";
      if (e.hasTime) snprintf(hm, sizeof hm, "%02u:%02u ", e.hour, e.minute);
      snprintf(b, sizeof b, "%s%s: %s", hm, e.from, e.text);
      // Corta pela largura real (pixels) e desenha a marca de estado alinhada à direita.
      f.setTextFont(2);
      f.setTextSize(1);
      const int16_t markW = mark[0] ? f.textWidth(mark) + 6 : 0;
      fitWidth(f, b, sizeof b, SCREEN_W - 20 - markW);
      row(f, y, b, cursor == item, e.mine ? kText : rgb(0x88, 0xBB, 0xDD));
      if (mark[0]) {
        f.setTextColor(cursor == item ? TFT_BLACK : kText);
        f.setTextDatum(MR_DATUM);
        f.drawString(mark, SCREEN_W - 8, y + kRowH / 2);
      }
    }
  }
}

void drawDetail(TFT_eSprite& f, const MsgEntry& e, uint8_t cursor, bool canResend) {
  f.fillSprite(kBg);
  back(f, cursor == 0);
  char b[64];
  f.setTextFont(2);
  f.setTextSize(1);
  f.setTextColor(kGrey);
  f.setTextDatum(TL_DATUM);
  const char* st = !e.mine ? "recebida"
                   : e.status == MsgStatus::Delivered ? "entregue"
                   : e.status == MsgStatus::Failed    ? "FALHOU"
                                                      : "enviando...";
  if (e.hasTime) snprintf(b, sizeof b, "%s  %02u:%02u  %s", e.from, e.hour, e.minute, st);
  else snprintf(b, sizeof b, "%s  %s", e.from, st);
  f.drawString(b, 10, 36);
  // Texto inteiro quebrado pela largura real em Font4.
  f.setTextFont(4);
  f.setTextColor(TFT_WHITE);
  const char* p = e.text;
  int16_t y = 62;
  const int16_t maxY = canResend ? SCREEN_H - 52 : SCREEN_H - 16;
  while (*p && y < maxY) {
    char line[50];
    size_t k = 0;
    while (p[k] && k < sizeof line - 1) {
      line[k] = p[k];
      line[k + 1] = 0;
      if (f.textWidth(line) > SCREEN_W - 20) {
        line[k] = 0;
        break;
      }
      ++k;
    }
    if (k == 0) k = 1;  // garante progresso
    line[k] = 0;
    f.drawString(line, 10, y);
    p += k;
    y += 30;
  }
  if (canResend) row(f, SCREEN_H - 36, "Reenviar", cursor == 1);
}

void drawKeyboard(TFT_eSprite& f, const KeyboardModel& kb, uint8_t cursor) {
  f.fillSprite(kBg);
  char b[24];
  snprintf(b, sizeof b, "<- Voltar   %u/%u", (unsigned)kb.length(), (unsigned)KeyboardModel::kMax);
  row(f, 0, b, cursor == 0, kGrey, 26);
  // Caixa de texto: mostra o final se não couber
  f.fillRect(6, 30, SCREEN_W - 12, 34, TFT_BLACK);
  f.drawRect(6, 30, SCREEN_W - 12, 34, kGrey);
  f.setTextFont(2);
  f.setTextSize(1);
  f.setTextColor(TFT_WHITE);
  f.setTextDatum(ML_DATUM);
  const char* t = kb.text();
  size_t n = kb.length();
  const size_t fit = 26;
  char shown[50];
  snprintf(shown, sizeof shown, "%s_", n > fit ? t + (n - fit) : t);
  f.drawString(shown, 12, 47);
  // Grade 7x7 adaptada à largura de 240 px
  const int16_t gap = 3;
  const int16_t kw = (SCREEN_W - 12 - (KeyboardModel::kCols - 1) * gap) / KeyboardModel::kCols;
  const int16_t totalW = KeyboardModel::kCols * kw + (KeyboardModel::kCols - 1) * gap;
  const int16_t gx = (SCREEN_W - totalW) / 2;
  const int16_t gy = 70;
  const int16_t kh = (SCREEN_H - gy - 6 - (KeyboardModel::kRows - 1) * gap) / KeyboardModel::kRows;
  for (size_t i = 0; i < kb.keyCount(); ++i) {
    const Key& k = kb.key(i);
    int16_t x = gx + k.col * (kw + gap), y = gy + k.row * (kh + gap);
    int16_t w = k.span * kw + (k.span - 1) * gap;
    bool sel = cursor == i + 1;
    uint16_t bg = sel ? kSel : (k.kind == KeyKind::Send ? kGreen : kBlock);
    f.fillRoundRect(x, y, w, kh, 3, bg);
    f.setTextColor(sel ? TFT_BLACK : kText);
    f.setTextDatum(MC_DATUM);
    char lbl[8];
    switch (k.kind) {
      case KeyKind::Char: snprintf(lbl, sizeof lbl, "%c", kb.label(i)); break;
      case KeyKind::Space: snprintf(lbl, sizeof lbl, "esp"); break;
      case KeyKind::Backspace: snprintf(lbl, sizeof lbl, "<x"); break;
      case KeyKind::Shift: snprintf(lbl, sizeof lbl, kb.upper() ? "abc" : "ABC"); break;
      case KeyKind::Send: snprintf(lbl, sizeof lbl, "ENVIAR"); break;
    }
    f.drawString(lbl, x + w / 2, y + kh / 2);
  }
}

void drawSettings(TFT_eSprite& f, const SettingsView& v, uint8_t cursor) {
  f.fillSprite(kBg);
  if (v.restarting) {
    centered(f, "Reiniciando...", SCREEN_H / 2, 4, 1, kText);
    return;
  }
  if (v.calibrating || v.calDone) {
    centered(f, "Calibrar bussola", 40, 4, 1, TFT_WHITE);
    char b[48];
    if (v.calibrating) {
      centered(f, "Gire o aparelho em 8", 104, 2, 1, kSel);
      centered(f, "em todas as direcoes", 126, 2, 1, kText);
      const int16_t bx = 20, by = 160, bw = SCREEN_W - 40, bh = 24;
      f.drawRect(bx, by, bw, bh, kGrey);
      int16_t fw = (int16_t)((bw - 4) * v.calPct / 100);
      if (fw > 0) f.fillRect(bx + 2, by + 2, fw, bh - 4, kSel);
      snprintf(b, sizeof b, "%u%%  (%lu amostras)", v.calPct, (unsigned long)v.calSamples);
      centered(f, b, 204, 2, 1, kText);
      centered(f, "Clique = cancelar", SCREEN_H - 28, 2, 1, kGrey);
    } else {
      centered(f, v.calSuccess ? "Calibracao salva!" : "Falhou - gire mais", 140, 2, 1,
               v.calSuccess ? kGreen : kRed);
      snprintf(b, sizeof b, "%lu amostras", (unsigned long)v.calSamples);
      centered(f, b, 174, 2, 1, kText);
      centered(f, "Clique = voltar", SCREEN_H - 28, 2, 1, kGrey);
    }
    return;
  }
  if (v.mountMode != 0) {
    char b[48];
    if (v.mountMode == 1) {
      back(f, v.mountMenuIdx == 0);
      row(f, 36, "Assistido (2 passos)", v.mountMenuIdx == 1, v.imuOk ? kText : kGrey, 34);
      snprintf(b, sizeof b, "Preset: %s", imuMountName(v.imuMount));
      fitWidth(f, b, sizeof b, SCREEN_W - 20);
      row(f, 74, b, v.mountMenuIdx == 2, kText, 34);
      centered(f, "Mudar orientacao invalida", 200, 2, 1, kGrey);
      centered(f, "a calibracao da bussola", 222, 2, 1, kGrey);
      return;
    }
    if (v.mountMode == 2) {
      centered(f, "Orientacao IMU", 44, 4, 1, TFT_WHITE);
      snprintf(b, sizeof b, "%u / %u", (unsigned)static_cast<uint8_t>(v.imuMount) + 1,
               (unsigned)kImuMountCount);
      centered(f, b, 94, 2, 1, kGrey);
      centered(f, imuMountName(v.imuMount), 150, 2, 1, kSel);
      centered(f, "Giro: trocar", SCREEN_H - 52, 2, 1, kGrey);
      centered(f, "Clique: salvar", SCREEN_H - 28, 2, 1, kGrey);
      return;
    }
    if (v.mountMode == 3) {
      centered(f, "Assistido 1/2", 44, 4, 1, TFT_WHITE);
      centered(f, "Deixe o aparelho deitado", 120, 2, 1, kSel);
      centered(f, "com a tela para cima", 144, 2, 1, kSel);
      centered(f, "Clique para capturar", SCREEN_H - 36, 2, 1, kText);
      return;
    }
    if (v.mountMode == 4) {
      centered(f, "Assistido 2/2", 44, 4, 1, TFT_WHITE);
      centered(f, "Incline o topo da tela", 120, 2, 1, kSel);
      centered(f, "para baixo (~90 graus)", 144, 2, 1, kSel);
      centered(f, "Clique para capturar", SCREEN_H - 36, 2, 1, kText);
      return;
    }
    centered(f, "Orientacao IMU", 44, 4, 1, TFT_WHITE);
    if (v.mountAssistOk) {
      centered(f, imuMountName(v.imuMount), 134, 2, 1, kGreen);
      centered(f, "Salvo! Recalibre a bussola", 174, 2, 1, kSel);
    } else {
      centered(f, "Falha na deteccao", 134, 2, 1, kRed);
      centered(f, "Incline mais e tente de novo", 174, 2, 1, kText);
    }
    centered(f, "Clique = voltar", SCREEN_H - 28, 2, 1, kGrey);
    return;
  }
  const uint8_t count = settingsItemCount(TFT_HAS_BL != 0);
  char b[48];
  const int16_t itemH = 34;
  int16_t y = 30;
  for (uint8_t i = 0; i < count; ++i) {
    const SettingsItem item = settingsItemAt(TFT_HAS_BL != 0, i);
    const bool sel = (cursor == i);
    switch (item) {
      case SettingsItem::Back:
        back(f, sel);
        break;
      case SettingsItem::Id:
        if (v.editing == SettingsItem::Id) {
          snprintf(b, sizeof b, "ID: [%c][%c] (%u/2)", v.id[0],
                   v.id[1] ? v.id[1] : ' ', v.idPos + 1);
        } else {
          snprintf(b, sizeof b, "ID: %s", v.id);
        }
        row(f, y, b, sel, kText, itemH);
        y += itemH;
        break;
      case SettingsItem::Brightness:
        snprintf(b, sizeof b, "Brilho: %u%%%s", v.brightness,
                 v.editing == SettingsItem::Brightness ? " < >" : "");
        row(f, y, b, sel, kText, itemH);
        y += itemH;
        break;
      case SettingsItem::Volume:
        snprintf(b, sizeof b, "Volume: %u%%%s", v.volume,
                 v.editing == SettingsItem::Volume ? " < >" : "");
        row(f, y, b, sel, kText, itemH);
        y += itemH;
        break;
      case SettingsItem::Declination:
        snprintf(b, sizeof b, "Declin.: %+.1f deg%s", v.declination,
                 v.editing == SettingsItem::Declination ? " <>" : "");
        row(f, y, b, sel, kText, itemH);
        y += itemH;
        break;
      case SettingsItem::CompassCal:
        snprintf(b, sizeof b, "Bussola (%s)",
                 !v.compassOk ? "--" : (v.compassCalibrated ? "cal." : "nao cal."));
        row(f, y, b, sel, v.compassOk ? kText : kGrey, itemH);
        y += itemH;
        break;
      case SettingsItem::ImuMount:
        snprintf(b, sizeof b, "IMU: %s", imuMountName(v.imuMount));
        f.setTextFont(2);
        f.setTextSize(1);
        fitWidth(f, b, sizeof b, SCREEN_W - 20);
        row(f, y, b, sel, kText, itemH);
        y += itemH;
        break;
      case SettingsItem::Channel:
        row(f, y, "Canal: 921,15 MHz (fixo)", sel, kGrey, itemH);
        y += itemH;
        break;
    }
  }
  if (v.idConflict) centered(f, "ID repetido! Mude o ID", SCREEN_H - 16, 2, 1, kRed);
}

void drawBanner(TFT_eSprite& f, const char* text) {
  f.fillRect(0, 0, SCREEN_W, 38, kSel);
  f.setTextFont(2);
  f.setTextSize(1);
  f.setTextColor(TFT_BLACK);
  f.setTextDatum(ML_DATUM);
  char b[64];
  strncpy(b, text, sizeof b - 1);
  b[sizeof b - 1] = 0;
  fitWidth(f, b, sizeof b, SCREEN_W - 16);
  f.drawString(b, 8, 19);
}

void drawScanner(TFT_eSprite& f, const ScannerModel& m, bool hwOk) {
  if (!hwOk) {
    drawSoon(f, "Scanner", "CC1101 nao detectado");
    return;
  }
  f.fillSprite(kBg);

  // Cabeçalho em 2 linhas para caber sem colisão em 240 px
  const BandDef& b = m.band();
  f.fillRect(0, 0, SCREEN_W, 46, kBlock);
  f.setTextFont(2);
  f.setTextSize(1);
  f.setTextColor(TFT_WHITE);
  f.setTextDatum(ML_DATUM);
  char title[32];
  snprintf(title, sizeof title, "Scanner  %s", b.label);
  f.drawString(title, 8, 13);

  if (m.hasData()) {
    char pk[32];
    snprintf(pk, sizeof pk, "Pico: %.1fMHz %ddBm", m.peakFreqMhz(), (int)m.peakDbm());
    f.setTextColor(kSel);
    f.drawString(pk, 8, 33);
  }

  // Aviso discreto quando varrendo fora da faixa otimizada do módulo
  const bool offBand = m.isOffBand();
  if (offBand) {
    char warn[48];
    snprintf(warn, sizeof warn, "Otimizado p/ %u MHz (sens. reduzida)", (unsigned)m.hwBandMhz());
    f.setTextFont(1);
    f.setTextSize(1);
    f.setTextColor(kSel);
    f.setTextDatum(TC_DATUM);
    f.drawString(warn, SCREEN_W / 2, 50);
  }

  // Área do espectro: 60 barras x 4 px (3 px barra + 1 px espaço) = 240 px na horizontal
  constexpr int16_t kBarStep = 4;
  constexpr int16_t kBarW = 3;
  constexpr int16_t kGraphW = ScannerModel::kBins * kBarStep;
  const int16_t kGraphX = (SCREEN_W - kGraphW) / 2;
  const int16_t kGraphY = offBand ? 62 : 52;
  const int16_t kBottom = SCREEN_H - 42;
  const int16_t kGraphH = kBottom - kGraphY;
  const uint16_t kGrid = rgb(0x28, 0x34, 0x42);
  const uint16_t kBar = rgb(0x28, 0xB8, 0x60);
  const uint16_t kBarStrong = rgb(0xF0, 0x60, 0x20);
  const uint16_t kCursorCol = rgb(0x40, 0x68, 0x90);

  // Linhas de referência (-100, -80, -60 dBm)
  for (int16_t ref : {-100, -80, -60}) {
    const int16_t y = kBottom - (int16_t)rssiToBarHeight(ref, kGraphH);
    f.drawFastHLine(kGraphX, y, kGraphW, kGrid);
  }
  f.drawFastHLine(kGraphX, kGraphY, kGraphW, kGrid);
  f.drawFastHLine(kGraphX, kBottom, kGraphW, kGrid);

  // Linha sutil indicando a posição atual da varredura
  const int16_t curX = kGraphX + m.cursor() * kBarStep + 1;
  f.drawFastVLine(curX, kGraphY, kGraphH, kCursorCol);

  for (uint8_t i = 0; i < ScannerModel::kBins; ++i) {
    const int16_t x = kGraphX + i * kBarStep;
    const int16_t dbm = m.rssi(i);
    const uint16_t bh = rssiToBarHeight(dbm, kGraphH);
    if (bh > 0) {
      f.fillRect(x, kBottom - (int16_t)bh, kBarW, (int16_t)bh, dbm >= -65 ? kBarStrong : kBar);
    }
    const uint16_t ph = rssiToBarHeight(m.peak(i), kGraphH);
    if (ph > 0) {
      const int16_t py = kBottom - (int16_t)ph;
      f.fillRect(x, py > kGraphY ? py : kGraphY, kBarW, 2, kSel);
    }
  }

  // Rodapé: início / meio / fim da faixa + dica de controles.
  const float fStart = m.binFreqMhz(0);
  const float fMid = m.binFreqMhz(ScannerModel::kBins / 2);
  const float fEnd = m.binFreqMhz(ScannerModel::kBins - 1);
  char s0[16], s1[16], s2[16];
  snprintf(s0, sizeof s0, "%.1f", fStart);
  snprintf(s1, sizeof s1, "%.1f MHz", fMid);
  snprintf(s2, sizeof s2, "%.1f", fEnd);

  f.setTextFont(1);
  f.setTextSize(1);
  f.setTextColor(kGrey);
  f.setTextDatum(TL_DATUM);
  f.drawString(s0, 4, kBottom + 5);
  f.setTextDatum(TC_DATUM);
  f.drawString(s1, SCREEN_W / 2, kBottom + 5);
  f.setTextDatum(TR_DATUM);
  f.drawString(s2, SCREEN_W - 4, kBottom + 5);

  f.setTextFont(2);
  f.setTextDatum(BC_DATUM);
  f.setTextColor(kGrey);
  f.drawString("Giro: faixa  Clique: voltar", SCREEN_W / 2, SCREEN_H - 4);
}

}  // namespace ui
