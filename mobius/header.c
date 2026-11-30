/*
 *  Mobius — NTS-3 kaoss pad kit unit header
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
    .unit_id = 0x00000014U,  // Mobius
    .version = 0x00010000U,  // 1.0.0
    .name = "Mobius",
    .num_params = 8,

    .params = {
      // min, max, center (= min for unipolar, per Korg), default, type, frac, frac mode, reserved, name
      {0, 240, 0, 190, k_unit_param_type_strings, 0, 0, 0, {"SPIRAL"}},  // -12 .. +12 semitones per trip
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"REGEN"}},  // trips round; top = forever
      {0, 1000, 0, 500, k_unit_param_type_percent, 1, 1, 0, {"MIX"}},
      {5, 200, 5, 40, k_unit_param_type_sec, 1, 1, 0, {"DECAY"}},  // 0.5 .. 20 s room
      {0, 1000, 0, 600, k_unit_param_type_percent, 1, 1, 0, {"SIZE"}},
      {1500, 10000, 1500, 7000, k_unit_param_type_hertz, 0, 0, 0, {"TONE"}},  // where the climb fades out
      {0, 1000, 0, 400, k_unit_param_type_percent, 1, 1, 0, {"MOD"}},
      {0, 1000, 0, 0, k_unit_param_type_percent, 1, 1, 0, {"STABILITY"}},  // tape wow, flutter, hiss
    },
  },
  .default_mappings = {
    // assign, curve, polarity, min, max, value
    {k_genericfx_param_assign_x, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 240, 190},  // X SPIRAL
    {k_genericfx_param_assign_y, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // Y REGEN
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 500},  // DEPTH MIX
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 5, 200, 40},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 600},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 1500, 10000, 7000},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 400},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1000, 0},
  },
};
