#include <HalDisplay.h>
#include <SimulatorOnScreenControls.h>

#include <string>

// The native input tests run without a display or on-screen controls.
void scheduleSimulatorScreenshot(const std::string &) {}

HalDisplay::HalDisplay() {}
HalDisplay::~HalDisplay() {}
void HalDisplay::requestPresent() {}
HalDisplay display;

namespace SimulatorOnScreenControls {
bool handlePress(int, int) { return false; }
bool handleRelease() { return false; }
bool capturing() { return false; }
} // namespace SimulatorOnScreenControls
