#pragma once
#include <vector>
#include <functional>
#include <thread>
#include <algorithm>

template <typename T>
void ApplyFunction(std::vector<T>& data, const std::function<void(T&)>& transform, const int threadCount = 1) {
    if (data.empty() || threadCount <= 0) return;

    size_t actualThreads = std::min(static_cast<size_t>(threadCount), data.size());
    size_t chunkSize = data.size() / actualThreads;
    size_t remainder = data.size() % actualThreads;

    std::vector<std::thread> threads;
    threads.reserve(actualThreads);

    size_t startIdx = 0;
    for (size_t i = 0; i < actualThreads; ++i) {
        size_t currentChunkSize = chunkSize + (i < remainder ? 1 : 0);
        size_t endIdx = startIdx + currentChunkSize;

        threads.emplace_back([&data, &transform, startIdx, endIdx]() {
            for (size_t j = startIdx; j < endIdx; ++j) {
                transform(data[j]);
            }
        });

        startIdx = endIdx;
    }

    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }
}