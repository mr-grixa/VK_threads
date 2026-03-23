#include <gtest/gtest.h>
#include <unistd.h>
#include "ProcessPool.h"

int add(int a, int b) { return a + b; }
int mult(int a, int b) { return a * b; }

int get_worker_pid(int, int) { 
    return getpid(); 
}

TEST(ProcessPoolTest, CalculatesCorrectly) {
    ProcessPool pool(2);
    ProcessFuture f1 = pool.Submit(add, 2, 3);
    ProcessFuture f2 = pool.Submit(mult, 4, 5);

    EXPECT_EQ(f1.get(), 5);
    EXPECT_EQ(f2.get(), 20);
}

TEST(ProcessPoolTest, RunsInDifferentProcess) {
    ProcessPool pool(1);
    pid_t main_pid = getpid();

    ProcessFuture f = pool.Submit(get_worker_pid, 0, 0);
    pid_t worker_pid = f.get();

    EXPECT_NE(main_pid, worker_pid);
    
    EXPECT_EQ(main_pid, get_worker_pid(0,0));
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}