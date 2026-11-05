#include "perlin_noise.hpp"

static void output_noise_to_ppm()
{
    const size_t width = 500;
    const size_t height = 500;
    const float scale = 0.03f;
    const uint8_t octaves = 4;
    const unsigned lo = 0;
    const unsigned hi = 6;

    uint8_t r, g, b;
    uint8_t alpha;
    std::ofstream os("noise.ppm");
    PerlinNoise &pn = PerlinNoise::get_instance();

    os << "P6\n";
    os << width << " " << height << "\n";
    os << "255\n";

    for (size_t y = 0; y < height; ++y)
    {
        for (size_t x = 0; x < width; ++x)
        {
            // Uncomment for normal perlin noise:
            //float noise = pn.perlin(x * scale, y * scale, 0.0f);
            //alpha = 2.5f * (noise + 1);

            // Uncomment for octave perlin noise:
            int biome_idx = pn.octave_perlin(x, y, 0.0f, scale, octaves, lo, hi);
            switch (biome_idx)
            {
                case 0:
                    r = 255;
                    g = 0;
                    b = 0;
                    break;
                case 1:
                    r = 0;
                    g = 255;
                    b = 0;
                    break;
                case 2:
                    r = 0;
                    g = 0;
                    b = 255;
                    break;
                case 3:
                    r = 255;
                    g = 0;
                    b = 255;
                    break;
                case 4:
                    r = 255;
                    g = 255;
                    b = 0;
                    break;
                case 5:
                    r = 0;
                    g = 255;
                    b = 255;
                    break;
            }

            os << r << g << b;
        }
    }

    os.close();
}

int main()
{
    srandom(12345L);
    output_noise_to_ppm();
}
