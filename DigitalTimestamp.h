// RC2h: align millis()/micros() snapshots across millisecond boundaries.
// Modular unsigned arithmetic also handles micros() rollover (~71 minutes).
// Pure C++ helper: testable on the host without changing the IRQ payload.
#ifndef ODL_DIGITAL_TIMESTAMP_H
#define ODL_DIGITAL_TIMESTAMP_H
#include <stdint.h>
struct DigitalTimestamp {
  uint32_t ms;
  uint16_t subUs;
  bool aligned;
};
static inline DigitalTimestamp alignDigitalTimestamp(uint32_t ms, uint32_t us) {
  // micros() and millis() are not read atomically. Select the millisecond
  // containing the captured microsecond instant, allowing +/-1 ms skew.
  uint32_t frac=(uint32_t)(us-(uint32_t)(ms*1000UL));
  if(frac<1000UL)return {ms,(uint16_t)frac,true};
  const uint32_t previous=ms-1UL;
  frac=(uint32_t)(us-(uint32_t)(previous*1000UL));
  if(frac<1000UL)return {previous,(uint16_t)frac,true};
  const uint32_t next=ms+1UL;
  frac=(uint32_t)(us-(uint32_t)(next*1000UL));
  if(frac<1000UL)return {next,(uint16_t)frac,true};
  // If MCU time bases differ by more than 1 ms, preserve old behaviour
  // and expose it through the diagnostics counter; never invent time.
  return {ms,(uint16_t)(us%1000UL),false};
}
#endif
