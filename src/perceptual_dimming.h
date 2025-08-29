// perceptual_dimming.h
// 
// Perceptual LED dimming using sophisticated LUT-based approach
// Provides visually linear brightness control through optimal analog+PWM combinations

#ifndef PERCEPTUAL_DIMMING_H
#define PERCEPTUAL_DIMMING_H

#include <stdint.h>
#include "perceptual_lut.h"

/**
 * Set LED brightness using perceptually linear control
 * 
 * @param input_level Brightness level (0-63), where 0=off, 63=maximum
 * 
 * This function automatically selects the optimal combination of analog current
 * control and PWM duty cycle to achieve the most perceptually linear brightness
 * response possible with the hardware.
 */
void perceptual_dimming_set_brightness(uint8_t input_level);

/**
 * Get LUT entry for debugging/diagnostics
 * 
 * @param input_level Input brightness level (0-63)
 * @return Pointer to LUT entry containing analog/PWM values
 */
const perceptual_lut_entry_t* perceptual_lut_get_entry(uint8_t input_level);

#endif