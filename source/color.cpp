#include "color.h"

#include <algorithm>
#include <iostream>
#include <malloc.h>

#include "interval.h"

__m128 STEP_VECTOR_R = _mm_set1_ps(4.0f);
__m128 STEP_VECTOR_G = _mm_set1_ps(1.0f);
__m128 STEP_VECTOR_B = _mm_set1_ps(1.0f);

__m128 SCALE_255 = _mm_set1_ps(255.999f);

static const Interval intensity(0.000, 0.999);

int ALIGNMENT = 64;

void write_color_to_memory(framebuffer& f, int pixel, __m128 r, __m128 g, __m128 b)
{
    //Multiply [0-1] with 255
    __m128 scaled_r = _mm_mul_ps(clamp(intensity, r), SCALE_255);
    __m128 scaled_g = _mm_mul_ps(clamp(intensity, g), SCALE_255);
    __m128 scaled_b = _mm_mul_ps(clamp(intensity, b), SCALE_255);

    //Color now in [0-255] range
    __m128i ir = _mm_cvttps_epi32(scaled_r);
    __m128i ig = _mm_cvttps_epi32(scaled_g);
    __m128i ib = _mm_cvttps_epi32(scaled_b);

    //Now, unsaturate data to extract 1 byte -> 32 -> 16 -> 8 bits
    __m128i rg16 = _mm_packus_epi32(ir, ig);
    __m128i b16 = _mm_packus_epi32(ib, ib);

    //Packing 4 rgb values in one register
    __m128i rg8 = _mm_packus_epi16(rg16, b16);

    _mm_storeu_si32(&f.pixel_r[pixel], rg8);
    _mm_storeu_si32(&f.pixel_g[pixel], _mm_srli_si128(rg8, 4)); //shift right logical immediate 4 bytes --> Move to lane 0
    _mm_storeu_si32(&f.pixel_b[pixel], _mm_srli_si128(rg8, 8)); //shift right logical immediate 8 bytes --> Move to lane 0
}

void init_framebuffers(framebuffer& f, int num_pixels)
{
    //64 byte alignment for cache line alignment
    f.pixel_r = static_cast<uint8_t*>(_aligned_malloc(num_pixels, 64));
    f.pixel_g = static_cast<uint8_t*>(_aligned_malloc(num_pixels, 64));
    f.pixel_b = static_cast<uint8_t*>(_aligned_malloc(num_pixels, 64));
}

void clear_framebuffer(uint8_t* r, uint8_t* g, uint8_t* b, int width, int height)
{
    int size = width * height;

    std::fill_n(r, size, 0);
    std::fill_n(g, size, 0);
    std::fill_n(b, size, 0);
}

void print_framebuffer(const uint8_t* r,
                     const uint8_t* g,
                     const uint8_t* b,
                     int width,
                     int height,
                     int stride)
{
    // Output standard PPM header
    std::cout << "P3\n" << width << " " << height << "\n255\n";

    for (int row = 0; row < height; row++)
    {
        int row_start = row * stride;

        for (int col = 0; col < width; col++)
        {
            int i = row_start + col;
            std::cout << static_cast<int>(r[i]) << " "
                      << static_cast<int>(g[i]) << " "
                      << static_cast<int>(b[i]) << '\n';
        }
    }
}
