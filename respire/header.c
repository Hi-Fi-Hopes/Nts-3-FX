/*
 *  Respire — NTS-3 kaoss pad kit unit header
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
    .unit_id = 0x00000015U,  // Respire
    .version = 0x00010000U,  // 1.0.0
    .name = "Respire",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {0, 1000, 0, 600, k_unit_param_type_percent, 1, 1, 0, {"LUNGS"}},  // how much the room follows your playing
      {0, 60, 0, 12, k_unit_param_type_hertz, 2, 1, 0, {"BREATH"}},  // own breathing 0 .. 0.6 Hz; 0 = off
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {10, 400, 10, 80, k_unit_param_type_sec, 1, 1, 0, {"DECAY"}},  // 1 .. 40 s
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"SIZE"}},  // resting size
      {10, 3000, 10, 250, k_unit_param_type_msec, 0, 0, 0, {"INHALE"}},
      {3, 150, 3, 30, k_unit_param_type_sec, 1, 1, 0, {"EXHALE"}},  // 0.3 .. 15 s
      {800, 10000, 800, 5000, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 600},  // X LUNGS
    {k_genericfx_param_assign_y, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 60, 12},  // Y BREATH
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 10, 400, 80},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 10, 3000, 250},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 3, 150, 30},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 800, 10000, 5000},
  },
};
