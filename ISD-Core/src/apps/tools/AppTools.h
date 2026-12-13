#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "SensorState.h"
#include "UplinkBridge.h"
#include "../../storage/StorageManager.h"

enum ToolsViewMode {
  TOOLS_VIEW_LIST = 0,
  TOOLS_VIEW_UPLINK,
  TOOLS_VIEW_SPIRIT
};

class AppTools {
private:
  LGFX_Sprite* canvas = nullptr;
  LGFX* display = nullptr;

  uint16_t COLOR_BG;
  uint16_t COLOR_ORANGE_BRIGHT;
  uint16_t COLOR_ORANGE_MID;
  uint16_t COLOR_ORANGE_DIM;
  uint16_t COLOR_ORANGE_DARK;

  ToolsViewMode viewMode = TOOLS_VIEW_LIST;
  int selectedTool = 0;
  int toolScrollOffset = 0;

  static const int TOOL_COUNT = 2;
  const char* toolNames[TOOL_COUNT] = {
    "NX-UPLINK",
    "SPIRIT LEVEL"
  };

  // NX-Uplink submenu state (2 interactive rows: 0 = UPLINK ON/OFF, 1 = ADD DEVICE)
  int selectedUplinkItem = 0;

  // Spirit Level state
  float calibRoll = 0.0f;
  float calibPitch = 0.0f;
  bool calibrated = false;
  float lastPitch = 0.0f;
  float lastRoll = 0.0f;
  bool isLevelLocked = false;

  uint32_t lastPulseAnim = 0;
  bool pulseState = false;

public:
  AppTools(LGFX* tft) : display(tft) {}

  void init(LGFX_Sprite* spr, uint16_t bg, uint16_t bright, uint16_t mid, uint16_t dim, uint16_t dark) {
    canvas = spr;
    COLOR_BG = bg;
    COLOR_ORANGE_BRIGHT = bright;
    COLOR_ORANGE_MID = mid;
    COLOR_ORANGE_DIM = dim;
    COLOR_ORANGE_DARK = dark;
  }

  void onEnter() {
    viewMode = TOOLS_VIEW_LIST;
    selectedTool = 0;
    toolScrollOffset = 0;
    selectedUplinkItem = 0;
    isLevelLocked = false;
  }

  // Returns false when exiting root Tools menu back to OS App Menu
  bool handleNavBtn() {
    if (viewMode == TOOLS_VIEW_UPLINK) {
      if (UplinkBridge::isBlePairing()) {
        UplinkBridge::stopPairing();
      }
      viewMode = TOOLS_VIEW_LIST;
      HAL::buzzPip(2400, 10);
      return true;
    }
    if (viewMode == TOOLS_VIEW_SPIRIT) {
      viewMode = TOOLS_VIEW_LIST;
      HAL::buzzPip(2400, 10);
      return true;
    }
    HAL::buzzPip(2000, 15);
    return false;
  }

  void handleNavLeft() {
    if (viewMode == TOOLS_VIEW_LIST) {
      selectedTool = (selectedTool + TOOL_COUNT - 1) % TOOL_COUNT;
      if (selectedTool < toolScrollOffset) {
        toolScrollOffset = selectedTool;
      } else if (selectedTool >= toolScrollOffset + 4) {
        toolScrollOffset = selectedTool - 3;
      }
      HAL::buzzPip(2800, 10);
    } else if (viewMode == TOOLS_VIEW_UPLINK) {
      selectedUplinkItem = (selectedUplinkItem == 0) ? 1 : 0;
      HAL::buzzPip(2800, 10);
    }
  }

  void handleNavRight() {
    if (viewMode == TOOLS_VIEW_LIST) {
      selectedTool = (selectedTool + 1) % TOOL_COUNT;
      if (selectedTool < toolScrollOffset) {
        toolScrollOffset = selectedTool;
      } else if (selectedTool >= toolScrollOffset + 4) {
        toolScrollOffset = selectedTool - 3;
      }
      HAL::buzzPip(2800, 10);
    } else if (viewMode == TOOLS_VIEW_UPLINK) {
      selectedUplinkItem = (selectedUplinkItem == 0) ? 1 : 0;
      HAL::buzzPip(2800, 10);
    }
  }

  void handleNavPush() {
    if (viewMode == TOOLS_VIEW_LIST) {
      if (selectedTool == 0) {
        viewMode = TOOLS_VIEW_UPLINK;
        selectedUplinkItem = 0;
      } else {
        viewMode = TOOLS_VIEW_SPIRIT;
      }
      HAL::buzzPip(3600, 14);
      return;
    }

    if (viewMode == TOOLS_VIEW_UPLINK) {
      if (selectedUplinkItem == 0) {
        bool nextState = !UplinkBridge::isBleActive();
        UplinkBridge::setBleActive(nextState);
        StorageManager::extractConfigFromHAL(StorageManager::getActiveConfig());
        StorageManager::saveConfig(StorageManager::getActiveConfig());
        HAL::buzzPip(nextState ? 4000 : 2200, 15);
      } else {
        if (!UplinkBridge::isBleActive()) {
          HAL::buzzPip(1600, 20);
        } else if (UplinkBridge::isBlePairing()) {
          UplinkBridge::stopPairing();
          HAL::buzzPip(2200, 14);
        } else {
          UplinkBridge::startPairing(60000);
          HAL::buzzPip(4200, 18);
        }
      }
      return;
    }

    if (viewMode == TOOLS_VIEW_SPIRIT) {
      if (calibrated) {
        calibPitch = 0.0f;
        calibRoll = 0.0f;
        calibrated = false;
        HAL::buzzPip(2400, 15);
      } else {
        calibPitch = lastPitch;
        calibRoll = lastRoll;
        calibrated = true;
        HAL::buzzPip(4400, 15);
      }
    }
  }

  void render(const SensorState& state) {
    if (!canvas) return;

    lastPitch = state.pitch;
    lastRoll = state.roll;

    canvas->fillSprite(COLOR_BG);

    // Outer Bounding Box & Header Divider (identical to AppSettings)
    canvas->drawRect(4, 4, 232, 232, COLOR_ORANGE_DIM);
    canvas->drawFastHLine(4, 28, 232, COLOR_ORANGE_DIM);

    // Global ISD Header
    canvas->setTextSize(1);
    canvas->setTextDatum(TL_DATUM);
    canvas->setTextColor(COLOR_ORANGE_MID, COLOR_BG);
    canvas->drawString("ISD-Core // ", 10, 10);
    canvas->setTextColor(COLOR_ORANGE_BRIGHT, COLOR_BG);
    if (viewMode == TOOLS_VIEW_LIST) {
      canvas->drawString("TOOLS", 82, 10);
    } else if (viewMode == TOOLS_VIEW_UPLINK) {
      canvas->drawString("NX-UPLINK", 82, 10);
    } else {
      canvas->drawString("LEVEL", 82, 10);
    }

    // Battery Indicator (identical to AppSettings)
    char batBuf[16];
    if (state.batPercent > 0.0f) {
      int displayPct = (int)constrain(roundf(state.batPercent), 0.0f, 100.0f);
      if (state.usbConnected || state.isCharging) {
        snprintf(batBuf, sizeof(batBuf), "%d%% [CHG]", displayPct);
      } else {
        snprintf(batBuf, sizeof(batBuf), "%d%%", displayPct);
      }
      canvas->setTextColor(COLOR_ORANGE_BRIGHT, COLOR_BG);
    } else {
      snprintf(batBuf, sizeof(batBuf), "--%%");
      canvas->setTextColor(COLOR_ORANGE_DIM, COLOR_BG);
    }
    canvas->drawRightString(batBuf, 230, 10);

    // Body View
    if (viewMode == TOOLS_VIEW_LIST) {
      renderToolList();
    } else if (viewMode == TOOLS_VIEW_UPLINK) {
      renderUplinkMenu();
    } else {
      renderSpiritLevel(state);
    }

    // Bottom Navigation Bar (identical to AppSettings)
    canvas->drawFastHLine(4, 206, 232, COLOR_ORANGE_DARK);
    canvas->setTextDatum(MC_DATUM);
    canvas->setTextColor(COLOR_ORANGE_DIM, COLOR_BG);
    if (viewMode == TOOLS_VIEW_LIST) {
      canvas->drawString("[PUSH] OPEN   [L/R] NAV   [BTN] BACK", 120, 220);
    } else if (viewMode == TOOLS_VIEW_UPLINK) {
      canvas->drawString("[PUSH] EDIT   [L/R] NAV   [BTN] BACK", 120, 220);
    } else {
      canvas->drawString(calibrated ? "[PUSH] RESET ZERO     [BTN] BACK" : "[PUSH] ZERO HORIZON   [BTN] BACK", 120, 220);
    }
    canvas->setTextDatum(TL_DATUM);

    canvas->pushSprite(0, 0);
  }

private:
  // Settings-style StackPanel of horizontal rounded tool items
  void renderToolList() {
    bool hasScroll = (TOOL_COUNT > 4);

    int boxX = hasScroll ? 10 : 12;
    int boxW = hasScroll ? 210 : 216;
    const int boxH = 34;
    const int gap = 6;
    const int startY = 36;
    const int textYOffset = 9;
    const int visCount = 4;

    if (selectedTool < toolScrollOffset) {
      toolScrollOffset = selectedTool;
    } else if (selectedTool >= toolScrollOffset + visCount) {
      toolScrollOffset = selectedTool - visCount + 1;
    }
    toolScrollOffset = constrain(toolScrollOffset, 0, max(0, TOOL_COUNT - visCount));

    for (int v = 0; v < visCount && (toolScrollOffset + v) < TOOL_COUNT; v++) {
      int i = toolScrollOffset + v;
      int y = startY + (v * (boxH + gap));
      bool isSelected = (i == selectedTool);

      uint16_t boxBg = isSelected ? COLOR_ORANGE_DARK : COLOR_BG;
      uint16_t borderCol = isSelected ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_DIM;
      uint16_t textCol = isSelected ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_MID;

      canvas->fillRoundRect(boxX, y, boxW, boxH, 4, boxBg);
      canvas->drawRoundRect(boxX, y, boxW, boxH, 4, borderCol);

      if (isSelected) {
        canvas->fillRoundRect(boxX + 3, y + 4, 3, boxH - 8, 2, COLOR_ORANGE_BRIGHT);
      }

      canvas->setTextDatum(TL_DATUM);
      canvas->setTextColor(textCol, boxBg);
      canvas->drawString(toolNames[i], boxX + 16, y + textYOffset, &fonts::Font2);

      // Right-aligned chevron (or live status tag for NX-UPLINK)
      if (i == 0 && UplinkBridge::isBleConnected()) {
        canvas->setTextColor(COLOR_ORANGE_BRIGHT, boxBg);
        canvas->drawRightString("[LINK] >", boxX + boxW - 10, y + textYOffset, &fonts::Font2);
      } else if (i == 0 && UplinkBridge::isBlePairing()) {
        canvas->setTextColor(COLOR_ORANGE_BRIGHT, boxBg);
        canvas->drawRightString("[PAIR] >", boxX + boxW - 10, y + textYOffset, &fonts::Font2);
      } else {
        canvas->setTextColor(isSelected ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_DIM, boxBg);
        canvas->drawRightString(">", boxX + boxW - 12, y + textYOffset, &fonts::Font2);
      }
    }

    if (hasScroll) {
      int trackX = 226;
      int trackY = startY;
      int trackH = (visCount * boxH) + ((visCount - 1) * gap);
      canvas->fillRoundRect(trackX, trackY, 3, trackH, 1, COLOR_ORANGE_DARK);
      int thumbH = max(24, (visCount * trackH) / TOOL_COUNT);
      int maxScroll = TOOL_COUNT - visCount;
      int thumbY = trackY + (toolScrollOffset * (trackH - thumbH)) / maxScroll;
      canvas->fillRoundRect(trackX, thumbY, 3, thumbH, 1, COLOR_ORANGE_BRIGHT);
    }
  }

  // Settings-style StackPanel for NX-Uplink controls + compact status panel
  void renderUplinkMenu() {
    uint32_t now = millis();
    if (now - lastPulseAnim > 350) {
      lastPulseAnim = now;
      pulseState = !pulseState;
    }

    bool bleOn = UplinkBridge::isBleActive();
    bool bleConn = UplinkBridge::isBleConnected();
    bool pairing = UplinkBridge::isBlePairing();
    bool paired = UplinkBridge::hasPairedDevice();
    uint16_t remSec = UplinkBridge::getPairingRemainingSec();

    const int boxX = 12;
    const int boxW = 216;
    const int boxH = 34;
    const int gap = 6;
    const int startY = 36;
    const int textYOffset = 9;

    // Row 0: UPLINK [ON/OFF]
    {
      int y = startY;
      bool isSelected = (selectedUplinkItem == 0);
      uint16_t boxBg = isSelected ? COLOR_ORANGE_DARK : COLOR_BG;
      uint16_t borderCol = isSelected ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_DIM;
      uint16_t textCol = isSelected ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_MID;

      canvas->fillRoundRect(boxX, y, boxW, boxH, 4, boxBg);
      canvas->drawRoundRect(boxX, y, boxW, boxH, 4, borderCol);
      if (isSelected) {
        canvas->fillRoundRect(boxX + 3, y + 4, 3, boxH - 8, 2, COLOR_ORANGE_BRIGHT);
      }

      canvas->setTextDatum(TL_DATUM);
      canvas->setTextColor(textCol, boxBg);
      canvas->drawString("UPLINK", boxX + 14, y + textYOffset, &fonts::Font2);

      canvas->setTextColor(isSelected ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_DIM, boxBg);
      canvas->drawRightString(bleOn ? "[ON]" : "[OFF]", boxX + boxW - 10, y + textYOffset, &fonts::Font2);
    }

    // Row 1: ADD DEVICE [PAIR / 58s / --]
    {
      int y = startY + boxH + gap;
      bool isSelected = (selectedUplinkItem == 1);
      uint16_t boxBg = isSelected ? COLOR_ORANGE_DARK : COLOR_BG;
      uint16_t borderCol = isSelected
          ? (bleOn ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_MID)
          : (bleOn ? COLOR_ORANGE_DIM : COLOR_ORANGE_DARK);
      uint16_t textCol = bleOn
          ? (isSelected ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_MID)
          : COLOR_ORANGE_DIM;

      canvas->fillRoundRect(boxX, y, boxW, boxH, 4, boxBg);
      canvas->drawRoundRect(boxX, y, boxW, boxH, 4, borderCol);
      if (isSelected) {
        canvas->fillRoundRect(boxX + 3, y + 4, 3, boxH - 8, 2, bleOn ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_DIM);
      }

      canvas->setTextDatum(TL_DATUM);
      canvas->setTextColor(textCol, boxBg);
      canvas->drawString(pairing ? "STOP PAIRING" : "ADD DEVICE", boxX + 14, y + textYOffset, &fonts::Font2);

      char valBuf[16];
      if (!bleOn) {
        snprintf(valBuf, sizeof(valBuf), "[--]");
      } else if (pairing) {
        snprintf(valBuf, sizeof(valBuf), "[%us]", remSec);
      } else {
        snprintf(valBuf, sizeof(valBuf), "[PAIR]");
      }
      canvas->setTextColor((isSelected && bleOn) ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_DIM, boxBg);
      canvas->drawRightString(valBuf, boxX + boxW - 10, y + textYOffset, &fonts::Font2);

      // Subtle countdown bar along bottom of row when pairing is active
      if (pairing) {
        int barW = (int)(((long)(boxW - 16) * (long)remSec) / 60L);
        if (barW < 0) barW = 0;
        if (barW > (boxW - 16)) barW = boxW - 16;
        if (barW > 0) {
          canvas->fillRect(boxX + 8, y + boxH - 3, barW, 2, COLOR_ORANGE_BRIGHT);
        }
      }
    }

    // Compact Live Link Status Card (non-interactive glance area)
    int cardY = startY + (boxH + gap) * 2 + 6;
    int cardH = 74;
    canvas->drawRoundRect(boxX, cardY, boxW, cardH, 4, COLOR_ORANGE_DARK);

    // Status line with live dot
    int dotX = boxX + 14;
    int dotY = cardY + 16;
    if (bleConn) {
      canvas->fillCircle(dotX, dotY, 4, pulseState ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_MID);
    } else if (pairing) {
      canvas->fillCircle(dotX, dotY, 4, pulseState ? COLOR_ORANGE_BRIGHT : COLOR_BG);
      canvas->drawCircle(dotX, dotY, 4, COLOR_ORANGE_BRIGHT);
    } else if (bleOn) {
      canvas->drawCircle(dotX, dotY, 4, COLOR_ORANGE_MID);
    } else {
      canvas->drawCircle(dotX, dotY, 4, COLOR_ORANGE_DARK);
    }

    canvas->setTextDatum(TL_DATUM);
    canvas->setTextColor(bleConn || pairing ? COLOR_ORANGE_BRIGHT : COLOR_ORANGE_MID, COLOR_BG);
    if (bleConn) {
      canvas->drawString("LINKED", boxX + 26, cardY + 9, &fonts::Font2);
    } else if (pairing) {
      canvas->drawString("PAIRING OPEN", boxX + 26, cardY + 9, &fonts::Font2);
    } else if (bleOn) {
      canvas->drawString(paired ? "STANDBY" : "NOT PAIRED", boxX + 26, cardY + 9, &fonts::Font2);
    } else {
      canvas->drawString("RADIO OFF", boxX + 26, cardY + 9, &fonts::Font2);
    }

    canvas->drawFastHLine(boxX + 10, cardY + 32, boxW - 20, COLOR_ORANGE_DARK);

    // Device ID & Privacy hint
    canvas->setTextColor(COLOR_ORANGE_DIM, COLOR_BG);
    canvas->drawString("ID:", boxX + 12, cardY + 40, &fonts::Font0);
    canvas->setTextColor(COLOR_ORANGE_MID, COLOR_BG);
    canvas->drawString(UplinkBridge::getDeviceId(), boxX + 34, cardY + 40, &fonts::Font0);

    canvas->setTextColor(COLOR_ORANGE_DIM, COLOR_BG);
    if (pairing) {
      canvas->drawString("Open NX-Uplink -> Scan", boxX + 12, cardY + 56, &fonts::Font0);
    } else if (!bleOn) {
      canvas->drawString("BLE off (0mA standby)", boxX + 12, cardY + 56, &fonts::Font0);
    } else if (bleConn) {
      canvas->drawString("Background sync active", boxX + 12, cardY + 56, &fonts::Font0);
    } else {
      canvas->drawString(paired ? "Hidden / Auto-reconnect" : "Select ADD DEVICE to pair", boxX + 12, cardY + 56, &fonts::Font0);
    }
  }

  void renderSpiritLevel(const SensorState& state) {
    int cx = 120;
    int cy = 112;
    int maxR = 60;

    canvas->drawCircle(cx, cy, maxR, COLOR_ORANGE_MID);
    canvas->drawCircle(cx, cy, 40, COLOR_ORANGE_DARK);
    canvas->drawCircle(cx, cy, 18, COLOR_ORANGE_DARK);
    canvas->drawCircle(cx, cy, 8, COLOR_ORANGE_BRIGHT);

    canvas->drawFastHLine(cx - maxR - 6, cy, (maxR - 18), COLOR_ORANGE_DARK);
    canvas->drawFastHLine(cx + 18, cy, (maxR - 18), COLOR_ORANGE_DARK);
    canvas->drawFastVLine(cx, cy - maxR - 6, (maxR - 18), COLOR_ORANGE_DARK);
    canvas->drawFastVLine(cx, cy + 18, (maxR - 18), COLOR_ORANGE_DARK);

    float p = state.pitch - calibPitch;
    float r = state.roll - calibRoll;

    float tiltX = -p;
    float tiltY = -r;
    float bx = cx + (tiltX * 2.1f);
    float by = cy + (tiltY * 2.1f);

    float dx = bx - cx;
    float dy = by - cy;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist > (maxR - 8)) {
      bx = cx + (dx / dist) * (maxR - 8);
      by = cy + (dy / dist) * (maxR - 8);
    }

    bool locked = (fabsf(tiltX) < 0.8f && fabsf(tiltY) < 0.8f);
    if (locked && !isLevelLocked) {
      HAL::buzzPip(4400, 15);
    }
    isLevelLocked = locked;

    if (locked) {
      canvas->fillCircle(cx, cy, 8, COLOR_ORANGE_BRIGHT);
      canvas->drawCircle(cx, cy, 12, COLOR_ORANGE_BRIGHT);
    } else {
      canvas->fillCircle((int)bx, (int)by, 7, COLOR_ORANGE_MID);
      canvas->drawCircle((int)bx, (int)by, 8, COLOR_ORANGE_BRIGHT);
    }

    canvas->setTextDatum(MC_DATUM);
    if (locked) {
      canvas->setTextColor(COLOR_ORANGE_BRIGHT, COLOR_BG);
      canvas->drawString("[ === LEVEL LOCKED === ]", cx, 188, &fonts::Font2);
    } else {
      canvas->setTextColor(COLOR_ORANGE_BRIGHT, COLOR_BG);
      char degBuf[36];
      if (calibrated) {
        snprintf(degBuf, sizeof(degBuf), "P:%+05.1f R:%+05.1f [CAL]", p, r);
      } else {
        snprintf(degBuf, sizeof(degBuf), "PITCH: %+05.1f   ROLL: %+05.1f", p, r);
      }
      canvas->drawString(degBuf, cx, 188, &fonts::Font0);
    }
    canvas->setTextDatum(TL_DATUM);
  }
};
