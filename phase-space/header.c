/*
 *  Phase Space — NTS-3 kaoss pad kit unit header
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
    .unit_id = 0x0000001CU,  // Phase Space
    .version = 0x00010000U,  // 1.0.0
    .name = "Phase Space",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {1, 1200, 1, 40, k_unit_param_type_hertz, 2, 1, 0, {"RATE"}},  // 0.01 .. 12 Hz
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"DEPTH"}},
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {0, 8, 0, 0, k_unit_param_type_strings, 0, 0, 0, {"MODE"}},
      {0, 1000, 0, 0, k_unit_param_type_percent, 1, 1, 0, {"FEEDBACK"}},
      {0, 1000, 0, 300, k_unit_param_type_percent, 1, 1, 0, {"DIFFUSE"}},  // dry motion -> moving haze
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"SPREAD"}},  // right side's sweep offset, up to half a cycle
      {1000, 20000, 1000, 12000, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_exp, k_genericfx_curve_unipolar, 1, 1200, 40},  // X RATE
    {k_genericfx_param_assign_y, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // Y DEPTH
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 8, 0},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 0},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 300},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 1000, 20000, 12000},
  },
};
