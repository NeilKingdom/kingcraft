/**
 * @file block.cpp
 * @author Neil Kingdom
 * @since 16-10-2024
 * @version 1.0
 * @brief A structure which represents a single voxel/block.
 */

#include "block.hpp"

/**
 * @brief Default constructor for Block struct.
 * @since 13-02-2025
 */
Block::Block() :
    type(BlockType::AIR), faces(0)
{}

/**
 * @brief Parameterized constructor for creating a block of type __type__.
 * @param[in] type The type of block being generated
 * @param[in] faces The initial faces that the block ought to render
 */
Block::Block(const BlockType type, const uint8_t faces) :
    type(type), faces(faces)
{}

/**
 * @brief Return AABB hitbox for the current block.
 * @since 26-12-2026
 * @returns An AABB struct representing hitbox for the current block
 */
AABB Block::get_hitbox() const
{
    return {
        .min = {
            .x = this->bottom_face[0].pos.x,
            .y = this->bottom_face[0].pos.y,
            .z = this->bottom_face[0].pos.z
        },
        .max = {
            .x = this->back_face[0].pos.x,
            .y = this->back_face[0].pos.y,
            .z = this->back_face[0].pos.z,
        }
    };
}
