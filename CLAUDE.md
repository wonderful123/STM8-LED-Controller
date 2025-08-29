# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an STM8 microcontroller project for an LED controller implementing hybrid dimming (analog current control + PWM). Built with PlatformIO using the Arduino framework for STM8S003F3.

## Build System & Commands

**Platform:** PlatformIO with STM8 platform
**Board:** stm8s003f3
**Framework:** Arduino

### Common Commands
```bash
# Build for development (with UART logs enabled)
pio run -e dev

# Build for release (no UART logs)
pio run -e release

# Upload to device (requires ST-Link v2)
pio run -e dev -t upload

# Generate gamma lookup table (runs automatically before build)
python generate_gamma_lut.py

# Clean build
pio run -t clean
```

### Environments
- `dev`: Development build with UART logging and debugging enabled
- `release`: Production build with minimal size optimization

## Architecture Overview

### Core Control Loop
The system uses a dual-timer architecture:
- **Fast loop** (5ms): ADC reading, brightness calculation, ramp stepping
- **Log loop** (500ms): Diagnostic output (dev builds only)

### Key Components

**ADC & Input Processing:**
- `adc.c/h`: 10-bit ADC driver for brightness input
- `adc_filter.c/h`: Digital filtering with jump detection and smoothing
- Input range: 0-1023 (10-bit ADC)

**Brightness Control:**
- `brightness_ramp.c/h`: Smooth brightness transitions with configurable timing
- `dimming.c/h`: High-level brightness control interface
- `gamma.h` + `gamma_table.h`: Perceptual brightness correction (auto-generated)

**PWM Outputs:**
- `pwm_iadj.c/h`: Current control PWM (TIM1_CH1 on PC6, 60kHz)
- `pwm_led.c/h`: LED dimming PWM (TIM2_CH1 on PC5, 1kHz) 

**Hybrid Dimming Logic:**
- Below 5% input: Use current control (IADJ PWM)
- Above 5% input: Use LED PWM dimming
- Smooth transitions between modes

**System Services:**
- `systick.c/h`: Millisecond timing and interval management
- `power_management.c/h`: Power state callbacks and low-power modes
- `diag.c/h`: UART diagnostics and system monitoring

### Hardware Configuration
All timing, PWM frequencies, and pin assignments defined in `config.h`:
- System clock: 16MHz HSI
- IADJ PWM: 60kHz on PC6 (current control, 0-540mA)
- LED PWM: 1kHz on PC5 (brightness dimming)
- ADC input with voltage divider compensation
- Fault monitoring on PA3, status on PB5

### Memory Layout
- Gamma table stored in flash (256 bytes, uint16_t[128])
- Minimal RAM usage optimized for STM8S003F3 (1KB RAM, 8KB flash)

## Development Workflow

1. Modify source files in `src/`
2. Adjust gamma curve parameters in `generate_gamma_lut.py` if needed
3. Build with `pio run -e dev` (gamma table regenerates automatically)
4. Use UART logs for debugging (115200 baud)
5. Test with both development and release builds before deployment

The codebase follows embedded C conventions with clear module separation and minimal external dependencies beyond the STM8 SPL.