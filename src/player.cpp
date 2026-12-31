#include "player.hpp"

static bool plyr_can_jump = true;

void Player::resolve_axis(Camera &camera, unsigned char axis)
{
    if (axis < 'x' || axis > 'z')
    {
        return;
    }

    const auto v_pos = this->v_pos.lock();
    if (!v_pos)
    {
        return;
    }

    Vec3_t plyr_chunk_location{ .v = {
        std::floorf(v_pos->x / KC::CHUNK_SIZE),
        std::floorf(v_pos->y / KC::CHUNK_SIZE),
        std::floorf(v_pos->z / KC::CHUNK_SIZE)
    }};

    ChunkManager &chunk_mgr = ChunkManager::get_instance();
    auto chunk = chunk_mgr.GCL.find(plyr_chunk_location);
    if (chunk == nullptr)
    {
        return;
    }

    const Vec3_t chunk_world_location{ .v = {
        chunk->location.x * KC::CHUNK_SIZE,
        chunk->location.y * KC::CHUNK_SIZE,
        chunk->location.z * KC::CHUNK_SIZE
    }};

    AABB player_box = get_hitbox();

    // Find surrounding blocks from chunk that player might be colliding with
    int min_x = (int)std::floorf(player_box.min.x - chunk_world_location.x) - 1;
    int max_x = (int)std::floorf(player_box.max.x - chunk_world_location.x) + 1;

    int min_y = (int)std::floorf(player_box.min.y - chunk_world_location.y) - 1;
    int max_y = (int)std::floorf(player_box.max.y - chunk_world_location.y) + 1;

    int min_z = (int)std::floorf(player_box.min.z - chunk_world_location.z) - 1;
    int max_z = (int)std::floorf(player_box.max.z - chunk_world_location.z) + 1;

    // Check for collisions
    for (int z = min_z; z <= max_z; ++z)
    {
        for (int y = min_y; y <= max_y; ++y)
        {
            for (int x = min_x; x <= max_x; ++x)
            {
                // Get proper coordinates since they might be outside current chunk
                Vec3_t actual_chunk{};
                Vec3_t actual_block{};

                actual_chunk.x = std::floorf(((chunk->location.x * KC::CHUNK_SIZE) + x) / KC::CHUNK_SIZE);
                actual_chunk.y = std::floorf(((chunk->location.y * KC::CHUNK_SIZE) + y) / KC::CHUNK_SIZE);
                actual_chunk.z = std::floorf(((chunk->location.z * KC::CHUNK_SIZE) + z) / KC::CHUNK_SIZE);

                actual_block.x = ((x % KC::CHUNK_SIZE) + KC::CHUNK_SIZE) % KC::CHUNK_SIZE;
                actual_block.y = ((y % KC::CHUNK_SIZE) + KC::CHUNK_SIZE) % KC::CHUNK_SIZE;
                actual_block.z = ((z % KC::CHUNK_SIZE) + KC::CHUNK_SIZE) % KC::CHUNK_SIZE;

                auto chunk = chunk_mgr.GCL.find(actual_chunk);
                if (chunk == nullptr)
                {
                    continue;
                }

                const Block &block = chunk->blocks[actual_block.z][actual_block.y][actual_block.x];
                if (block.type == BlockType::AIR)
                {
                    continue;
                }

                AABB block_box = block.get_hitbox();
                if (!are_bodies_collided(player_box, block_box))
                {
                    continue;
                }

                // Padding pushes player ever so slightly passed point where bounding boxes are touching
                const float padding = 0.0001f;

                // If collided, snap to the appropriate axis
                switch (axis)
                {
                    case 'x':
                    {
                        // Collision with block in front
                        if (this->v_move.x > 0.0f)
                        {
                            camera.v_eye->x -= player_box.max.x - block_box.min.x;
                            camera.v_eye->x -= padding;
                        }
                        // Collision with block behind
                        else if (this->v_move.x < 0.0f)
                        {
                            camera.v_eye->x += block_box.max.x - player_box.min.x;
                            camera.v_eye->x += padding;
                        }
                        this->v_move.x = this->v_vel.x = 0.0f;
                        break;
                    }
                    case 'y':
                    {
                        // Collision with block to the right
                        if (this->v_move.y > 0.0f)
                        {
                            camera.v_eye->y -= player_box.max.y - block_box.min.y;
                            camera.v_eye->y -= padding;
                        }
                        // Collision with block to the left
                        else if (this->v_move.y < 0.0f)
                        {
                            camera.v_eye->y += block_box.max.y - player_box.min.y;
                            camera.v_eye->y += padding;
                        }
                        this->v_move.y = this->v_vel.y = 0.0f;
                        break;
                    }
                    case 'z':
                    {
                        // Collision with ceiling
                        if (this->v_move.z > 0.0f)
                        {
                            camera.v_eye->z -= player_box.max.z - block_box.min.z;
                            camera.v_eye->z -= padding;
                        }
                        // Collision with ground
                        else if (this->v_move.z < 0.0f)
                        {
                            camera.v_eye->z += block_box.max.z - player_box.min.z;
                            camera.v_eye->z += padding;
                            plyr_can_jump = true;
                        }
                        this->v_move.z = this->v_vel.z = 0.0f;
                        break;
                    }
                }

                // Recalculate player bounding box after corrections
                player_box = get_hitbox();
            }
        }
    }
}

Player::Player(Camera &camera) :
    v_vel{},
    v_pos(camera.v_eye),
    move_mode(MovementMode::WALKING)
{}

void Player::update_movement(Camera &camera, const float delta_time)
{
    Vec3_t v_fwd = camera.v_look_dir;
    if (this->move_mode == MovementMode::WALKING)
    {
        v_fwd.z = 0.0f;
    }
    v_fwd = qm_v3_norm(v_fwd);
    Vec3_t v_right = qm_v3_norm(qm_v3_cross(KC::v_up, v_fwd));
    this->v_move = {};

    if (IS_BIT_SET(key_mask, KeyAction::PLYR_FWD))
    {
        this->v_move = qm_v3_add(this->v_move, v_fwd);
    }
    if (IS_BIT_SET(key_mask, KeyAction::PLYR_BACK))
    {
        this->v_move = qm_v3_sub(this->v_move, v_fwd);
    }
    if (IS_BIT_SET(key_mask, KeyAction::PLYR_LEFT))
    {
        this->v_move = qm_v3_add(this->v_move, v_right);
    }
    if (IS_BIT_SET(key_mask, KeyAction::PLYR_RIGHT))
    {
        this->v_move = qm_v3_sub(this->v_move, v_right);
    }
    if (IS_BIT_SET(key_mask, KeyAction::PLYR_UP))
    {
        if (this->move_mode == MovementMode::WALKING)
        {
            if (plyr_can_jump)
            {
                // Set upwards velocity for jump
                this->v_vel.z = 6.0f;
                plyr_can_jump = false;
            }
        }
        else if (this->move_mode == MovementMode::FLYING)
        {
            this->v_move = qm_v3_add(this->v_move, KC::v_up);
        }
    }
    if (IS_BIT_SET(key_mask, KeyAction::PLYR_DOWN))
    {
        if (this->move_mode == MovementMode::FLYING)
        {
            this->v_move = qm_v3_sub(this->v_move, KC::v_up);
        }
    }

    this->v_move = qm_v3_norm(this->v_move);
    float magnitude = qm_v3_len(this->v_move);
    if (magnitude > 0.0f)
    {
        this->v_move = qm_v3_scale(this->v_move, KC::PLAYER_BASE_SPEED * delta_time);
    }

    if (this->move_mode == MovementMode::WALKING)
    {
        // Add velocity to existing displacement
        this->v_move.z = this->v_vel.z * delta_time;
    }

    camera.v_eye->x += this->v_move.x;
    resolve_axis(camera, 'x');
    camera.v_eye->y += this->v_move.y;
    resolve_axis(camera, 'y');
    camera.v_eye->z += this->v_move.z;
    resolve_axis(camera, 'z');
}

void Player::apply_gravity(const float delta_time)
{
    if (this->move_mode != MovementMode::WALKING)
    {
        return;
    }

    const float gravity_accel = -15.0f;
    const float terminal_velocity = -40.0f;

    this->v_vel.z += gravity_accel * delta_time;

    // Clamp downwards velocity
    if (this->v_vel.z < terminal_velocity)
    {
        this->v_vel.z = terminal_velocity;
    }
}

AABB Player::get_hitbox() const
{
    const auto v_pos = this->v_pos.lock();
    if (!v_pos)
    {
        return {};
    }

    // Make bounding box ever so slighly smaller so that we can fit into one block gaps
    constexpr float epsilon = 0.01f;
    return {
        .min = {
            .x = v_pos->x - 0.5f + epsilon,
            .y = v_pos->y - 0.5f + epsilon,
            .z = v_pos->z - 1.5f + epsilon
        },
        .max = {
            .x = v_pos->x + 0.5f - epsilon,
            .y = v_pos->y + 0.5f - epsilon,
            .z = v_pos->z + 0.5f - epsilon
        }
    };
}
