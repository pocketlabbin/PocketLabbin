#pragma once
// Dock link configuration. Timing limits remain host-model policies.
namespace safety {
constexpr unsigned uartBaud=115200;
constexpr unsigned stableMs=200, settleMs=10, pollMs=100;
constexpr unsigned sampleGapMs=10;
// Hello gets 250 ms after power; a ping reply at least every 2 s after that.
constexpr unsigned startupMs=260, aliveMs=2000;
constexpr unsigned networkMa=50, continuousMa=150, peakMa=300;
}
