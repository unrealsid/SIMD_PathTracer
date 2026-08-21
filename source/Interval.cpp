#include "interval.h"

__m128 size(const Interval& interval)
{
    return _mm_sub_ps(interval.max, interval.min);
}

__m128 surrounds(const Interval& interval, const __m128& x)
{
    const __m128 x_gt = _mm_cmpgt_ps(x, interval.min);
    const __m128 x_lt = _mm_cmplt_ps(x, interval.max);

    return _mm_and_ps(x_lt, x_gt);
}

__m128 contains(const Interval& interval, const __m128& x)
{
    const __m128 x_gte = _mm_cmpge_ps(x, interval.min);
    const __m128 x_lte = _mm_cmple_ps(x, interval.max);

    return _mm_and_ps(x_lte, x_gte);
}

__m128 clamp(const Interval& interval, const __m128& x)
{
    return _mm_min_ps(_mm_max_ps(x, interval.min), interval.max);
}
