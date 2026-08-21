#include "frame_view.h"
#include <vector>

void free_frame_view(FrameView& view)
{
    _aligned_free(view.f.pixel_r);
    _aligned_free(view.f.pixel_g);
    _aligned_free(view.f.pixel_b);

    view.f.pixel_r = nullptr;
    view.f.pixel_g = nullptr;
    view.f.pixel_b = nullptr;
}
