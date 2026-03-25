#include <benchmark/benchmark.h>
#include <vector>
#include <cmath>
#include <numeric>
#include "ApplyFunction.h"

// СИТУАЦИЯ 1: Однопоточная версия лучше 
static void BM_Light_SingleThread(benchmark::State& state) {
    std::vector<int> data(1000);
    std::iota(data.begin(), data.end(), 0);
    auto light_transform = [](int& x) { x++; };

    for (auto _ : state) {
        ApplyFunction<int>(data, light_transform, 1);
        benchmark::DoNotOptimize(data);
    }
}
BENCHMARK(BM_Light_SingleThread);

static void BM_Light_MultiThread(benchmark::State& state) {
    std::vector<int> data(1000);
    std::iota(data.begin(), data.end(), 0);
    auto light_transform = [](int& x) { x++; };

    for (auto _ : state) {
        ApplyFunction<int>(data, light_transform, 8); 
        benchmark::DoNotOptimize(data);
    }
}
BENCHMARK(BM_Light_MultiThread);


// СИТУАЦИЯ 2: Многопоточная версия лучше

static void BM_Heavy_SingleThread(benchmark::State& state) {
    std::vector<double> data(100000, 1.0);
    auto heavy_transform = [](double& x) {
        for(int i = 0; i < 50; ++i) {
            x = std::sin(x) + std::cos(x);
        }
    };

    for (auto _ : state) {
        ApplyFunction<double>(data, heavy_transform, 1);
        benchmark::DoNotOptimize(data);
    }
}
BENCHMARK(BM_Heavy_SingleThread);

static void BM_Heavy_MultiThread(benchmark::State& state) {
    std::vector<double> data(100000, 1.0);
    auto heavy_transform = [](double& x) {
        for(int i = 0; i < 50; ++i) {
            x = std::sin(x) + std::cos(x);
        }
    };

    for (auto _ : state) {
        ApplyFunction<double>(data, heavy_transform, 8);
        benchmark::DoNotOptimize(data);
    }
}
BENCHMARK(BM_Heavy_MultiThread);

BENCHMARK_MAIN();