#ifndef PATHTRACING_FRAME_VIEW_H
#define PATHTRACING_FRAME_VIEW_H

#include "color.h"

//Everything a caller needs to read a frame back out of draw_frame().
struct FrameView
{
    framebuffer f;
    int image_width = 0;
    int image_height = 0;
    int strided_image_width = 0;
};

//draw_frame() transfers ownership of the framebuffer when it fills a frame_view,
//so the caller is the one that has to release it.
void free_frame_view(FrameView& view);

#endif //PATHTRACING_FRAME_VIEW_H
