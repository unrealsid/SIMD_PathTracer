#ifndef PATHTRACING_VECTOR_PATH_TRACER_H
#define PATHTRACING_VECTOR_PATH_TRACER_H

#include "frame_view.h"

//The lane multiplier to use
extern int LANE_WIDTH;

int get_framebuffer_width(int original_width);

//Build the scene and set up the camera for the given width. .
void init(int image_width = 400);

//Compute image_height from width
double draw_frame(bool print_image, int image_width = 400, FrameView* out = nullptr);

//Initial test for simd color checks
//Not used outside of test code
//TODO: Move this later
double vector_color(int image_width, int image_height, bool print_image);

#endif //PATHTRACING_VECTOR_PATH_TRACER_H
