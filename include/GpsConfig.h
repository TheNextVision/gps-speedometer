#pragma once

// Assumption based on the likely M10 module; not verified on hardware yet.
// This does NOT configure the receiver. Check RMC/GGA timestamps on the device.
// Keep tools/preview.js in sync; the UI integration test checks both values.
constexpr unsigned GPS_ASSUMED_UPDATE_RATE_HZ = 10;
constexpr unsigned GPS_STATUS_INTERVAL_MS = 1000 / GPS_ASSUMED_UPDATE_RATE_HZ;
