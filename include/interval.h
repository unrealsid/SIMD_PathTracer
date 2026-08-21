//
// Created by Sid on 30/07/2026.
//

#ifndef PATHTRACING_INTERVAL_H
#define PATHTRACING_INTERVAL_H

#include <xmmintrin.h>
#include <intrin.h>

struct Interval
{
    Interval() = default;
    Interval(const float min, const float max) : min(_mm_set_ps1(min)), max(_mm_set_ps1(max)) {}

    __m128 min, max;
};

__m128 size(const Interval& interval);

__m128 contains(const Interval& interval, const __m128& x);

__m128 surrounds(const Interval& interval, const __m128& x);

__m128 clamp(const Interval& interval, const __m128& x);

#endif //PATHTRACING_INTERVAL_H
