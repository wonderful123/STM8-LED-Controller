#ifndef GAMMA_H
#define GAMMA_H

#include <stdint.h>

#include "gamma_table.h"  // <-- Use your generated table directly

static inline uint16_t gamma_map_lerp(uint16_t linear) {
  uint32_t scaled;
  const uint32_t gts_m1 = GAMMA_TABLE_SIZE - 1;  // Gamma Table Size Minus 1

  // Calculate: scaled = floor( ( (double)linear * gts_m1 * 65536.0 ) /
  // 65535.0 + 0.5 ) This is equivalent to: ( ((uint64_t)linear * gts_m1 <<
  // 16) + (65535U/2U) ) / 65535U Decomposed into 32-bit operations: Let P =
  // (uint32_t)linear * gts_m1. Target: ( (P << 16) + (65535U/2U) ) / 65535U
  //      P = q_scale * 65535U + r_scale
  // Result = q_scale << 16   +   ( (r_scale << 16) + (65535U/2U) ) / 65535U

  uint32_t product32 =
      (uint32_t)linear * gts_m1;  // Max (2^16-1)*(2^16-1) fits uint32_t

  uint32_t q_scale =
      product32 /
      65535U;  // Integer part of (P / 65535.0)
               // Max q_scale is gts_m1 (fits uint16_t if gts_m1 does)
  uint32_t r_scale = product32 % 65535U;  // Remainder part

  // Calculate fractional part of scaled value, with rounding
  // (r_scale << 16) fits uint32_t because r_scale < 65535 (i.e. < 2^16)
  uint32_t scaled_frac_part = ((r_scale << 16) + (65535U / 2U)) / 65535U;

  scaled = (q_scale << 16) + scaled_frac_part;  // q_scale << 16 fits uint32_t

  uint16_t idx = (uint16_t)(scaled >> 16);         // Integer index
  uint16_t frac16 = (uint16_t)(scaled & 0xFFFFU);  // Fractional part (0-65535)

  // If idx is at or beyond the last element, return the last element's value.
  // This handles linear == 65535U (idx = gts_m1, frac16 = 0)
  // and any rounding that might push idx to gts_m1.
  if (idx >= gts_m1) {
    return gamma_table[gts_m1];
  }

  // At this point, idx < gts_m1, so idx+1 is a valid index.
  uint16_t y0 = gamma_table[idx];

  // If no fractional part, or if target index is already at the end (covered by
  // idx >= gts_m1)
  if (frac16 == 0) {
    return y0;
  }

  uint16_t y1 = gamma_table[idx + 1];

  // Optimization: if y0 and y1 are the same, no interpolation needed.
  if (y0 == y1) {
    return y0;
  }

  // Linear interpolation: result = y0 + (y1 - y0) * frac
  // frac is frac16 / 65536.0. We want round( (diff * frac16) / 65536.0 )
  // This is (diff * frac16 + 32768) >> 16 using integer arithmetic.
  int32_t diff = (int32_t)y1 - (int32_t)y0;  // diff is in [-65535, 65535]
  int32_t interpolated_adjustment;

  if (diff > 0) {
    // Product (uint32_t)diff * frac16 fits in uint32_t: (2^16-1)*(2^16-1) max.
    uint32_t product = (uint32_t)diff * frac16;
    interpolated_adjustment = (int32_t)((product + 32768U) >> 16);
  } else {  // diff < 0 (diff == 0 handled by y0 == y1 or frac16 == 0)
    // -diff is positive and fits uint32_t.
    uint32_t product = (uint32_t)(-diff) * frac16;
    interpolated_adjustment = -(int32_t)((product + 32768U) >> 16);
  }

  int32_t result_s = (int32_t)y0 + interpolated_adjustment;

  // Clamp the result to uint16_t range.
  // This is mostly for robustness; with correct interpolation, it should stay
  // within bounds.
  if (result_s < 0) {
    result_s = 0;
  } else if (result_s > 0xFFFF) {
    result_s = 0xFFFF;
  }

  return (uint16_t)result_s;
}

#endif
