#include "SortingAlgorithms.h"

#include <array>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#ifdef _MANAGED
#pragma managed(push, off)
#endif

namespace
{
    using sorting::Metrics;
    using sorting::PivotPosition;

    void insertionSort(int* values, int count, Metrics& metrics)
    {
        for (int position = 1; position < count; ++position)
        {
            ++metrics.iterations;
            const int key = values[position];
            int target = position;

            while (target > 0)
            {
                ++metrics.iterations;
                ++metrics.comparisons;
                if (values[target - 1] <= key)
                    break;

                values[target] = values[target - 1];
                --target;
            }
            values[target] = key;
        }
    }

    // Межі частини масиву задають проміжок [first, last).
    void mergeSortRange(int* values, int* buffer, int first, int last, Metrics& metrics)
    {
        if (last - first < 2)
            return;

        const int middle = first + (last - first) / 2;
        mergeSortRange(values, buffer, first, middle, metrics);
        mergeSortRange(values, buffer, middle, last, metrics);

        int left = first;
        int right = middle;
        int output = first;
        while (left < middle && right < last)
        {
            ++metrics.iterations;
            ++metrics.comparisons;
            if (values[left] <= values[right])
                buffer[output++] = values[left++];
            else
                buffer[output++] = values[right++];
        }

        while (left < middle)
        {
            ++metrics.iterations;
            buffer[output++] = values[left++];
        }
        while (right < last)
        {
            ++metrics.iterations;
            buffer[output++] = values[right++];
        }

        for (int i = first; i < last; ++i)
        {
            ++metrics.iterations;
            values[i] = buffer[i];
        }
    }

    int choosePivotIndex(int first, int last, PivotPosition position)
    {
        switch (position)
        {
        case PivotPosition::First:  return first;
        case PivotPosition::Middle: return first + (last - first) / 2;
        case PivotPosition::Last:   return last - 1;
        }
        throw std::invalid_argument("Unknown pivot position");
    }

    void quickSortRange(int* values, int first, int last, PivotPosition position, Metrics& metrics)
    {
        while (last - first > 1)
        {
            ++metrics.iterations;
            const int pivotIndex = choosePivotIndex(first, last, position);
            const int pivot = values[pivotIndex];
            std::swap(values[first], values[pivotIndex]);

            // Елементи в [lessEnd, current) дорівнюють опорному.
            int lessEnd = first;
            int current = first + 1;
            int greaterBegin = last;
            while (current < greaterBegin)
            {
                ++metrics.iterations;
                ++metrics.comparisons;
                if (values[current] < pivot)
                {
                    std::swap(values[lessEnd], values[current]);
                    ++lessEnd;
                    ++current;
                    continue;
                }

                ++metrics.comparisons;
                if (values[current] > pivot)
                {
                    --greaterBegin;
                    std::swap(values[current], values[greaterBegin]);
                }
                else
                    ++current;
            }

            // Коротшу частину сортуємо рекурсивно, довшу обробляємо в циклі.
            if (lessEnd - first < last - greaterBegin)
            {
                quickSortRange(values, first, lessEnd, position, metrics);
                first = greaterBegin;
            }
            else
            {
                quickSortRange(values, greaterBegin, last, position, metrics);
                last = lessEnd;
            }
        }
    }

    void siftDown(int* values, int root, int heapSize, Metrics& metrics)
    {
        while (root < heapSize / 2)
        {
            ++metrics.iterations;
            int largerChild = 2 * root + 1;
            const int rightChild = largerChild + 1;
            if (rightChild < heapSize)
            {
                ++metrics.comparisons;
                if (values[largerChild] < values[rightChild])
                    largerChild = rightChild;
            }

            ++metrics.comparisons;
            if (values[root] >= values[largerChild])
                return;

            std::swap(values[root], values[largerChild]);
            root = largerChild;
        }
    }

    void heapSort(int* values, int count, Metrics& metrics)
    {
        // Будуємо максимальну купу від останнього батьківського вузла до кореня.
        for (int root = count / 2 - 1; root >= 0; --root)
        {
            ++metrics.iterations;
            siftDown(values, root, count, metrics);
        }

        // Переносимо максимум у кінець і відновлюємо купу на ділянці [0, end).
        for (int end = count - 1; end > 0; --end)
        {
            ++metrics.iterations;
            std::swap(values[0], values[end]);
            siftDown(values, 0, end, metrics);
        }
    }

    void countingSort(int* values, int count, Metrics& metrics)
    {
        if (count < 2)
            return;

        int minimum = values[0];
        int maximum = values[0];
        for (int i = 1; i < count; ++i)
        {
            ++metrics.iterations;
            metrics.comparisons += 2;
            if (values[i] < minimum)
                minimum = values[i];
            if (values[i] > maximum)
                maximum = values[i];
        }

        const std::int64_t range = static_cast<std::int64_t>(maximum) - minimum + 1;
        if (range == 1)
            return;

        // Виділяємо блок лічильників, коли вперше зустрічаємо число з нього.
        constexpr int blockSize = 1024;
        using FrequencyBlock = std::array<int, blockSize>;
        const auto blockCount = static_cast<std::size_t>((range - 1) / blockSize + 1);
        std::vector<std::unique_ptr<FrequencyBlock>> blocks(blockCount);
        for (int i = 0; i < count; ++i)
        {
            ++metrics.iterations;
            const auto offset = static_cast<std::size_t>(
                static_cast<std::int64_t>(values[i]) - minimum);
            auto& block = blocks[offset / blockSize];
            if (!block)
                block = std::make_unique<FrequencyBlock>();
            ++(*block)[offset % blockSize];
        }

        int output = 0;
        std::int64_t firstValue = minimum;
        for (const auto& block : blocks)
        {
            ++metrics.iterations;
            if (block)
            {
                for (int slot = 0; slot < blockSize; ++slot)
                {
                    ++metrics.iterations;
                    for (int repeats = (*block)[slot]; repeats > 0; --repeats)
                    {
                        ++metrics.iterations;
                        values[output++] = static_cast<int>(firstValue + slot);
                    }
                }
            }
            firstValue += blockSize;
        }
    }
}

sorting::Metrics sorting::sortAndMeasure(int* values, int count, Method method,
    PivotPosition pivotPosition)
{
    if (count < 0 || (count > 0 && values == nullptr))
        throw std::invalid_argument("Invalid input array");

    using Clock = std::chrono::steady_clock;
    Metrics metrics{};
    const auto start = Clock::now();

    switch (method)
    {
    case Method::Insertion:
        insertionSort(values, count, metrics);
        break;
    case Method::Merge:
        if (count > 1)
        {
            std::vector<int> buffer(count);
            mergeSortRange(values, buffer.data(), 0, count, metrics);
        }
        break;
    case Method::Quick:
        quickSortRange(values, 0, count, pivotPosition, metrics);
        break;
    case Method::Heap:
        heapSort(values, count, metrics);
        break;
    case Method::Counting:
        countingSort(values, count, metrics);
        break;
    default:
        throw std::invalid_argument("Unknown sorting method");
    }

    const auto elapsed = Clock::now() - start;
    metrics.milliseconds = std::chrono::duration<double, std::milli>(elapsed).count();
    return metrics;
}

#ifdef _MANAGED
#pragma managed(pop)
#endif
