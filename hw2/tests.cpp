#include <gtest/gtest.h>
#include <vector>
#include <string>
#include "ApplyFunction.h"

// Тест 1: Базовый сценарий.
TEST(ApplyFunctionTest, MultiplyByTwoMultithreaded) {
    std::vector<int> data = {1, 2, 3, 4, 5};
    std::function<void(int&)> transform =[](int& x) { x *= 2; };

    ApplyFunction(data, transform, 2);

    std::vector<int> expected = {2, 4, 6, 8, 10};
    EXPECT_EQ(data, expected);
}

// Тест 2: Потоков больше, чем элементов. 
TEST(ApplyFunctionTest, MoreThreadsThanElements) {
    std::vector<int> data = {10, 20};
    std::function<void(int&)> transform =[](int& x) { x += 1; };

    ApplyFunction(data, transform, 100); 

    std::vector<int> expected = {11, 21};
    EXPECT_EQ(data, expected);
}

// Тест 3: Пустой вектор.
TEST(ApplyFunctionTest, EmptyVector) {
    std::vector<int> data;
    std::function<void(int&)> transform =[](int& x) { x *= 2; };

    ApplyFunction(data, transform, 4);

    EXPECT_TRUE(data.empty()); 
}

// Тест 4: Проверка работы в 1 поток.
TEST(ApplyFunctionTest, SingleThread) {
    std::vector<int> data = {1, 2, 3};
    std::function<void(int&)> transform =[](int& x) { x = 0; };

    ApplyFunction(data, transform, 1);

    std::vector<int> expected = {0, 0, 0};
    EXPECT_EQ(data, expected);
}

// Тест 5: Проверка с другим типом данных (std::string).
TEST(ApplyFunctionTest, StringVector) {
    std::vector<std::string> data = {"a", "b", "c"};
    std::function<void(std::string&)> transform =[](std::string& s) { s += "_test"; };

    ApplyFunction(data, transform, 3);

    std::vector<std::string> expected = {"a_test", "b_test", "c_test"};
    EXPECT_EQ(data, expected);
}