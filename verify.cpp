#include "SortingAlgorithms.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

int main(int argc, char** argv) {
    using namespace sorting;
    const Method methods[] = {Method::Insertion, Method::Merge, Method::Quick,
        Method::Quick, Method::Quick, Method::Heap, Method::Counting};
    const PivotPosition pivots[] = {PivotPosition::Middle, PivotPosition::Middle,
        PivotPosition::First, PivotPosition::Middle, PivotPosition::Last,
        PivotPosition::Middle, PivotPosition::Middle};
    for (int f = 1; f < argc; ++f) {
        std::ifstream input(argv[f]);
        if (!input) return 1;
        if (input.peek() == 0xEF) input.ignore(3);
        std::vector<int> src{std::istream_iterator<int>(input), std::istream_iterator<int>()};
        if (src.empty()) return 2;
        auto reference = src;
        std::sort(reference.begin(), reference.end());
        for (int m = 0; m < 7; ++m) {
            auto copy = src;
            auto result = sortAndMeasure(copy.data(), static_cast<int>(copy.size()), methods[m], pivots[m]);
            if (copy != reference) return 3;
            std::cout << argv[f] << '\t' << m << '\t' << result.comparisons << '\t' << result.iterations << '\n';
        }
    }
}
