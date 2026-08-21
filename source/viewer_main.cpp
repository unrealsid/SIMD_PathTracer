#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <chrono>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <iostream>

#include "vector_path_tracer.h"
#include "frame_view.h"

//Window state
static HWND g_window = nullptr;

inline double render_frame(bool print_image, int image_width, FrameView* out)
{
    return draw_frame(print_image, image_width, out);
}

static std::vector<uint32_t> g_bgra_pixels;
static BITMAPINFO g_bitmap_info = {};

static char g_stats_text[128] = "";
static int g_stats_frames = 0;
static double g_stats_seconds = 0.0;
static double g_stats_render_ms = 0.0;
static LARGE_INTEGER g_qpc_frequency = {};

inline void update_stats(double frame_seconds, double render_ms)
{
    g_stats_frames++;
    g_stats_seconds += frame_seconds;
    g_stats_render_ms += render_ms;

    if (g_stats_seconds >= 0.25)
    {
        double average_seconds = g_stats_seconds / g_stats_frames;
        double average_render_ms = g_stats_render_ms / g_stats_frames;

        sprintf_s(g_stats_text, sizeof(g_stats_text),
                  " %.1f FPS   frame %.2f ms   render %.2f ms ",
                  1.0 / average_seconds, average_seconds * 1000.0, average_render_ms);

        g_stats_frames = 0;
        g_stats_seconds = 0.0;
        g_stats_render_ms = 0.0;
    }
}

//Drawn straight onto the window DC after the blit, so the next frame's blit
//wipes it without any extra clearing
inline void draw_stats(HDC device_context)
{
    if (g_stats_text[0] == '\0')
    {
        return;
    }

    //Opaque so the text stays readable over any part of the image
    SetBkMode(device_context, OPAQUE);
    SetBkColor(device_context, RGB(0, 0, 0));
    SetTextColor(device_context, RGB(255, 255, 0));

    TextOutA(device_context, 4, 4, g_stats_text, static_cast<int>(strlen(g_stats_text)));
}

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param)
{
    switch (message)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    case WM_ERASEBKGND:
        //Every pixel is overwritten each frame, so skip the background wipe to avoid flicker
        return 1;

    case WM_KEYDOWN:
        if (w_param == VK_ESCAPE)
        {
            PostQuitMessage(0);
        }
        break;

    default:
        return DefWindowProcA(window, message, w_param, l_param);
    }

    return 0;
}

inline bool register_window_class(HINSTANCE instance)
{
    WNDCLASSEXA window_class = {};
    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    window_class.lpszClassName = "PathTracingViewer";

    return RegisterClassExA(&window_class) != 0;
}

inline bool create_viewer_window(HINSTANCE instance, int image_width, int image_height)
{
    //Grow the requested size by the border and caption so the client area
    //ends up exactly image_width x image_height and the blit maps 1:1
    RECT window_rect = { 0, 0, image_width, image_height };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&window_rect, style, FALSE);

    g_window = CreateWindowExA(0,
                               "PathTracingViewer",
                               "Path Tracing Viewer",
                               style,
                               CW_USEDEFAULT,
                               CW_USEDEFAULT,
                               window_rect.right - window_rect.left,
                               window_rect.bottom - window_rect.top,
                               nullptr,
                               nullptr,
                               instance,
                               nullptr);

    if (g_window == nullptr)
    {
        return false;
    }

    ShowWindow(g_window, SW_SHOW);
    UpdateWindow(g_window);

    return true;
}

inline void init_bitmap_info(int image_width, int image_height)
{
    g_bitmap_info.bmiHeader.biSize = sizeof(g_bitmap_info.bmiHeader);
    g_bitmap_info.bmiHeader.biWidth = image_width;

    //Negative height selects a top-down DIB, which matches the renderer laying
    //row 0 at the top of the image
    g_bitmap_info.bmiHeader.biHeight = -image_height;
    g_bitmap_info.bmiHeader.biPlanes = 1;
    g_bitmap_info.bmiHeader.biBitCount = 32;
    g_bitmap_info.bmiHeader.biCompression = BI_RGB;

    g_bgra_pixels.resize(static_cast<size_t>(image_width) * image_height);
}

//Weave the three colour planes into one packed buffer, skipping the stride padding
inline void convert_frame_to_bgra(const FrameView& view)
{
    for (int row = 0; row < view.image_height; row++)
    {
        int row_start = row * view.strided_image_width;
        int packed_row_start = row * view.image_width;

        for (int col = 0; col < view.image_width; col++)
        {
            int i = row_start + col;

            //A 32bpp BI_RGB DIB reads each pixel as 0x00RRGGBB
            g_bgra_pixels[packed_row_start + col] =
                (static_cast<uint32_t>(view.f.pixel_r[i]) << 16) |
                (static_cast<uint32_t>(view.f.pixel_g[i]) << 8) |
                 static_cast<uint32_t>(view.f.pixel_b[i]);
        }
    }
}

inline void present_frame(const FrameView& view)
{
    convert_frame_to_bgra(view);

    HDC device_context = GetDC(g_window);

    StretchDIBits(device_context,
                  0, 0, view.image_width, view.image_height,
                  0, 0, view.image_width, view.image_height,
                  g_bgra_pixels.data(),
                  &g_bitmap_info,
                  DIB_RGB_COLORS,
                  SRCCOPY);

    draw_stats(device_context);

    ReleaseDC(g_window, device_context);
}

int main(int argc, char* argv[])
{
    int image_width = 400;

    if (argc >= 2)
    {
        image_width = std::atoi(argv[1]);
    }

    HINSTANCE instance = GetModuleHandle(nullptr);

    if (!register_window_class(instance))
    {
        std::cerr << "Error: Could not register the window class.\n";
        return 1;
    }

    //Render one frame up front purely to learn the height draw_frame() derives
    //from its aspect ratio, so the window can be sized to match
    FrameView probe = {};
    render_frame(false, image_width, &probe);

    int client_width = probe.image_width;
    int client_height = probe.image_height;
    free_frame_view(probe);

    if (!create_viewer_window(instance, client_width, client_height))
    {
        std::cerr << "Error: Could not create the viewer window.\n";
        return 1;
    }

    init_bitmap_info(client_width, client_height);

    QueryPerformanceFrequency(&g_qpc_frequency);

    //Main message loop
    MSG message = {};

    while (message.message != WM_QUIT)
    {
        if (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        else
        {
            LARGE_INTEGER frame_start;
            QueryPerformanceCounter(&frame_start);

            FrameView view = {};
            double render_ms = render_frame(false, image_width, &view);

            present_frame(view);

            free_frame_view(view);

            LARGE_INTEGER frame_end;
            QueryPerformanceCounter(&frame_end);

            double frame_seconds = static_cast<double>(frame_end.QuadPart - frame_start.QuadPart)
                                 / static_cast<double>(g_qpc_frequency.QuadPart);

            update_stats(frame_seconds, render_ms);
        }
    }

    return 0;
}
