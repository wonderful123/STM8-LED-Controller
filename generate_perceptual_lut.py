#!/usr/bin/env python3
"""
Perceptual LUT Generator for STM8 LED Controller
================================================

This script generates a comprehensive lookup table for the hybrid dimming system
by profiling all possible analog+PWM combinations and their resulting brightness.

The strategy:
1. Brute-force hardware profiling - calculate brightness for all analog/PWM combinations
2. Sort by brightness for fast binary search
3. Generate perceptually linear input mapping using gamma correction
4. Create optimized LUT for embedded system with minimal memory footprint
"""

import math
import os
import struct

# === Hardware Configuration (from config.h) ===
IADJ_TICKS_FOR_MAX_BRIGHTNESS = 133  # From config.h calculation
IADJ_PWM_PERIOD_TICKS = 266          # 16MHz / 60kHz - 1
LED_PWM_PERIOD_TICKS = 15999         # 16MHz / 1kHz - 1

# LED current/brightness model parameters
IADJ_MIN_CURRENT_MA = 10             # Minimum meaningful current (mA)
IADJ_MAX_CURRENT_MA = 540            # Maximum current from config.h
LED_EFFICIENCY_KNEE_MA = 150         # Current where efficiency starts dropping
LED_MAX_EFFICIENCY = 1.0             # Normalized peak efficiency
LED_MIN_EFFICIENCY = 0.7             # Efficiency at maximum current

# === LUT Configuration ===
PERCEPTUAL_GAMMA = 2.2               # Human vision gamma correction
INPUT_RESOLUTION = 64                # Input steps (6-bit for memory efficiency)
ANALOG_RESOLUTION = 32               # Reduce analog resolution for memory
PWM_RESOLUTION = 32                  # Reduce PWM resolution for memory

# Output file configuration
OUTPUT_HEADER = "src/perceptual_lut.h"
OUTPUT_BINARY = "src/perceptual_lut.bin"

def led_efficiency_model(current_ma):
    """
    Model LED efficiency vs current - decreases at high currents due to droop
    """
    if current_ma <= LED_EFFICIENCY_KNEE_MA:
        return LED_MAX_EFFICIENCY
    
    # Linear efficiency drop from knee to max current
    slope = (LED_MIN_EFFICIENCY - LED_MAX_EFFICIENCY) / (IADJ_MAX_CURRENT_MA - LED_EFFICIENCY_KNEE_MA)
    return LED_MAX_EFFICIENCY + slope * (current_ma - LED_EFFICIENCY_KNEE_MA)

def calculate_brightness(analog_value, pwm_value):
    """
    Calculate the actual linear brightness output for given analog/PWM combination.
    
    Args:
        analog_value: 0-65535 (16-bit analog current control)
        pwm_value: 0-65535 (16-bit PWM duty cycle)
    
    Returns:
        Linear brightness value (0.0 - 1.0)
    """
    # Convert analog value to actual current
    current_factor = analog_value / 65535.0
    current_ma = IADJ_MIN_CURRENT_MA + (IADJ_MAX_CURRENT_MA - IADJ_MIN_CURRENT_MA) * current_factor
    
    # Get LED efficiency at this current
    efficiency = led_efficiency_model(current_ma)
    
    # PWM duty cycle factor
    pwm_factor = pwm_value / 65535.0
    
    # Total brightness = current × efficiency × PWM duty
    # Normalized to max possible output
    max_brightness = IADJ_MAX_CURRENT_MA * LED_MAX_EFFICIENCY * 1.0
    actual_brightness = current_ma * efficiency * pwm_factor
    
    return actual_brightness / max_brightness

def generate_hardware_profile():
    """
    Generate complete hardware brightness profile by testing all combinations.
    Returns sorted list of (brightness, analog_val, pwm_val) tuples.
    """
    print("Generating hardware brightness profile...")
    brightness_map = []
    
    # Iterate through all analog/PWM combinations
    for a in range(ANALOG_RESOLUTION):
        analog_16bit = int((a * 65535) / (ANALOG_RESOLUTION - 1))
        
        for p in range(PWM_RESOLUTION):
            pwm_16bit = int((p * 65535) / (PWM_RESOLUTION - 1))
            
            brightness = calculate_brightness(analog_16bit, pwm_16bit)
            brightness_map.append((brightness, analog_16bit, pwm_16bit))
    
    # Sort by brightness for binary search
    brightness_map.sort(key=lambda x: x[0])
    
    print(f"Generated {len(brightness_map)} brightness combinations")
    print(f"Brightness range: {brightness_map[0][0]:.6f} to {brightness_map[-1][0]:.6f}")
    
    return brightness_map

def binary_search_closest(brightness_map, target_brightness):
    """
    Find the brightness combination closest to target using binary search.
    Returns (brightness, analog_val, pwm_val) tuple.
    """
    left, right = 0, len(brightness_map) - 1
    
    while left < right:
        mid = (left + right) // 2
        if brightness_map[mid][0] < target_brightness:
            left = mid + 1
        else:
            right = mid
    
    # Check if left-1 is closer
    if left > 0:
        if abs(brightness_map[left-1][0] - target_brightness) < abs(brightness_map[left][0] - target_brightness):
            left -= 1
    
    return brightness_map[left]

def generate_perceptual_mapping(brightness_map):
    """
    Generate perceptually linear input mapping using gamma correction.
    """
    print("Generating perceptual mapping...")
    perceptual_lut = []
    
    for i in range(INPUT_RESOLUTION):
        # Normalize input (0.0 to 1.0)
        input_normalized = i / (INPUT_RESOLUTION - 1)
        
        # Apply gamma correction for perceptual linearity
        target_brightness = pow(input_normalized, PERCEPTUAL_GAMMA)
        
        # Find closest achievable brightness
        closest = binary_search_closest(brightness_map, target_brightness)
        
        perceptual_lut.append({
            'input': i,
            'target_brightness': target_brightness,
            'actual_brightness': closest[0],
            'analog_value': closest[1],
            'pwm_value': closest[2],
            'error': abs(target_brightness - closest[0])
        })
    
    return perceptual_lut

def generate_header_file(perceptual_lut, brightness_map):
    """
    Generate optimized C header file for embedded system.
    """
    print(f"Generating header file: {OUTPUT_HEADER}")
    
    with open(OUTPUT_HEADER, 'w') as f:
        f.write("// ============================================================\n")
        f.write("// Auto-generated Perceptual LUT for Hybrid LED Dimming\n")
        f.write("// Do not edit manually. Generated by generate_perceptual_lut.py\n")
        f.write("//\n")
        f.write("// This LUT provides perceptually linear brightness control by\n")
        f.write("// mapping input values to optimal analog+PWM combinations.\n")
        f.write("//\n")
        f.write("// Strategy: Reverse lookup from desired perceptual brightness\n")
        f.write("// to best achievable hardware combination.\n")
        f.write("// ============================================================\n\n")
        
        f.write("#ifndef PERCEPTUAL_LUT_H\n#define PERCEPTUAL_LUT_H\n\n")
        f.write("#include <stdint.h>\n\n")
        
        # Configuration constants
        f.write("// Configuration\n")
        f.write(f"#define PERCEPTUAL_LUT_SIZE {INPUT_RESOLUTION}\n")
        f.write(f"#define PERCEPTUAL_GAMMA {PERCEPTUAL_GAMMA:.1f}f\n")
        f.write(f"#define HARDWARE_COMBINATIONS {len(brightness_map)}\n\n")
        
        # LUT entry structure
        f.write("// LUT entry structure\n")
        f.write("typedef struct {\n")
        f.write("    uint16_t analog_value;   // 16-bit analog current control\n")
        f.write("    uint16_t pwm_value;      // 16-bit PWM duty cycle\n")
        f.write("} perceptual_lut_entry_t;\n\n")
        
        # Function declarations
        f.write("// Function declarations\n")
        f.write("void perceptual_dimming_set_brightness(uint8_t input_level);\n")
        f.write("const perceptual_lut_entry_t* perceptual_lut_get_entry(uint8_t input_level);\n\n")
        
        # LUT data
        f.write("// Perceptual LUT data (stored in flash)\n")
        f.write("static const perceptual_lut_entry_t perceptual_lut[PERCEPTUAL_LUT_SIZE] = {\n")
        
        for i, entry in enumerate(perceptual_lut):
            f.write(f"    {{{entry['analog_value']:5}, {entry['pwm_value']:5}}}, // {i:3}: ")
            f.write(f"target={entry['target_brightness']:.3f}, actual={entry['actual_brightness']:.3f}, ")
            f.write(f"err={entry['error']:.4f}\n")
        
        f.write("};\n\n")
        
        # Statistics
        total_error = sum(entry['error'] for entry in perceptual_lut)
        max_error = max(entry['error'] for entry in perceptual_lut)
        avg_error = total_error / len(perceptual_lut)
        
        f.write(f"// LUT Statistics:\n")
        f.write(f"// Total combinations tested: {len(brightness_map)}\n")
        f.write(f"// Average error: {avg_error:.4f} ({avg_error*100:.2f}%)\n")
        f.write(f"// Maximum error: {max_error:.4f} ({max_error*100:.2f}%)\n")
        f.write(f"// Memory usage: {len(perceptual_lut) * 4} bytes\n\n")
        
        f.write("#endif // PERCEPTUAL_LUT_H\n")

def main():
    print("STM8 LED Controller - Perceptual LUT Generator")
    print("=" * 50)
    
    # Step 1: Generate complete hardware brightness profile
    brightness_map = generate_hardware_profile()
    
    # Step 2: Generate perceptually linear mapping
    perceptual_lut = generate_perceptual_mapping(brightness_map)
    
    # Step 3: Generate output files
    os.makedirs(os.path.dirname(OUTPUT_HEADER), exist_ok=True)
    generate_header_file(perceptual_lut, brightness_map)
    
    print(f"\nPerceptual LUT generation complete!")
    print(f"Output files:")
    print(f"  - Header: {OUTPUT_HEADER}")
    print(f"  - LUT entries: {len(perceptual_lut)}")
    print(f"  - Memory usage: {len(perceptual_lut) * 4} bytes")

if __name__ == "__main__":
    main()