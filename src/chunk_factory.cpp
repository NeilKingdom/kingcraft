/**
 * @file chunk_factory.cpp
 * @author Neil Kingdom
 * @since 16-10-2024
 * @version 1.0
 * @brief A factory class which constructs Chunk objects.
 */

#include "chunk_factory.hpp"

ChunkFactory &ChunkFactory::get_instance()
{
    static ChunkFactory chunk_factory;
    return chunk_factory;
}

/**
 * @brief Creates a Chunk object given a set of input parameters.
 * @since 24-10-2024
 * TODO: params
 * @param[in] chunk_location A vec3 which determines the offset of the chunk relative to the world origin
 * @returns The constructed Chunk object
 */
std::shared_ptr<Chunk> ChunkFactory::make_chunk(const Vec3_t chunk_location) const
{
    BlockFactory &block_factory = BlockFactory::get_instance();
    auto chunk = std::make_shared<Chunk>(chunk_location);

    struct
    {
        BlockType type = BlockType::AIR;
        uint8_t faces = 0;
    } block_data;

    // Calculate block heights
    for (ssize_t y = -1; y < KC::CHUNK_SIZE + 1; ++y)
    {
        for (ssize_t x = -1; x < KC::CHUNK_SIZE + 1; ++x)
        {
            chunk->block_heights[y + 1][x + 1] = sample_terrain_height(
                Vec2_t{ .v = {
                    (chunk_location.x * KC::CHUNK_SIZE) + x,
                    (chunk_location.y * KC::CHUNK_SIZE) + y
                }}
            );
        }
    }

    // Determine block types and visible faces
    for (ssize_t z = 0, _z = (chunk_location.z * KC::CHUNK_SIZE); z < KC::CHUNK_SIZE; ++z, ++_z)
    {
        for (ssize_t y = 0, _y = 1; y < KC::CHUNK_SIZE; ++y, ++_y)
        {
            for (ssize_t x = 0, _x = 1; x < KC::CHUNK_SIZE; ++x, ++_x)
            {
                ssize_t highest = chunk->block_heights[_y][_x];

                // Air blocks can be skipped
                if (_z > highest)
                {
                    continue;
                }

                // Determine block types
                if (_z == highest)
                {
                    block_data.type = BlockType::GRASS;
                }
                else if (_z > highest - 10)
                {
                    block_data.type = BlockType::DIRT;
                }
                else
                {
                    block_data.type = BlockType::STONE;
                }
                block_data.faces = 0;

                // Bottom
                if (_z == 0)
                {
                    block_data.faces |= BOTTOM;
                }
                // Top
                if (_z == chunk->block_heights[_y][_x])
                {
                    block_data.faces |= TOP;
                }
                // Front
                if (_z > chunk->block_heights[_y][_x - 1])
                {
                    block_data.faces |= FRONT;
                }
                // Back
                if (_z > chunk->block_heights[_y][_x + 1])
                {
                    block_data.faces |= BACK;
                }
                // Left
                if (_z > chunk->block_heights[_y - 1][_x])
                {
                    block_data.faces |= LEFT;
                }
                // Right
                if (_z > chunk->block_heights[_y + 1][_x])
                {
                    block_data.faces |= RIGHT;
                }

                Vec3_t world_location = { .v = {
                     (chunk_location.x * KC::CHUNK_SIZE) + x,
                     (chunk_location.y * KC::CHUNK_SIZE) + y,
                     (chunk_location.z * KC::CHUNK_SIZE) + z
                }};

                // Construct block
                chunk->blocks[z][y][x] = block_factory.make_block(
                    block_data.type,
                    block_data.faces,
                    world_location
                );
            }
        }
    }

    return chunk;
}
