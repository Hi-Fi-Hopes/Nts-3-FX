/*
 *  Starfield — NTS-3 kaoss pad kit unit header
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
    .unit_id = 0x0000000DU,  // Starfield
    .version = 0x00010000U,  // 1.0.0
    .name = "Starfield",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {40, 1300, 40, 420, k_unit_param_type_msec, 0, 0, 0, {"TIME"}},  // glides like tape
      {0, 1000, 0, 600, k_unit_param_type_percent, 1, 1, 0, {"FEEDBACK"}},  // top = hold forever
      {0, 1000, 0, 450, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {0, 1000, 0, 700, k_unit_param_type_percent, 1, 1, 0, {"DIFFUSE"}},  // blur added each repeat
      {0, 1000, 0, 700, k_unit_param_type_percent, 1, 1, 0, {"SPREAD"}},  // ping-pong + offset
      {600, 10000, 600, 6000, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},
      {0, 1000, 0, 400, k_unit_param_type_percent, 1, 1, 0, {"MOD"}},
      {0, 1000, 0, 0, k_unit_param_type_percent, 1, 1, 0, {"STABILITY"}},  // tape wow, flutter, hiss
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_exp, k_genericfx_curve_unipolar, 40, 1300, 420},  // X TIME
    {k_genericfx_param_assign_y, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 600},  // Y FEEDBACK
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 450},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 700},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 700},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 600, 10000, 6000},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 400},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 0},
  },
};
