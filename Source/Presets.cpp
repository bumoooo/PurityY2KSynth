#include "Presets.h"

namespace y2k
{
// Waves: 0 Sine, 1 Tri, 2 Saw, 3 Square, 4 Bell
const std::array<FactoryPreset, kNumFactoryPresets>& getFactoryPresets()
{
    static const std::array<FactoryPreset, kNumFactoryPresets> presets {{
        //  name                 w1 w2 oct  det  mix   mono glide  A      D     S     R     cutoff  res   fEnv  chor  dly   dFb   dMix  rSz   rMix  lvl
        { "Plugg Bell",           4, 0,  1,  5.0f, 0.25f, false, 0.00f, 0.002f, 0.90f, 0.15f, 0.90f,  9000.f, 0.10f, 0.10f, 0.35f, 375.f, 0.45f, 0.30f, 0.55f, 0.30f, 0.80f },
        { "2000s Sine Lead",      0, 1,  0,  7.0f, 0.30f, true,  0.08f, 0.010f, 0.30f, 0.80f, 0.35f,  7000.f, 0.15f, 0.00f, 0.30f, 330.f, 0.35f, 0.22f, 0.40f, 0.22f, 0.80f },
        { "Lush Y2K Pad",         2, 2,  0, 12.0f, 0.50f, false, 0.00f, 0.900f, 1.20f, 0.70f, 1.80f,  2800.f, 0.20f, 0.15f, 0.70f, 500.f, 0.40f, 0.20f, 0.80f, 0.40f, 0.75f },
        { "EPiano Sparkle",       4, 1,  1,  3.0f, 0.20f, false, 0.00f, 0.003f, 1.20f, 0.30f, 0.60f,  6500.f, 0.10f, 0.20f, 0.50f, 280.f, 0.30f, 0.15f, 0.45f, 0.25f, 0.80f },
        { "Swag Brass",           2, 3,  0,  8.0f, 0.35f, false, 0.00f, 0.050f, 0.25f, 0.70f, 0.25f,  1800.f, 0.25f, 0.50f, 0.20f, 250.f, 0.20f, 0.10f, 0.30f, 0.15f, 0.75f },
        { "Dreamy Strings",       2, 2,  0, 15.0f, 0.50f, false, 0.00f, 0.600f, 0.80f, 0.80f, 1.20f,  3500.f, 0.10f, 0.10f, 0.80f, 450.f, 0.35f, 0.18f, 0.70f, 0.35f, 0.75f },
        { "Soft Whistle",         0, 0,  1,  4.0f, 0.15f, true,  0.12f, 0.150f, 0.30f, 0.85f, 0.50f,  5500.f, 0.05f, 0.00f, 0.25f, 400.f, 0.40f, 0.25f, 0.60f, 0.30f, 0.80f },
        { "Cyber Pluck",          2, 3,  0,  6.0f, 0.30f, false, 0.00f, 0.001f, 0.22f, 0.00f, 0.25f,   900.f, 0.45f, 0.85f, 0.30f, 300.f, 0.40f, 0.25f, 0.35f, 0.20f, 0.80f },
        { "Glass Keys",           4, 0,  2,  2.0f, 0.15f, false, 0.00f, 0.002f, 1.50f, 0.10f, 1.40f, 12000.f, 0.05f, 0.00f, 0.40f, 375.f, 0.40f, 0.25f, 0.65f, 0.35f, 0.80f },
        { "Pluggnb Dream",        4, 1,  1,  9.0f, 0.30f, false, 0.00f, 0.002f, 1.00f, 0.25f, 1.40f,  7000.f, 0.12f, 0.15f, 0.55f, 428.f, 0.50f, 0.35f, 0.75f, 0.40f, 0.80f },
        { "Smooth R&B Keys",      1, 0, -1,  0.0f, 0.30f, false, 0.00f, 0.005f, 0.80f, 0.45f, 0.50f,  4200.f, 0.08f, 0.20f, 0.35f, 330.f, 0.25f, 0.12f, 0.40f, 0.20f, 0.85f },
        { "Glide Sub Lead",       2, 0, -1,  0.0f, 0.50f, true,  0.18f, 0.005f, 0.20f, 0.80f, 0.20f,  2200.f, 0.20f, 0.25f, 0.15f, 300.f, 0.25f, 0.12f, 0.25f, 0.10f, 0.80f },
        { "Midnight Pad",         1, 2, -1, 10.0f, 0.40f, false, 0.00f, 1.400f, 1.50f, 0.75f, 2.50f,  1500.f, 0.20f, 0.20f, 0.65f, 600.f, 0.45f, 0.25f, 0.85f, 0.45f, 0.80f },
        { "Crystal Chime",        4, 4,  1,  7.0f, 0.35f, false, 0.00f, 0.001f, 1.30f, 0.00f, 1.60f, 14000.f, 0.00f, 0.00f, 0.50f, 350.f, 0.45f, 0.30f, 0.70f, 0.40f, 0.75f },
        { "Chrome Organ",         0, 3,  1,  0.0f, 0.25f, false, 0.00f, 0.010f, 0.10f, 0.90f, 0.12f,  3500.f, 0.10f, 0.00f, 0.60f, 250.f, 0.20f, 0.08f, 0.35f, 0.20f, 0.80f },
        { "Angel Choir",          1, 0,  1,  6.0f, 0.35f, false, 0.00f, 0.500f, 0.60f, 0.85f, 1.50f,  3000.f, 0.05f, 0.10f, 0.75f, 480.f, 0.40f, 0.20f, 0.80f, 0.45f, 0.80f },
        { "Mall Harp",            1, 4,  1,  4.0f, 0.25f, false, 0.00f, 0.002f, 0.70f, 0.00f, 0.80f,  6000.f, 0.10f, 0.30f, 0.40f, 333.f, 0.40f, 0.25f, 0.55f, 0.30f, 0.80f },
        { "Bubble Pluck",         0, 1,  0,  0.0f, 0.30f, false, 0.00f, 0.001f, 0.14f, 0.00f, 0.18f,  1400.f, 0.35f, 0.70f, 0.20f, 214.f, 0.40f, 0.25f, 0.30f, 0.15f, 0.85f },
        { "Neon Strings",         2, 3,  0, 11.0f, 0.35f, false, 0.00f, 0.350f, 0.60f, 0.80f, 0.90f,  2600.f, 0.30f, 0.30f, 0.65f, 375.f, 0.30f, 0.15f, 0.60f, 0.30f, 0.75f },
        { "Frosty Lead",          3, 2,  1,  5.0f, 0.20f, true,  0.05f, 0.005f, 0.25f, 0.70f, 0.40f,  3800.f, 0.30f, 0.20f, 0.35f, 375.f, 0.45f, 0.28f, 0.55f, 0.28f, 0.75f },
    }};
    return presets;
}
} // namespace y2k
