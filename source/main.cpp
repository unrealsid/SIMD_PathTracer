#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "vector_path_tracer.h"

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <dimension/resolution> [time]\n";
        return 1;
    }

    int width, height;
    if (std::sscanf(argv[1], "%dx%d", &width, &height) != 2)
    {
        width = height = std::atoi(argv[1]);
    }

    if (width <= 0)
    {
        std::cerr << "Error: width must be positive.\n";
        return 1;
    }

    //Simple warmup loop
    {
        volatile double warmup_accumulator = 0.0;

        for (int k = 0; k < 5000; k++)
        {
            double dummy_ratio = static_cast<double>(k) / 12345.67;
            warmup_accumulator += (dummy_ratio * 255.999);
        }
    }

    //"time" suppresses the image so stdout carries nothing but the render milliseconds. The
    //number is the render loop alone; nothing is written to a file inside it.
    bool print_image = !(argc >= 3 && std::strcmp(argv[2], "time") == 0);

    double time = draw_frame(print_image, width);
    if (!print_image) std::cout << time << "\n";

    return 0;
}
