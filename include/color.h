#ifndef PATHTRACING_COLOR_H
#define PATHTRACING_COLOR_H

#include <cstdint>
#include <immintrin.h>

//Constants
extern __m128 STEP_VECTOR_R;
extern __m128 STEP_VECTOR_G;
extern __m128 STEP_VECTOR_B;

extern __m128 SCALE_255;

extern int ALIGNMENT;

//Framebuffer Arrays
struct framebuffer
{
    uint8_t* pixel_r = nullptr;
    uint8_t* pixel_g = nullptr;
    uint8_t* pixel_b = nullptr;
};

//Color
struct color4x4
{
    __m128 r, g, b;
};

void write_color_to_memory(framebuffer& f, int pixel, __m128 r, __m128 g, __m128 b);

void init_framebuffers(framebuffer& f, int num_pixels);

void clear_framebuffer(uint8_t* r, uint8_t* g, uint8_t* b, int width, int height);

void print_framebuffer(const uint8_t* r,
                     const uint8_t* g,
                     const uint8_t* b,
                     int width,
                     int height,
                     int stride);

#endif //PATHTRACING_COLOR_H
