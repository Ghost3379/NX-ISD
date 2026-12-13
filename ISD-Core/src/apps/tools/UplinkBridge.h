#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "SensorState.h"
#include "HAL.h"
#include "pins.h"

enum MatrixPattern {
  PATTERN_OFF = 0,
  PATTERN_CYBER_RADAR,
  PATTERN_MATRIX_RAIN,
  PATTERN_SPECTRUM_PLASMA,
  PATTERN_NEON_TRACER,
  PATTERN_GLYPH_BREATH,
  PATTERN_QUANTUM_RIPPLE,
  PATTERN_CUSTOM
};

class UplinkBridge {
private:
  static bool streamActive;
  static uint32_t streamIntervalMs;
  static uint32_t lastStreamTime;
  static uint32_t packetsSent;
  static String lastCommand;
  static uint32_t lastCommandTime;
  static bool buzzerEnabled;
  static uint8_t displayBrightness;

  // BLE state
  static bool bleActive;
  static bool bleConnected;
  static bool blePairingMode;
  static bool bleHasPairedDevice;
  static uint32_t blePairingEndMs;
  static volatile bool bleNeedRestartAdv;
  static volatile bool bleJustPaired;
  static uint32_t bleDisconnectMs;
  static uint16_t bleConnId;
  static char deviceId[20];

  // Thread-safe BLE RX command queue (BLE task -> Core 1 main loop)
  static constexpr uint8_t BLE_RX_QUEUE_SIZE = 8;
  static constexpr uint16_t BLE_RX_MAX_LEN = 256;
  static char bleRxQueue[BLE_RX_QUEUE_SIZE][BLE_RX_MAX_LEN];
  static volatile uint8_t bleRxHead;
  static volatile uint8_t bleRxTail;

  // NeoPixel matrix state
  static bool matrixPower;
  static uint8_t matrixBrightness;
  static MatrixPattern currentPattern;
  static uint32_t lastMatrixFrame;
  static uint8_t matrixStep;
  static uint32_t customPixels[16];

  // Incoming serial line buffer
  static char rxBuffer[512];
  static uint16_t rxIndex;

  // Virtual navigation latches (injected into main loop)
  static volatile bool virtualNavLeft;
  static volatile bool virtualNavRight;
  static volatile bool virtualNavPush;
  static volatile bool virtualNavBtn;

  static void updateMatrixAnimation();
  static void sendBleFramed(const char* payload, size_t len);
  static void sendResponse(const char* payload, bool toBle = true);
  static void drainBleQueue();
  static void initDeviceId();
  static void configureBleAdvertising(bool discoverable);

public:
  static void begin(bool autoStartBle = false);
  static void pollSerial();
  static void enqueueBleCommand(const char* data, size_t len);
  static void processCommand(const char* cmd);
  static void update(const SensorState& state);
  static const char* getDeviceId();

  // Virtual navigation consumption
  static bool consumeNavLeft();
  static bool consumeNavRight();
  static bool consumeNavPush();
  static bool consumeNavBtn();

  // Display Live Mirror Streaming (Virtual Display)
  static bool mirrorActive;
  static uint32_t lastMirrorFrameTime;
  static uint32_t lastMirrorHeartbeat;
  static void sendMirrorFrame(LGFX_Sprite* canvas);
  static bool isMirrorActive() { return mirrorActive; }
  static void setMirrorActive(bool active);

  // Status accessors for UI
  static bool isStreamActive() { return streamActive; }
  static void setStreamActive(bool active) { streamActive = active; }
  static void toggleStream() { streamActive = !streamActive; }
  static uint32_t getPacketsSent() { return packetsSent; }
  static const char* getLastCommand() { return lastCommand.c_str(); }
  static uint32_t getLastCommandAgeMs() { return millis() - lastCommandTime; }
  static uint32_t getStreamRateHz() { return (streamIntervalMs > 0) ? (1000 / streamIntervalMs) : 0; }
  static void setStreamRateHz(uint8_t hz);

  static bool getMatrixPower() { return matrixPower; }
  static void setMatrixPower(bool on);
  static uint8_t getMatrixBrightness() { return matrixBrightness; }
  static void setMatrixBrightness(uint8_t b);

  static MatrixPattern getMatrixPattern() { return currentPattern; }
  static void setMatrixPattern(MatrixPattern pat);
  static void setCustomPixels(const uint32_t pixels[16]);

  // BLE Uplink Bridge
  static bool isBleActive() { return bleActive; }
  static bool isBleConnected() { return bleConnected; }
  static bool isBlePairing() { return blePairingMode; }
  static bool hasPairedDevice() { return bleHasPairedDevice; }
  static uint16_t getPairingRemainingSec();
  static void setBleActive(bool active);
  static void setPairedState(bool paired);
  static void startPairing(uint32_t durationMs = 60000);
  static void stopPairing();
  static void onBleConnect(uint16_t connId);
  static void onBleDisconnect();
};
