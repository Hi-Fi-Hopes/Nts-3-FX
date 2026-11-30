/*
 *  Stasis — NTS-3 kaoss pad kit unit header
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
    .unit_id = 0x00000011U,  // Stasis
    .version = 0x00010000U,  // 1.0.0
    .name = "Stasis",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {0, 1000, 0, 400, k_unit_param_type_percent, 1, 1, 0, {"BLUR"}},  // clean hold -> blurred cloud
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"HOLD"}},  // 2 .. 60 s; top = infinite
      {0, 1000, 0, 550, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {0, 1000, 0, 800, k_unit_param_type_percent, 1, 1, 0, {"ADD"}},  // input level into the hold
      {0, 1000, 0, 300, k_unit_param_type_percent, 1, 1, 0, {"FADE"}},  // how much new playing wears old layers away
      {1000, 10000, 1000, 6000, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},
      {0, 1, 0, 0, k_unit_param_type_strings, 0, 0, 0, {"WRITE"}},
      {0, 1000, 0, 0, k_unit_param_type_percent, 1, 1, 0, {"STABILITY"}},  // tape wow, flutter, hiss
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 400},  // X BLUR
    {k_genericfx_param_assign_y, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // Y HOLD
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 550},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 800},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 300},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 1000, 10000, 6000},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1, 0},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 0},
  },
};
