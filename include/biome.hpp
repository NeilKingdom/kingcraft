#pragma once

#include "common.hpp"
#include "constants.hpp"
#include "perlin_noise.hpp"

enum class BiomeType
{
    PLAINS,
    DESERT,
    MOUNTAIN,
    OCEAN,
};

struct BiomePerlin
{
    float scale;
    uint8_t octaves;
    unsigned lo;
    unsigned hi;
};

static BiomePerlin plains_biome = {
    .scale = 0.01f,
    .octaves = 3,
    .lo = KC::SEA_LEVEL,
    .hi = KC::SEA_LEVEL + (KC::CHUNK_SIZE * 3)
};

static BiomePerlin mount_biome = {
    .scale = 0.04f,
    .octaves = 4,
    .lo = KC::SEA_LEVEL,
    .hi = KC::SEA_LEVEL + (KC::CHUNK_SIZE * 6)
};

static BiomePerlin ocean_biome = {
    .scale = 0.02f,
    .octaves = 2,
    .lo = 0,
    .hi = KC::SEA_LEVEL
};


float sample_terrain_height(const Vec2_t point);
