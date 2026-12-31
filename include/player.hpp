#pragma once

#include "common.hpp"
#include "constants.hpp"
#include "mesh.hpp"
#include "camera.hpp"
#include "rigidbody.hpp"

enum class MovementMode
{
    WALKING,
    RUNNING,
    FLYING,
    SWIMMING
};

class Player
{
public:
    // Member variables
    Vec3_t v_vel;  // For applying things like gravity or jump velocity
    Vec3_t v_move; // For moving with WASD keys
    std::weak_ptr<Vec3_t> v_pos;
    MovementMode move_mode;

    // Special member functions
    Player(Camera &camera);
    ~Player() = default;
    Player(const Player &player) = delete;
    Player &operator=(const Player &player) = delete;
    Player(Player &&player) = delete;
    Player &operator=(Player &&player) = delete;

    // General
    void update_movement(Camera &camera, const float delta_time);
    void apply_gravity(const float delta_time);
    AABB get_hitbox() const;

private:
    // General
    void resolve_axis(Camera &camera, unsigned char axis);
};
