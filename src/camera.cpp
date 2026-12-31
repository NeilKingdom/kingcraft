/**
 * @file camera.cpp
 * @author Neil Kingdom
 * @version 1.0
 * @since 02-03-2024
 * @brief Camera class used to create and update the view matrix.
 */

#include "camera.hpp"

/**
 * @brief Default constructor for the Camera class.
 * @since 02-03-2024
 */
Camera::Camera() :
    v_eye(std::make_shared<Vec3_t>(Vec3_t{
        // TODO: Temporary debug height
        .v = { 0.0f, 0.0f, KC::CHUNK_SIZE * 10 }}
    )),
    v_look_dir(KC::v_fwd),
    m_view(std::make_shared<Mat4_t>(qm_m4_ident)),
    camera_yaw(0.0f),
    camera_pitch(0.0f)
{}

/**
 * @brief Calculates the view matrix based on the look direction of the camera.
 * @since 02-03-2024
 */
void Camera::calculate_view_matrix()
{
    // Calculate rotation matrix from yaw & pitch
    Mat4_t m_yaw = qm_m4_yaw(qm_deg_to_rad(this->camera_yaw));
    Mat4_t m_pitch = qm_m4_pitch(qm_deg_to_rad(this->camera_pitch));
    Mat4_t m_cam_rot = qm_m4_mul(m_yaw, m_pitch);

    // Get look direction vector
    Vec4_t v4_look_dir = { .v = { KC::v_fwd.x, KC::v_fwd.y, KC::v_fwd.z, 0.0f }};
    v4_look_dir = qm_m4_v4_mul(m_cam_rot, v4_look_dir);

    this->v_look_dir = qm_v3_norm((Vec3_t){ .v = {
        v4_look_dir.x, v4_look_dir.y, v4_look_dir.z
    }});

    // Must add v_eye to direction vector to get true target
    Vec3_t target = qm_v3_add(*this->v_eye, this->v_look_dir);
    *this->m_view = qm_m4_lookat(*this->v_eye, target, KC::v_up);
}

/**
 * @brief Update the Camera's rotation matrix given the position of the mouse/pointer on screen.
 * @since 02-03-2024
 * @param[in] win A reference to the application's window
 * @param[in] pointer_pos The current (x, y) position of the mouse pointer relative to the parent window
 */
void Camera::update_rotation_from_pointer(const KCWindow &win)
{
    // Cursor position
    float ptr_x = win.xev.xmotion.x;
    float ptr_y = win.xev.xmotion.y;

    // Screen width/height
    float screen_w = win.xwa.width;
    float screen_h = win.xwa.height;

    // Screen center
    float center_x = screen_w / 2.0f;
    float center_y = screen_h / 2.0f;

    // Normalized mouse pointer position deltas
    float norm_dx = (center_x - ptr_x) / screen_w;
    float norm_dy = (center_y - ptr_y) / screen_h;

    // Convert from pixel space to degrees
    this->camera_yaw   += norm_dx * 180.0f * KC::CAMERA_SENSITIVITY;
    this->camera_pitch -= norm_dy * 180.0f * KC::CAMERA_SENSITIVITY;
    this->camera_pitch  = std::clamp(camera_pitch, -89.0f, 89.0f);

    // Warp cursor back to center of screen
    XWarpPointer(win.dpy, None, win.win, 0, 0, 0, 0, (int)center_x, (int)center_y);
}

/**
 * @brief Determines if a chunk lies within "render distance" radius from the camera.
 * @since 24-12-2026
 * @param chunk_location Location of the chunk being considered
 * @returns True if the chunk is within the radius, otherwise returns false
 */
bool Camera::is_chunk_in_visible_radius(const Vec3_t chunk_location) const
{
    Settings &settings = Settings::get_instance();

    float a = chunk_location.x - std::floorf(this->v_eye->x / KC::CHUNK_SIZE);
    float b = chunk_location.y - std::floorf(this->v_eye->y / KC::CHUNK_SIZE);
    float c = std::sqrtf((a * a) + (b * b));

    return c < settings.render_distance;
}

std::optional<Block> Camera::cast_ray(const float len) const
{
    ChunkManager &chunk_mgr = ChunkManager::get_instance();

    // Next position to check
    Vec3_t next = {
        .x = std::floorf(this->v_eye->x),
        .y = std::floorf(this->v_eye->y),
        .z = std::floorf(this->v_eye->z)
    };

    // Determines which direction to travel each step based on v_eye relative to v_look_dir
    Vec3_t step_dir = {
        .x = (float)(this->v_look_dir.x > 0.0f) - (float)(this->v_look_dir.x < 0.0f),
        .y = (float)(this->v_look_dir.y > 0.0f) - (float)(this->v_look_dir.y < 0.0f),
        .z = (float)(this->v_look_dir.z > 0.0f) - (float)(this->v_look_dir.z < 0.0f)
    };

    // Calculated magnitudes for each axis after stepping one unit in each direction
    Vec3_t step_magnitudes = {
        .x = 1.0f / std::fabsf(v_look_dir.x),
        .y = 1.0f / std::fabsf(v_look_dir.y),
        .z = 1.0f / std::fabsf(v_look_dir.z)
    };

    // For current step, stores distances per axis
    Vec3_t step = { .v = { 0.0f }};
    if (step_dir.x > 0.0f)
    {
        step.x = (next.x + 1.0f - v_eye->x) * step_magnitudes.x;
    }
    else
    {
        step.x = (v_eye->x - next.x) * step_magnitudes.x;
    }

    if (step_dir.y > 0.0f)
    {
        step.y = (next.y + 1.0f - v_eye->y) * step_magnitudes.y;
    }
    else
    {
        step.y = (v_eye->y - next.y) * step_magnitudes.y;
    }

    if (step_dir.z > 0.0f)
    {
        step.z = (next.z + 1.0f - v_eye->z) * step_magnitudes.z;
    }
    else
    {
        step.z = (v_eye->z - next.z) * step_magnitudes.z;
    }

    float distance = 0.0f;
    while (distance <= len)
    {
        Vec3_t chunk_location = {
            .x = std::floorf(next.x / KC::CHUNK_SIZE),
            .y = std::floorf(next.y / KC::CHUNK_SIZE),
            .z = std::floorf(next.z / KC::CHUNK_SIZE)
        };
        Vec3_t world_location = {
            .x = next.x - chunk_location.x * KC::CHUNK_SIZE,
            .y = next.y - chunk_location.y * KC::CHUNK_SIZE,
            .z = next.z - chunk_location.z * KC::CHUNK_SIZE
        };

        // Check for collision
        auto needle = chunk_mgr.GCL.find(chunk_location);
        if (needle != nullptr)
        {
            Block &block = needle->blocks[(int)world_location.z][(int)world_location.y][(int)world_location.x];
            if (block.type != BlockType::AIR)
            {
                chunk_mgr.remove_block(needle, world_location);
                needle->update_mesh();
                return block;
            }
        }

        // Advance to nearest block boundary according to which axis' distance was shortest
        if (step.x <= step.y && step.x <= step.z)
        {
            distance = step.x;
            step.x += step_magnitudes.x;
            next.x += step_dir.x;
        }
        else if (step.y <= step.z)
        {
            distance = step.y;
            step.y += step_magnitudes.y;
            next.y += step_dir.y;
        }
        else
        {
            distance = step.z;
            step.z += step_magnitudes.z;
            next.z += step_dir.z;
        }
    }

    return std::nullopt;
}
