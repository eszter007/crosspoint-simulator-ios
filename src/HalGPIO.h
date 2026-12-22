#pragma once

#include <Arduino.h>
#include <BatteryMonitor.h>
#include <BoardConfig.h>
#include <InputManager.h>

// Display SPI pins (custom pins for XteinkX4, not hardware SPI defaults)
#ifndef EPD_SCLK
#define EPD_SCLK 8 // SPI Clock
#endif
#ifndef EPD_MOSI
#define EPD_MOSI 10 // SPI MOSI (Master Out Slave In)
#endif
#ifndef EPD_CS
#define EPD_CS 21 // Chip Select
#endif
#ifndef EPD_DC
#define EPD_DC 4 // Data/Command
#endif
#ifndef EPD_RST
#define EPD_RST 5 // Reset
#endif
#ifndef EPD_BUSY
#define EPD_BUSY 6 // Busy
#endif

#define SPI_MISO                                                               \
  7 // SPI MISO, shared between SD card and display (Master In Slave Out)

#define BAT_GPIO0 0 // Battery voltage

#define UART0_RXD 20 // Used for USB connection detection

class HalGPIO {
#if CROSSPOINT_EMULATED == 0
  InputManager inputMgr;
#endif

public:
  enum class DeviceType : uint8_t { X4, X3 };

private:
  DeviceType _deviceType = DeviceType::X4;

public:
  HalGPIO() = default;

  // Inline device type helpers for cleaner downstream checks
  inline bool deviceIsX3() const { return _deviceType == DeviceType::X3; }
  inline bool deviceIsX4() const { return _deviceType == DeviceType::X4; }
  bool isXteinkDevice() const;
  bool hasEdgeSideButtons() const;

  // Start button GPIO and setup SPI for screen and SD card
  void begin();
  void prepareForDeepSleep() {}

  // Clears the per-frame press/release edge latches. Must be called exactly
  // once per frame (before the firmware's loop()), NOT on every update().
  void beginFrame();
  // True between SDL_APP_WILLENTERBACKGROUND and SDL_APP_DIDENTERFOREGROUND.
  // iOS terminates an app that draws or burns CPU while backgrounded.
  bool isBackgrounded() const;

  // Button input methods
  void update();
  bool isPressed(uint8_t buttonIndex) const;
  // The power contact as read now; the host has only the emulated button state.
  bool isPowerButtonPhysicallyPressed() const { return isPressed(BTN_POWER); }
  // Capacitive page strip (eego A4) and deep-sleep pin prep: nothing to emulate.
  bool wasCapacitivePageKeyPressed(uint8_t) const { return false; }
  bool wasCapacitivePageKeyReleased(uint8_t) const { return false; }
  // Live read, independent of the per-frame edge latches. Long background steps
  // (cover thumbnail generation) run without ticking update(), so the latched
  // state is stale there; this lets them notice a press and bail out. Consumes
  // no edges -- the normal update()/wasPressed() path still sees the press.
  bool anyButtonDownRaw();
  // The firmware's serial remote control (CMD:PRESS / CMD:HOLD in debug builds) injects presses
  // through this; the simulator has its own input and no serial console, so it drops them.
  bool injectPress(uint8_t /*buttonIndex*/, uint16_t /*holdMs*/ = 0) { return false; }
  bool wasPressed(uint8_t buttonIndex) const;
  bool wasAnyPressed() const;
  bool wasReleased(uint8_t buttonIndex) const;
  bool wasAnyReleased() const;
  bool isDebouncePending() const { return false; }
  unsigned long getHeldTime() const;
  unsigned long getPowerButtonHeldTime() const;
  bool rawInputActive();
  // No touch interrupt on the host: the idle loop wakes on the poll alone.
  bool consumeTouchEdge() { return false; }
  bool wasCapacitivePagePressed() const;
  bool isCapacitivePagePressed(uint8_t buttonIndex) const;
  bool hasTouch() const;
  bool hasHomeKey() const;
  bool hasToggleSwitch() const;
  bool isToggleSwitchOn() const;
  bool wasHomeKeyPressed() const;
  bool wasHomeKeyTapped() const;
  bool wasHomeKeyLongPressed() const;
  bool wasTouchTap(float &nx, float &ny) const;
  bool wasTouchDown(float &nx, float &ny) const;
  bool wasTouchReleased() const;
  bool wasTouchReleasedAt(float &nx, float &ny) const;
  bool isTouchTapCandidate(float &nx, float &ny, unsigned long &heldMs) const;
  bool isTouchHeldAt(float &nx, float &ny) const;
  bool injectTouch(float, float, uint16_t = 0) { return false; }
  bool wasTouchLongPress(float &nx, float &ny) const;
  void suppressTouchContact();
  void discardBufferedTouch() {}
  uint32_t touchFrameTime() const { return millis(); }
  unsigned long lastTouchHeldMs() const;
  bool wasSwipe(float &nxStart, float &nyStart, float &nxEnd,
                float &nyEnd) const;
  bool wasPinch(float &scale) const { (void)scale; return false; }
  bool wasTouchActivity() const;
  // Serial CMD:TAP hook. Host serial has no input; use the input script's TAP.
  bool injectTap(float nx, float ny, unsigned long holdMs) {
    (void)nx;
    (void)ny;
    (void)holdMs;
    return false;
  }
  void setSharedConfirmPowerShortPressEmitsPower(bool enabled);
  bool consumeSimulatorSleepRequest();

  // Setup wake up GPIO and enter deep sleep
  void startDeepSleep();

  // Verify power button was held long enough after wakeup.
  // The host wake path is synthetic, so verification always succeeds.
  bool verifyPowerButtonWakeup(uint16_t requiredDurationMs = 0,
                               bool shortPressAllowed = false);

  // Check if USB is connected
  bool isUsbConnected() const;
  bool coldBootImpliesPowerButton() const {
    return isXteinkDevice() || BoardConfig::isPaperMono() ||
           BoardConfig::isSticky() || BoardConfig::isMetalioEInk4();
  }

  // Returns true once per edge (plug or unplug) since the last update()
  bool wasUsbStateChanged() const;
  void pollUsbState() {}

  enum class WakeupReason { PowerButton, AfterFlash, AfterUSBPower, Other };

  WakeupReason getWakeupReason() const;

  // Button indices
  static constexpr uint8_t BTN_BACK = 0;
  static constexpr uint8_t BTN_CONFIRM = 1;
  static constexpr uint8_t BTN_LEFT = 2;
  static constexpr uint8_t BTN_RIGHT = 3;
  static constexpr uint8_t BTN_UP = 4;
  static constexpr uint8_t BTN_DOWN = 5;
  static constexpr uint8_t BTN_POWER = 6;
};

extern HalGPIO gpio; // Singleton
