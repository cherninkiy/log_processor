#include <gtest/gtest.h>
#include <atomic>
#include <string>
#include <vector>

#include "common/scheduler.h"
#include "common/stats.h"
#include "parser/parser.h"
#include "analyzer/analyzer.h"

// ----- Вспомогательные функции (зеркало main.cpp шага 5) -----

// Слот, выровненный по кэш-линии (как в main.cpp)
struct alignas(64) ParThreadSlot {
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

static LogStats runWithPar(const std::vector<std::string>& lines, size_t n_threads) {
    std::vector<ParThreadSlot> slots(n_threads > 0 ? n_threads : 1);

    parallel_for_par(lines.size(), n_threads, [&](size_t start, size_t end, size_t tid) {
        LogStats& local = slots[tid].stats;
        for (size_t i = start; i < end; ++i) {
            local.total_lines++;
            if (auto entry = parse_log_line(lines[i])) {
                local.parsed_ok++;
                accumulate(local, *entry);
            } else {
                local.parse_errors++;
            }
        }
    });

    LogStats result;
    for (auto& slot : slots) result.merge(slot.stats);
    return result;
}

static void expectSameStats(const LogStats& a, const LogStats& b) {
    EXPECT_EQ(a.total_lines,  b.total_lines);
    EXPECT_EQ(a.parsed_ok,    b.parsed_ok);
    EXPECT_EQ(a.parse_errors, b.parse_errors);
    EXPECT_EQ(a.total_bytes,  b.total_bytes);
    EXPECT_EQ(a.status_codes, b.status_codes);
    EXPECT_EQ(a.ip_counts,    b.ip_counts);
    EXPECT_EQ(a.url_counts,   b.url_counts);
}

// ----- Тест 1: std::execution::par даёт тот же результат, что и последовательный -----

TEST(ParStlTest, ParallelMatchesSequential) {
    LogStats seq = runSequential(kTestLines);
    LogStats par = runWithPar(kTestLines, 4);

    expectSameStats(par, seq);
}

// ----- Тест 2: 1 поток = последовательный результат -----

TEST(ParStlTest, SingleThreadMatchesSequential) {
    LogStats seq = runSequential(kTestLines);
    LogStats par = runWithPar(kTestLines, 1);

    expectSameStats(par, seq);
}

// ----- Тест 3: потоков больше, чем строк -----

TEST(ParStlTest, MoreThreadsThanLines) {
    LogStats seq = runSequential(kTestLines);
    LogStats par = runWithPar(kTestLines, 8);

    expectSameStats(par, seq);
}

// ----- Тест 4: пустой вход — worker не вызывается -----

TEST(ParStlTest, EmptyInputDoesNothing) {
    std::atomic<size_t> calls{0};
    parallel_for_par(0, 4, [&calls](size_t, size_t, size_t) {
        calls.fetch_add(1, std::memory_order_relaxed);
    });

    EXPECT_EQ(calls.load(), 0u);
}

// ----- Тест 5: 0 потоков — worker не вызывается -----

TEST(ParStlTest, ZeroThreadsDoesNothing) {
    std::atomic<size_t> calls{0};
    parallel_for_par(100, 0, [&calls](size_t, size_t, size_t) {
        calls.fetch_add(1, std::memory_order_relaxed);
    });

    EXPECT_EQ(calls.load(), 0u);
}

// ----- Тест 6: чанки не пересекаются и покрывают весь диапазон -----

TEST(ParStlTest, ChunksAreDisjointAndCoverAll) {
    const size_t total = 17;
    const size_t n_threads = 4;

    // Каждый tid встречается ровно один раз (статическое разбиение),
    // поэтому элементы vector пишутся разными потоками в разные ячейки.
    std::vector<size_t> calls_per_tid(n_threads, 0);

    std::atomic<size_t> covered{0};
    parallel_for_par(total, n_threads, [&](size_t start, size_t end, size_t tid) {
        calls_per_tid[tid] += 1;
        covered.fetch_add(end - start, std::memory_order_relaxed);
    });

    EXPECT_EQ(covered.load(), total);
    for (size_t t = 0; t < n_threads; ++t) {
        EXPECT_EQ(calls_per_tid[t], 1u) << "tid " << t;
    }
}

// ----- Тест 7: ошибки парсинга считаются корректно -----

TEST(ParStlTest, ParseErrorsCountedCorrectly) {
    const std::vector<std::string> lines = {
        R"(1.1.1.1 - - [01/Jan/2024:00:00:00 +0000] "GET /ok HTTP/1.1" 200 100 "-" "-")",
        "INVALID LINE",
        "ANOTHER BAD LINE",
        R"(2.2.2.2 - - [01/Jan/2024:00:00:00 +0000] "GET /ok HTTP/1.1" 200 200 "-" "-")",
    };

    LogStats seq = runSequential(lines);
    LogStats par = runWithPar(lines, 2);

    EXPECT_EQ(seq.total_lines,  4u);
    EXPECT_EQ(seq.parsed_ok,    2u);
    EXPECT_EQ(seq.parse_errors, 2u);
    expectSameStats(par, seq);
}
