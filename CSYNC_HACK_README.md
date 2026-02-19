# CSYNC_HACK Implementation

## Overview

The CSYNC_HACK is a software solution that allows the ESPectrum emulator to work with **both** types of VGA to SCART cables:

1. **Cable with XNOR logic gate**: `csync = hsync XNOR vsync`
2. **Cable without logic gate**: `csync = hsync` (direct routing)

## How It Works

### Normal Operation (without CSYNC_HACK)

- **hsync pin (GPIO 23, bit 6)**: Outputs hsync signal
- **vsync pin (GPIO 15, bit 7)**: Outputs vsync signal
- Only works with cables that have an XNOR gate to combine the signals

### With CSYNC_HACK Enabled

- **hsync pin (GPIO 23, bit 6)**: Outputs `csync = hsync XNOR vsync`
- **vsync pin (GPIO 15, bit 7)**: Outputs constant **HIGH** (logic 1)

This makes both cable types work:

#### Cable without XNOR gate (direct routing)
- Reads hsync pin → gets `hsync XNOR vsync` = correct composite sync ✓

#### Cable with XNOR gate
- Computes: `(hsync XNOR vsync) XNOR HIGH`
- Since `X XNOR HIGH = X`, the output equals `hsync XNOR vsync` = correct composite sync ✓

## How to Enable

1. Open `include/hardpins.h`
2. Uncomment the line:
   ```cpp
   #define CSYNC_HACK
   ```
3. Rebuild the project

## Implementation Details

The hack is implemented in three files:

### 1. hardpins.h
Contains the `CSYNC_HACK` preprocessor define.

### 2. VGA6Bit.h
- `initSyncBits()`: Sets `SBits` to output constant HIGH on vsync pin
- `syncBits()`: Computes XNOR logic for framebuffer pixels

### 3. VGA.cpp
- `allocateLineBuffers()`: Computes XNOR values for static buffers (blanking, sync periods)

## XNOR Truth Table

The csync signal is computed as: `csync = hsync XNOR vsync`

| hsync | vsync | csync (XNOR) |
|-------|-------|--------------|
| 0     | 0     | 1            |
| 0     | 1     | 0            |
| 1     | 0     | 0            |
| 1     | 1     | 1            |

XNOR outputs 1 when both inputs are the same, 0 when different.

## Technical Notes

- The implementation correctly handles both positive and negative sync polarities
- Bit 6 (0x40) controls the hsync pin
- Bit 7 (0x80) controls the vsync pin
- The constant HIGH output ensures `csync XNOR HIGH = csync` for cables with gates
- Framebuffer pixels and static buffers both use the XNOR computation

## Compatibility

With CSYNC_HACK enabled:
- ✓ Works with cables that have XNOR gate
- ✓ Works with cables that directly route hsync to csync
- ✓ Compatible with all video modes (31kHz and 15kHz)
- ✓ Preserves normal operation when disabled

## Testing

To verify the hack is working:
1. Enable CSYNC_HACK
2. Test with a cable without logic gate
3. Test with a cable with XNOR gate
4. Both should display correctly on CRT TV via RGB SCART
