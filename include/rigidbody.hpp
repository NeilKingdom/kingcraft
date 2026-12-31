#pragma once

#include "common.hpp"

// AABB hitbox
struct AABB
{
    Vec3_t min;
    Vec3_t max;
};

static inline bool are_bodies_collided(const AABB &a, const AABB &b)
{
    return (a.min.x < b.max.x && a.max.x > b.min.x) &&
           (a.min.y < b.max.y && a.max.y > b.min.y) &&
           (a.min.z < b.max.z && a.max.z > b.min.z);
}
