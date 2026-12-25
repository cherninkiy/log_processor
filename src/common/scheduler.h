#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <thread>
#include <utility>
#include <vector>

#ifdef HAVE_TBB
#include <execution>  // std::execution::par (требует бэкенд TBB/PSTL)
#endif

#include "thread_pool.h"

// ---------------------------------------------------------------------------
// parallel_for — статическое равномерное разбиение с созданием std::thread.
// Используется в шагах 2-3. Сохранён для обратной совместимости тестов.
// worker: void(size_t start, size_t end)
// ---------------------------------------------------------------------------
template <typename Worker>
void parallel_for(size_t total, size_t n_threads, Worker worker) {
    if (total == 0 || n_threads == 0) return;

    const size_t chunk = (total + n_threads - 1) / n_threads;

    std::vector<std::thread> threads;
    threads.reserve(n_threads);

    for (size_t t = 0; t < n_threads; ++t) {
        const size_t start = t * chunk;
        const size_t end   = std::min(start + chunk, total);
        if (start >= total) break;
        threads.emplace_back(worker, start, end);
    }

    for (auto& th : threads) th.join();
}

// ---------------------------------------------------------------------------
// parallel_for_indexed — как parallel_for, но передаёт tid воркеру.
// worker: void(size_t start, size_t end, size_t tid)
// Сохранён для обратной совместимости тестов step3.
// ---------------------------------------------------------------------------
template <typename IndexedWorker>
void parallel_for_indexed(size_t total, size_t n_threads, IndexedWorker worker) {
    if (total == 0 || n_threads == 0) return;

    const size_t chunk = (total + n_threads - 1) / n_threads;

    std::vector<std::thread> threads;
    threads.reserve(n_threads);

    for (size_t t = 0; t < n_threads; ++t) {
        const size_t start = t * chunk;
        const size_t end   = std::min(start + chunk, total);
        if (start >= total) break;
        threads.emplace_back(worker, start, end, t);
    }

    for (auto& th : threads) th.join();
}

// ---------------------------------------------------------------------------
// parallel_for_pool — статическое разбиение через ThreadPool.
// worker: void(size_t start, size_t end, size_t tid)
//
// В отличие от parallel_for_indexed, потоки не создаются заново —
// используются заранее созданные рабочие потоки из пула.
// Это устраняет накладные расходы на thread::join (шаг 4+).
// ---------------------------------------------------------------------------
template <typename IndexedWorker>
void parallel_for_pool(ThreadPool& pool, size_t total, size_t n_threads, IndexedWorker worker)
{
    if (total == 0 || n_threads == 0) return;

    const size_t chunk = (total + n_threads - 1) / n_threads;

    for (size_t t = 0; t < n_threads; ++t) {
        const size_t start = t * chunk;
        const size_t end   = std::min(start + chunk, total);
        if (start >= total) break;
        pool.enqueue_detach([worker, start, end, t] {
            worker(start, end, t);
        });
    }

    pool.wait_all();
}

// ---------------------------------------------------------------------------
// parallel_for_par — параллельный обход чанков через std::for_each + par (step5).
// worker: void(size_t start, size_t end, size_t tid)
//
// Вместо ручного управления потоками/пулом используется параллельный
// алгоритм STL: std::for_each(std::execution::par, chunks.begin(), chunks.end(), ...).
// Требует бэкенд PSTL (Intel TBB; CMake определяет HAVE_TBB).
// Если TBB не найден — деградирует до parallel_for_indexed (std::thread),
// чтобы сборка оставалась работоспособной.
// ---------------------------------------------------------------------------
template <typename IndexedWorker>
void parallel_for_par(size_t total, size_t n_threads, IndexedWorker worker)
{
    if (total == 0 || n_threads == 0) return;

#ifdef HAVE_TBB
    struct Chunk {
        size_t start;
        size_t end;
        size_t tid;
    };

    const size_t chunk = (total + n_threads - 1) / n_threads;

    std::vector<Chunk> chunks;
    chunks.reserve(n_threads);
    for (size_t t = 0; t < n_threads; ++t) {
        const size_t start = t * chunk;
        const size_t end   = std::min(start + chunk, total);
        if (start >= total) break;
        chunks.push_back({start, end, t});
    }

    // Каждый чанк — независимый элемент диапазона; worker не должен иметь
    // общих изменяемых данных между чанками (как и в parallel_for_indexed).
    std::for_each(std::execution::par, chunks.begin(), chunks.end(),
                  [&worker](const Chunk& c) {
                      worker(c.start, c.end, c.tid);
                  });
#else
    parallel_for_indexed(total, n_threads, std::move(worker));
#endif
}
