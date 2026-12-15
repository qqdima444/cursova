#pragma once

#include <cstdint>

namespace sorting
{
    enum class Method { Insertion, Merge, Quick, Heap, Counting };
    enum class PivotPosition { First, Middle, Last };

    struct Metrics
    {
        double milliseconds;
        std::uint64_t comparisons;
        // Одне входження в тіло кожного циклу самого алгоритму.
        std::uint64_t iterations;
    };

    Metrics sortAndMeasure(int* values, int count, Method method,
        PivotPosition pivotPosition = PivotPosition::Middle);
}
