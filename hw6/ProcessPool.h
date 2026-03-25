#pragma once

#include <vector>
#include <atomic>
#include <stdexcept>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <semaphore.h>

constexpr int MAX_TASKS = 1024; // Лимит ин-флайт задач

// Разделяемая память (через mmap)
struct SharedState {
    sem_t ready_sem;            // Ожидание готовности результата
    int result;
    std::atomic<bool> is_free;  // Флаг занятости слота
};

// Payload для пайпа
struct Task {
    int (*func)(int, int);      // Адреса функций валидны у детей благодаря fork()
    int arg1;
    int arg2;
    int slot_index;
};

class ProcessFuture {
private:
    SharedState* state;
    bool valid;

public:
    explicit ProcessFuture(SharedState* s) : state(s), valid(true) {}

    // Только move-семантика
    ProcessFuture(const ProcessFuture&) = delete;
    ProcessFuture& operator=(const ProcessFuture&) = delete;

    ProcessFuture(ProcessFuture&& other) noexcept : state(other.state), valid(other.valid) {
        other.valid = false;
    }

    ProcessFuture& operator=(ProcessFuture&& other) noexcept {
        if (this != &other) {
            state = other.state;
            valid = other.valid;
            other.valid = false;
        }
        return *this;
    }

    ~ProcessFuture() {
        // Принудительный get(), чтобы не утекали слоты в разделяемой памяти
        if (valid) get();
    }

    int get() {
        if (!valid) throw std::runtime_error("Future is invalid");

        sem_wait(&state->ready_sem); // Ждем воркера
        int res = state->result;
        
        state->is_free.store(true, std::memory_order_release); // Освобождаем слот
        valid = false;
        
        return res;
    }
};

class ProcessPool {
private:
    int pipe_fd[2];              // [0] - чтение, [1] - запись
    SharedState* shared_states;
    std::vector<pid_t> workers;
    bool stopped = false;

    void worker_loop() {
        Task task;
        // read вернет 0, когда родитель закроет pipe_fd[1]
        while (read(pipe_fd[0], &task, sizeof(Task)) > 0) {
            shared_states[task.slot_index].result = task.func(task.arg1, task.arg2);
            sem_post(&shared_states[task.slot_index].ready_sem);
        }
    }

public:
    explicit ProcessPool(size_t num_workers) {
        shared_states = static_cast<SharedState*>(mmap(
            nullptr, sizeof(SharedState) * MAX_TASKS,
            PROT_READ | PROT_WRITE,
            MAP_SHARED | MAP_ANONYMOUS, -1, 0
        ));

        if (shared_states == MAP_FAILED) throw std::runtime_error("mmap failed");

        for (int i = 0; i < MAX_TASKS; ++i) {
            sem_init(&shared_states[i].ready_sem, 1, 0); // pshared = 1 (межпроцессный)
            shared_states[i].is_free.store(true, std::memory_order_relaxed);
        }

        if (pipe(pipe_fd) == -1) throw std::runtime_error("pipe failed");

        for (size_t i = 0; i < num_workers; ++i) {
            pid_t pid = fork();
            if (pid < 0) throw std::runtime_error("fork failed");
            
            if (pid == 0) { // Дочерний
                close(pipe_fd[1]);
                worker_loop();
                exit(0);
            } else { // Родительский
                workers.push_back(pid);
            }
        }

        close(pipe_fd[0]);
    }

    ~ProcessPool() {
        if (!stopped) shutdown();
    }

    void shutdown() {
        if (stopped) return;
        
        close(pipe_fd[1]); // Триггер для выхода воркеров из read()

        for (pid_t pid : workers) {
            waitpid(pid, nullptr, 0); // Защита от зомби-процессов
        }

        for (int i = 0; i < MAX_TASKS; ++i) {
            sem_destroy(&shared_states[i].ready_sem);
        }
        munmap(shared_states, sizeof(SharedState) * MAX_TASKS);
        
        stopped = true;
    }

    ProcessFuture Submit(int (*func)(int, int), int arg1, int arg2) {
        if (stopped) throw std::runtime_error("Pool is stopped");

        int slot_index = -1;
        while (true) { // Spinlock поиска слота
            for (int i = 0; i < MAX_TASKS; ++i) {
                bool expected = true;
                if (shared_states[i].is_free.compare_exchange_strong(expected, false, std::memory_order_acquire)) {
                    slot_index = i;
                    break;
                }
            }
            if (slot_index != -1) break;
            sched_yield(); 
        }

        Task t{func, arg1, arg2, slot_index};
        
        // write структур < PIPE_BUF (~4КБ) в Linux гарантированно атомарен
        if (write(pipe_fd[1], &t, sizeof(Task)) <= 0) {
            throw std::runtime_error("Write to pipe failed");
        }

        return ProcessFuture(&shared_states[slot_index]);
    }
};