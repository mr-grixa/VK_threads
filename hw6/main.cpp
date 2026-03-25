#include <iostream>
#include <chrono>
#include "ProcessPool.h"


int heavy_addition(int a, int b) {
    std::cout << "[Worker PID: " << getpid() << "] " << a << " + " << b << "\n";
    sleep(2); 
    return a + b;
}

int heavy_multiplication(int a, int b) {
    std::cout << "[Worker PID: " << getpid() << "] " << a << " * " << b << "\n";
    sleep(3); 
    return a * b;
}

int main() {
    std::cout << "[Main PID: " << getpid() << "] Запуск ProcessPool \n";
    
    ProcessPool pool(3);

    auto start_time = std::chrono::high_resolution_clock::now();

    ProcessFuture f1 = pool.Submit(heavy_addition, 10, 20);
    ProcessFuture f2 = pool.Submit(heavy_addition, 50, 50);
    ProcessFuture f3 = pool.Submit(heavy_multiplication, 7, 8);
    ProcessFuture f4 = pool.Submit(heavy_multiplication, 10, 10);

    int res1 = f1.get();
    int res2 = f2.get();
    int res3 = f3.get();
    int res4 = f4.get();

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time).count();

    std::cout << "Последовательно операции занимают 10с.";
    std::cout << "10 + 20 = " << res1 << "\n";
    std::cout << "50 + 50 = " << res2 << "\n";
    std::cout << "7 * 8   = " << res3 << "\n";
    std::cout << "10 * 10 = " << res4 << "\n";

    std::cout << "Время выполнения: " << duration << "с.\n";

    return 0;
}