#include "biome.hpp"

float sample_terrain_height(const Vec2_t point)
{
    PerlinNoise &pn = PerlinNoise::get_instance();

    // TODO: point grabs biome from biome map, then that dictates which biome to select for sampling
    BiomePerlin biome = plains_biome;

    return pn.octave_perlin(
        point.x, point.y, 0.0f,
        biome.scale,
        biome.octaves,
        biome.lo, biome.hi
    );
}
