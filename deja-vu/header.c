/*
 *  Deja Vu — NTS-3 kaoss pad kit unit header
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
    .unit_id = 0x00000018U,  // Deja Vu
    .version = 0x00010000U,  // 1.0.0
    .name = "Deja Vu",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {2, 200, 2, 40, k_unit_param_type_hertz, 2, 1, 0, {"RECALL"}},  // memories per second
      {25, 70, 25, 60, k_unit_param_type_sec, 1, 1, 0, {"AGE"}},  // how far back: 2 s .. AGE
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {10, 400, 10, 120, k_unit_param_type_sec, 1, 1, 0, {"DECAY"}},  // 1 .. 40 s
      {0, 1000, 0, 300, k_unit_param_type_percent, 1, 1, 0, {"PITCH"}},  // chance a memory comes back transposed
      {0, 1000, 0, 250, k_unit_param_type_percent, 1, 1, 0, {"REVERSE"}},  // chance it comes back backwards
      {1000, 10000, 1000, 5500, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},
      {0, 1000, 0, 0, k_unit_param_type_percent, 1, 1, 0, {"STABILITY"}},  // tape wow, flutter, hiss
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_exp, k_genericfx_curve_unipolar, 2, 200, 40},  // X RECALL
    {k_genericfx_param_assign_y, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 25, 70, 60},  // Y AGE
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 10, 400, 120},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 300},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 250},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 1000, 10000, 5500},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 0},
  },
};
