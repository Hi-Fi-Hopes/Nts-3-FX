/*
 *  Hush — NTS-3 kaoss pad kit unit header
 *  Hi-Fi Hopes
 *
 *  Based on the KORG logue SDK genericfx template (BSD 3-Clause, (c) 2023 KORG INC.).
 */

#include "unit_genericfx.h"

const __unit_header genericfx_unit_header_t unit_header = {
  .common = {
    .header_size = sizeof(genericfx_unit_header_t),
    .target = UNIT_TARGET_PLATFORM | k_unit_module_genericfx,
    .api = UNIT_API_VERSION,
    .dev_id = 0x48464850U,   // 'HFHP' — Hi-Fi Hopes
    .unit_id = 0x00000010U,  // Hush
    .version = 0x00010000U,  // 1.0.0
    .name = "Hush",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {0, 1000, 0, 800, k_unit_param_type_percent, 1, 1, 0, {"DUCK"}},  // how far the tail drops while playing (to -36 dB)
      {1, 100, 1, 20, k_unit_param_type_sec, 1, 1, 0, {"SWELL"}},  // 0.1 .. 10 s bloom
      {0, 1000, 0, 600, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {10, 600, 10, 100, k_unit_param_type_sec, 1, 1, 0, {"DECAY"}},  // 1 .. 60 s
      {0, 1000, 0, 650, k_unit_param_type_percent, 1, 1, 0, {"SIZE"}},
      {800, 10000, 800, 5500, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"SENS"}},  // how quiet still counts as playing
      {0, 1000, 0, 0, k_unit_param_type_percent, 1, 1, 0, {"STABILITY"}},  // tape wow, flutter, hiss
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 800},  // X DUCK
    {k_genericfx_param_assign_y, k_genericfx_curve_exp, k_genericfx_curve_unipolar, 1, 100, 20},  // Y SWELL
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 600},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 10, 600, 100},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 650},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 800, 10000, 5500},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 0},
  },
};
