/*
 *  Lucid — NTS-3 kaoss pad kit unit header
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
    .unit_id = 0x0000001AU,  // Lucid
    .version = 0x00010000U,  // 1.0.0
    .name = "Lucid",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"SIZE"}},
      {2, 600, 2, 25, k_unit_param_type_sec, 1, 1, 0, {"DECAY"}},  // 0.2 .. 60 s (FROZEN: how fast old gives way to new)
      {0, 1000, 0, 400, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {0, 7, 0, 4, k_unit_param_type_strings, 0, 0, 0, {"MODE"}},
      {0, 250, 0, 15, k_unit_param_type_msec, 0, 0, 0, {"PREDELAY"}},
      {1000, 18000, 1000, 8000, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},
      {10, 600, 10, 60, k_unit_param_type_hertz, 0, 0, 0, {"LOWCUT"}},
      {0, 200, 0, 110, k_unit_param_type_percent, 0, 0, 0, {"WIDTH"}},
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // X SIZE
    {k_genericfx_param_assign_y, k_genericfx_curve_exp, k_genericfx_curve_unipolar, 2, 600, 25},  // Y DECAY
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 400},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 7, 4},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 250, 15},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 1000, 18000, 8000},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 10, 600, 60},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 200, 110},
  },
};
