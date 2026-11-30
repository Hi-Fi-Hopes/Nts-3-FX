/*
 *  Tape Cathedral — NTS-3 kaoss pad kit unit header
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
    .unit_id = 0x0000000FU,  // Tape Cathedral
    .version = 0x00010000U,  // 1.0.0
    .name = "Tape Cathedral",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"SPEED"}},  // slow (300 ms) -> fast (60 ms) head spacing
      {0, 1000, 0, 450, k_unit_param_type_percent, 1, 1, 0, {"INTENSITY"}},  // feedback; self-oscillates near the top
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {0, 6, 0, 6, k_unit_param_type_strings, 0, 0, 0, {"HEADS"}},
      {0, 1000, 0, 600, k_unit_param_type_percent, 1, 1, 0, {"REVERB"}},  // echo -> cathedral
      {10, 200, 10, 80, k_unit_param_type_sec, 1, 1, 0, {"DECAY"}},  // 1 .. 20 s
      {1000, 10000, 1000, 4500, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},
      {0, 1000, 0, 200, k_unit_param_type_percent, 1, 1, 0, {"STABILITY"}},  // tape wow, flutter, hiss
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // X SPEED
    {k_genericfx_param_assign_y, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 450},  // Y INTENSITY
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 6, 6},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 600},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 10, 200, 80},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 1000, 10000, 4500},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 200},
  },
};
