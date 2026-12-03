/*
 *  Stardust — NTS-3 kaoss pad kit unit header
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
    .unit_id = 0x0000001EU,  // Stardust
    .version = 0x00010000U,  // 1.0.0
    .name = "Stardust",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {15, 1000, 15, 160, k_unit_param_type_msec, 0, 0, 0, {"SIZE"}},  // grain length
      {5, 600, 5, 140, k_unit_param_type_hertz, 1, 1, 0, {"DENSITY"}},  // grains per second
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {0, 7, 0, 0, k_unit_param_type_strings, 0, 0, 0, {"MODE"}},
      {0, 40, 0, 12, k_unit_param_type_sec, 1, 1, 0, {"SPRAY"}},  // how far back grains reach
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"SPACE"}},
      {1000, 10000, 1000, 7000, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},
      {0, 1000, 0, 800, k_unit_param_type_percent, 1, 1, 0, {"WIDTH"}},
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_exp, k_genericfx_curve_unipolar, 15, 1000, 160},  // X SIZE
    {k_genericfx_param_assign_y, k_genericfx_curve_exp, k_genericfx_curve_unipolar, 5, 600, 140},  // Y DENSITY
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 7, 0},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 40, 12},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 1000, 10000, 7000},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 800},
  },
};
