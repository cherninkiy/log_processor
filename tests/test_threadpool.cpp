#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <numeric>
#include <stdexcept>
#include <thread>
#include <vector>

#include "common/thread_pool.h"
#include "common/scheduler.h"

// ----- Тест 1: пул выполняет N задач, результаты корректны -----

TEST(ThreadPoolTest, BasicTaskExecution) {
    ThreadPool pool(4);
    std::atomic<size_t> counter{0};
    constexpr size_t kTasks = 100;

    for (size_t i = 0; i < kTasks; ++i) {
        pool.enqueue_detach([&counter] {
            counter.fetch_add(1, std::memory_order_relaxed);
        });
    }
    pool.wait_all();

    EXPECT_EQ(counter.load(), kTasks);
}

// ----- Тест 2: пул с 1 потоком эквивалентен последовательному -----

TEST(ThreadPoolTest, SingleThreadMatchesSequential) {
    ThreadPool pool(1);
    std::atomic<size_t> counter{0};

    for (size_t i = 0; i < 10; ++i) {
        pool.enqueue_detach([&counter] {
            counter.fetch_add(1, std::memory_order_relaxed);
        });
    }
    pool.wait_all();

    EXPECT_EQ(counter.load(), 10u);
}

// ----- Тест 3: повторный enqueue после wait_all корректен -----

TEST(ThreadPoolTest, ReuseAfterWait) {
    ThreadPool pool(2);

    for (int round = 0; round < 3; ++round) {
        std::atomic<size_t> counter{0};
        for (size_t i = 0; i < 5; ++i) {
            pool.enqueue_detach([&counter] {
                counter.fetch_add(1, std::memory_order_relaxed);
            });
        }
        pool.wait_all();
        EXPECT_EQ(counter.load(), 5u);
    }
}

// ----- Тест 4: enqueue с возвращаемым значением (future) -----

TEST(ThreadPoolTest, EnqueueWithReturnValue) {
    ThreadPool pool(4);
    std::vector<std::future<int>> futures;

    for (int i = 0; i < 10; ++i) {
        futures.push_back(pool.enqueue([i] {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            return i * i;
        }));
    }

    for (int i = 0; i < 10; ++i) {
        EXPECT_EQ(futures[i].get(), i * i);
    }
}

// ----- Тест 5: parallel_for_pool совпадает с sequential -----

#include "parser/parser.h"
#include "analyzer/analyzer.h"
#include "common/stats.h"

// Слот, выровненный по кэш-линии (дублирует определение из main.cpp)
struct alignas(64) TpThreadSlot {
    LogStats stats;
};

static const std::vector<std::string> kTestLines = {
    R"(1.1.1.1 - - [01/Jan/2024:00:00:00 +0000] "GET /a HTTP/1.1" 200 100 "-" "-")",
    R"(2.2.2.2 - - [01/Jan/2024:00:00:01 +0000] "POST /b HTTP/1.1" 404 200 "-" "-")",
    R"(3.3.3.3 - - [01/Jan/2024:00:00:02 +0000] "GET /c HTTP/1.1" 200 300 "-" "-")",
    R"(4.4.4.4 - - [01/Jan/2024:00:00:03 +0000] "GET /a HTTP/1.1" 200 100 "-" "-")",
};

static LogStats runSequential(const std::vector<std::string>& lines) {
    LogStats result;
    for (const auto& line : lines) {
        result.total_lines++;
        if (auto entry = parse_log_line(line)) {
            result.parsed_ok++;
            accumulate(result, *entry);
        } else {
            result.parse_errors++;
        }
    }
    return result;
}

static LogStats runWithPool(const std::vector<std::string>& lines, size_t n_threads) {
    std::vector<TpThreadSlot> slots(n_threads);
    {
        ThreadPool pool(n_threads);
        parallel_for_pool(pool, lines.size(), n_threads,
            [&](size_t start, size_t end, size_t tid) {
                LogStats& local = slots[tid].stats;
                // Преобразуем string_view в string для совместимости с parse_log_line
                for (size_t i = start; i < end; ++i) {
                    local.total_lines++;
                    if (auto entry = parse_log_line(lines[i])) {
                        local.parsed_ok++;
                        accumulate(local, *entry);
                    } else {
                        local.parse_errors++;
                    }
                }
            }
        );
    }
    LogStats result;
    for (auto& slot : slots) result.merge(slot.stats);
    return result;
}

TEST(ThreadPoolTest, ParallelForPoolMatchesSequential) {
    LogStats seq = runSequential(kTestLines);
    LogStats par = runWithPool(kTestLines, 4);

    EXPECT_EQ(par.total_lines,  seq.total_lines);
    EXPECT_EQ(par.parsed_ok,    seq.parsed_ok);
    EXPECT_EQ(par.parse_errors, seq.parse_errors);
    EXPECT_EQ(par.total_bytes,  seq.total_bytes);
    EXPECT_EQ(par.status_codes, seq.status_codes);
    EXPECT_EQ(par.ip_counts,    seq.ip_counts);
    EXPECT_EQ(par.url_counts,   seq.url_counts);
}

// ----- Тест 6: parallel_for_pool с 1 потоком = sequential -----

TEST(ThreadPoolTest, SingleThreadPoolMatchesSequential) {
    LogStats seq = runSequential(kTestLines);
    LogStats par = runWithPool(kTestLines, 1);

    EXPECT_EQ(par.total_lines,  seq.total_lines);
    EXPECT_EQ(par.parsed_ok,    seq.parsed_ok);
    EXPECT_EQ(par.parse_errors, seq.parse_errors);
    EXPECT_EQ(par.total_bytes,  seq.total_bytes);
}

// ----- Тест 7: parallel_for_pool с большим числом потоков корректна -----

TEST(ThreadPoolTest, ManyThreadsCorrectness) {
    LogStats seq = runSequential(kTestLines);
    LogStats par = runWithPool(kTestLines, 8);

    EXPECT_EQ(par.total_lines,  seq.total_lines);
    EXPECT_EQ(par.parsed_ok,    seq.parsed_ok);
    EXPECT_EQ(par.parse_errors, seq.parse_errors);
}

// ----- Тест 8: пул с 0 потоков недопустим -----

TEST(ThreadPoolTest, ZeroThreadsThrows) {
    EXPECT_THROW(ThreadPool pool(0), std::invalid_argument);
}

// ----- Тест 9: wait_all без задач возвращается сразу -----

TEST(ThreadPoolTest, WaitAllWithoutTasksReturns) {
    ThreadPool pool(2);
    EXPECT_NO_THROW(pool.wait_all());
}

// ----- Тест 10: стресс — массовый enqueue + wait_all (регрессия гонки счётчика) -----
// Инкремент active_tasks_ обязан выполняться до публикации задачи в очередь.
// При старом порядке (push -> unlock -> fetch_add) воркер мог выполнить задачу
// и декрементировать счётчик раньше инкремента, size_t уходил в SIZE_MAX,
// и wait_all() зависал навсегда.

TEST(ThreadPoolTest, BurstEnqueueDetachDoesNotHang) {
    constexpr size_t kRounds = 5;
    constexpr size_t kTasksPerRound = 5000;

    ThreadPool pool(8);
    for (size_t round = 0; round < kRounds; ++round) {
        std::atomic<size_t> counter{0};
        for (size_t i = 0; i < kTasksPerRound; ++i) {
            pool.enqueue_detach([&counter] {
                counter.fetch_add(1, std::memory_order_relaxed);
            });
        }
        pool.wait_all();
        ASSERT_EQ(counter.load(), kTasksPerRound) << "round " << round;
    }
}

// ----- Тест 11: стресс — смешанные enqueue (future) и enqueue_detach -----

TEST(ThreadPoolTest, BurstMixedEnqueueReturnsValues) {
    constexpr size_t kTasks = 1000;

    ThreadPool pool(8);
    std::atomic<size_t> detached{0};
    std::vector<std::future<size_t>> futures;
    futures.reserve(kTasks);

    for (size_t i = 0; i < kTasks; ++i) {
        futures.push_back(pool.enqueue([i] { return i * 2; }));
        pool.enqueue_detach([&detached] {
            detached.fetch_add(1, std::memory_order_relaxed);
        });
    }
    pool.wait_all();

    ASSERT_EQ(detached.load(), kTasks);
    for (size_t i = 0; i < kTasks; ++i) {
        EXPECT_EQ(futures[i].get(), i * 2);
    }
}

// ----- Тест 12: несколько потоков-продюсеров наполняют пул -----

TEST(ThreadPoolTest, ConcurrentProducers) {
    constexpr size_t kProducers = 4;
    constexpr size_t kTasksPerProducer = 1000;
    constexpr size_t kTotal = kProducers * kTasksPerProducer;

    ThreadPool pool(4);
    std::atomic<size_t> counter{0};
    std::vector<std::thread> producers;
    producers.reserve(kProducers);

    for (size_t p = 0; p < kProducers; ++p) {
        producers.emplace_back([&] {
            for (size_t i = 0; i < kTasksPerProducer; ++i) {
                pool.enqueue_detach([&counter] {
                    counter.fetch_add(1, std::memory_order_relaxed);
                });
            }
        });
    }
    for (auto& th : producers) th.join();
    pool.wait_all();

    EXPECT_EQ(counter.load(), kTotal);
}

// ----- Тест 13: enqueue после stop() бросает исключение -----

TEST(ThreadPoolTest, EnqueueAfterStopThrows) {
    ThreadPool pool(2);
    pool.stop();

    EXPECT_THROW(pool.enqueue_detach([] {}), std::runtime_error);
    EXPECT_THROW((void)pool.enqueue([] { return 0; }), std::runtime_error);
}

// ----- Тест 14: stop() дожидается уже поставленных задач -----

TEST(ThreadPoolTest, StopWaitsForPendingTasks) {
    constexpr size_t kTasks = 200;

    std::atomic<size_t> counter{0};
    {
        ThreadPool pool(2);
        for (size_t i = 0; i < kTasks; ++i) {
            pool.enqueue_detach([&counter] {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                counter.fetch_add(1, std::memory_order_relaxed);
            });
        }
        pool.stop();  // должен вернуться только после выполнения всех задач
    }
    EXPECT_EQ(counter.load(), kTasks);
}