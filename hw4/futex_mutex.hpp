#pragma once

#include <atomic>
#include <climits>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>

// ──────────────────────────────────────────
// Обёртки над syscall
// ──────────────────────────────────────────

void FutexWait(void* value, int expectedValue) {
    // Ядро усыпляет нас ТОЛЬКО если *value == expectedValue.
    // Если значение уже изменилось — сразу возвращает EAGAIN.
    // Это устраняет гонку между «увидели что занято» и «легли спать».
    syscall(SYS_futex, value, FUTEX_WAIT_PRIVATE, expectedValue,
            nullptr, nullptr, 0);
}

void FutexWake(void* value, int count) {
    // Будим до count потоков, заснувших на этом адресе.
    // count=1 — будим одного (для mutex).
    // count=INT_MAX — будим всех (для condvar/barrier).
    syscall(SYS_futex, value, FUTEX_WAKE_PRIVATE, count,
            nullptr, nullptr, 0);
}

// ──────────────────────────────────────────
// FutexMutex
// ──────────────────────────────────────────
//
// Состояния futex_word_:
//   0 = FREE     — свободен
//   1 = LOCKED   — захвачен, ожидающих нет
//   2 = CONTENDED — захвачен, есть ожидающие
//
// ──────────────────────────────────────────

class FutexMutex {
public:
    FutexMutex() : futex_word_(FREE) {}

    // Запрещаем копирование и перемещение — как у std::mutex
    FutexMutex(const FutexMutex&) = delete;
    FutexMutex& operator=(const FutexMutex&) = delete;

    void Lock() {
        int expected = FREE;

        // ── Быстрый путь ──────────────────────────────────────
        // Атомарно меняем FREE(0) → LOCKED(1).
        // Если получилось — мьютекс наш, syscall не нужен.
        if (futex_word_.compare_exchange_strong(
                expected, LOCKED,
                std::memory_order_acquire,   // видим все записи предыдущего владельца
                std::memory_order_relaxed)) {
            return;
        }

        // ── Медленный путь ────────────────────────────────────
        // Кто-то держит мьютекс. Ставим CONTENDED(2) и засыпаем.
        while (true) {
            // Выставляем CONTENDED: сообщаем разблокирующему,
            // что нужно сделать FutexWake.
            // Если при этом оказалось FREE — мы захватили мьютекс.
            int prev = futex_word_.exchange(CONTENDED, std::memory_order_acquire);
            if (prev == FREE) {
                return;  // успели захватить
            }

            // Засыпаем. FutexWait вернётся если:
            //   а) нас разбудили через FutexWake
            //   б) *futex_word_ уже != CONTENDED (spurious wakeup / уже FREE)
            FutexWait(&futex_word_, CONTENDED);

            // После пробуждения — пробуем снова (цикл)
        }
    }

    void Unlock() {
        // ── Быстрый путь ──────────────────────────────────────
        // Если было LOCKED(1) — ожидающих нет, просто выставляем FREE.
        // fetch_sub атомарно вычитает 1: LOCKED→FREE, CONTENDED→LOCKED
        int prev = futex_word_.fetch_sub(1, std::memory_order_release);
        if (prev == LOCKED) {
            return;  // никто не ждал — готово
        }

        // ── Медленный путь ────────────────────────────────────
        // Были ожидающие (prev == CONTENDED).
        // Выставляем FREE и будим одного.
        futex_word_.store(FREE, std::memory_order_release);
        FutexWake(&futex_word_, 1);
    }

private:
    static constexpr int FREE      = 0;
    static constexpr int LOCKED    = 1;
    static constexpr int CONTENDED = 2;

    // alignas гарантирует, что слово не делит кэш-линию с другими данными
    alignas(int) std::atomic<int> futex_word_;
};

// ──────────────────────────────────────────
// LockGuard — RAII обёртка (как std::lock_guard)
// ──────────────────────────────────────────

class LockGuard {
public:
    explicit LockGuard(FutexMutex& m) : mutex_(m) { mutex_.Lock(); }
    ~LockGuard() { mutex_.Unlock(); }

    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;

private:
    FutexMutex& mutex_;
};