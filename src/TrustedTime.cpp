#include <TrustedTime.h>

#include <cstdlib>
#include <ctime>

// Simulator stand-in: the host clock is trustworthy and nothing persists. For testing held
// sessions, CROSSPOINT_SIM_CLOCK_ESTIMATED=1 makes the clock count as an estimate, and
// CROSSPOINT_SIM_CLOCK_CORRECTION=<seconds> reports a correction measured for that period.
namespace trustedtime {
namespace {
constexpr int64_t SIM_PERIOD = 1;
}
void note() {}
void startSync() {}
bool syncNow(uint32_t) { return true; }
int64_t trustedNow() { return static_cast<int64_t>(time(nullptr)); }
#if !CROSSPOINT_SIM_TRUSTEDTIME_ESTIMATES
// Upstream CrossPoint's smaller API: no clock estimates or corrections.
void init() {}
void adopt(int64_t) {}
}  // namespace trustedtime
#else
void init(bool) {}
bool adopt(int64_t) { return false; }
bool clockEstimated() { return std::getenv("CROSSPOINT_SIM_CLOCK_ESTIMATED") != nullptr; }
int64_t estimatePeriod() { return clockEstimated() ? SIM_PERIOD : 0; }
bool clockCorrection(int64_t& deltaSecs, int64_t& period) {
  const char* v = std::getenv("CROSSPOINT_SIM_CLOCK_CORRECTION");
  if (!v) return false;
  deltaSecs = std::atoll(v);
  period = SIM_PERIOD;
  return true;
}
void clearClockCorrection() {}
}  // namespace trustedtime
#endif
