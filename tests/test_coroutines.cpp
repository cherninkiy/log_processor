#include <gtest/gtest.h>

#include <atomic>
#include <cstdio>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "common/coroutine.h"
#include "common/stats.h"
#include "common/thread_pool.h"
#include "parser/parser.h"
#include "analyzer/analyzer.h"
#include "reader/reader.h"

// ---------------------------------------------------------------------------
// Вспомогательные функции
// ---------------------------------------------------------------------------

static std::string writeTempFile(const std::string& name, const std::string& content) {
    std::ofstream out(name, std::ios::binary);
    out << content;
    return name;
}

// Собирает все строки из ленивого генератора чанков (через getLineViews).
static std::vector<std::string> collectLines(LogReader& reader, size_t chunk_size) {
    std::vector<std::string> lines;
    for (auto& chunk : reader.readChunks(chunk_size)) {
        for (std::string_view v : LogReader::getLineViews(chunk.data)) {
            lines.emplace_back(v);
        }
    }
    return lines;
}

// ---------------------------------------------------------------------------
// Generator<T>: ленивость, порядок значений, исключения
// ---------------------------------------------------------------------------

namespace {

// Мини-корутина, считающая, сколько раз её тело реально возобновлялось.
Generator<int> countingCoroutine(std::atomic<int>& resumed, int count) {
    for (int i = 0; i < count; ++i) {
        resumed.fetch_add(1);
        co_yield i;
    }
}

Generator<int> throwingCoroutine() {
    co_yield 1;
    throw std::runtime_error("boom");
}

}  // namespace

TEST(CoroutineTest, GeneratorIsLazy) {
    std::atomic<int> resumed{0};
    auto gen = countingCoroutine(resumed, 3);

    // До первого begin()/next() тело корутины не исполнялось.
    EXPECT_EQ(resumed.load(), 0);

    std::vector<int> values;
    for (int v : gen) values.push_back(v);

    EXPECT_EQ(resumed.load(), 3);
    EXPECT_EQ(values, (std::vector<int>{0, 1, 2}));
}

TEST(CoroutineTest, GeneratorYieldsOneByOne) {
    std::atomic<int> resumed{0};
    auto gen = countingCoroutine(resumed, 5);

    EXPECT_TRUE(gen.next());
    EXPECT_EQ(resumed.load(), 1);
    EXPECT_EQ(gen.value(), 0);

    EXPECT_TRUE(gen.next());
    EXPECT_EQ(resumed.load(), 2);
    EXPECT_EQ(gen.value(), 1);
}

TEST(CoroutineTest, GeneratorPropagatesException) {
    auto gen = throwingCoroutine();
    auto it = gen.begin();
    ASSERT_NE(it, gen.end());
    EXPECT_EQ(*it, 1);
    EXPECT_THROW(++it, std::runtime_error);
}

TEST(CoroutineTest, GeneratorEmptyRange) {
    std::atomic<int> resumed{0};
    auto gen = countingCoroutine(resumed, 0);
    int seen = 0;
    for (int v : gen) { (void)v; ++seen; }
    EXPECT_EQ(seen, 0);
}

// ---------------------------------------------------------------------------
// readChunks: ленивое чтение файла чанками
// ---------------------------------------------------------------------------

TEST(CoroutineTest, ChunksMatchClassicRead) {
    const std::string content =
        "line1\nline2\nline3\nline4\nline5\nline6\nline7\nline8\nline9\nline10\n";
    const std::string fname = writeTempFile("test_coro_basic.log", content);

    LogReader reader(fname);
    auto classic = reader.readAllLines();
    auto from_chunks = collectLines(reader, 7);   // размер блока меньше файла

    ASSERT_EQ(from_chunks.size(), classic.size());
    for (size_t i = 0; i < classic.size(); ++i) {
        EXPECT_EQ(from_chunks[i], classic[i]) << "line " << i;
    }

    std::remove(fname.c_str());
}

TEST(CoroutineTest, ChunkBoundariesNeverSplitLines) {
    std::string content;
    for (int i = 0; i < 100; ++i) content += "line-" + std::to_string(i) + "\n";
    const std::string fname = writeTempFile("test_coro_bounds.log", content);

    LogReader reader(fname);
    size_t expected_number = 0;
    size_t chunks = 0;
    for (auto& chunk : reader.readChunks(13)) {
        ASSERT_FALSE(chunk.data.empty());
        EXPECT_EQ(chunk.number, expected_number++);
        // В этом файле каждая строка завершена '\n', значит и чанк тоже.
        EXPECT_EQ(chunk.data.back(), '\n');
        for (std::string_view v : LogReader::getLineViews(chunk.data)) {
            EXPECT_FALSE(v.empty());
        }
        ++chunks;
    }
    EXPECT_GT(chunks, 1u);   // файл действительно разрезан на несколько чанков

    std::remove(fname.c_str());
}

TEST(CoroutineTest, LineLongerThanChunkSize) {
    // Одна строка длиннее размера блока: она должна склеиться целиком.
    const std::string long_line(200, 'x');
    const std::string content = long_line + "\nshort\n";
    const std::string fname = writeTempFile("test_coro_longline.log", content);

    LogReader reader(fname);
    auto lines = collectLines(reader, 16);

    ASSERT_EQ(lines.size(), 2u);
    EXPECT_EQ(lines[0], long_line);
    EXPECT_EQ(lines[1], "short");

    std::remove(fname.c_str());
}

TEST(CoroutineTest, FileWithoutTrailingNewline) {
    const std::string fname = writeTempFile("test_coro_notrail.log", "aaa\nbbb\nccc");

    LogReader reader(fname);
    auto lines = collectLines(reader, 5);

    ASSERT_EQ(lines.size(), 3u);
    EXPECT_EQ(lines[2], "ccc");

    std::remove(fname.c_str());
}

TEST(CoroutineTest, EmptyFileYieldsNoChunks) {
    const std::string fname = writeTempFile("test_coro_empty.log", "");

    LogReader reader(fname);
    int chunks = 0;
    for (auto& chunk : reader.readChunks(16)) { (void)chunk; ++chunks; }
    EXPECT_EQ(chunks, 0);

    std::remove(fname.c_str());
}

TEST(CoroutineTest, MissingFileYieldsNoChunks) {
    LogReader reader("no_such_coro_file.log");
    int chunks = 0;
    for (auto& chunk : reader.readChunks(16)) { (void)chunk; ++chunks; }
    EXPECT_EQ(chunks, 0);
}

TEST(CoroutineTest, ZeroChunkSizeFallsBackToDefault) {
    std::string content;
    for (int i = 0; i < 10; ++i) content += "x" + std::to_string(i) + "\n";
    const std::string fname = writeTempFile("test_coro_zero.log", content);

    LogReader reader(fname);
    size_t chunks = 0;
    for (auto& chunk : reader.readChunks(0)) {
        EXPECT_LE(chunk.data.size(), LogReader::kDefaultChunkSize);
        ++chunks;
    }
    EXPECT_EQ(chunks, 1u);   // маленький файл умещается в один блок по умолчанию

    std::remove(fname.c_str());
}

TEST(CoroutineTest, CrlfLinesSplitCorrectly) {
    const std::string content = "line1\r\nline2\r\nline3\r\n";
    const std::string fname = writeTempFile("test_coro_crlf.log", content);

    LogReader reader(fname);
    auto lines = collectLines(reader, 9);   // блок может резать CRLF-строки

    ASSERT_EQ(lines.size(), 3u);
    EXPECT_EQ(lines[0], "line1");
    EXPECT_EQ(lines[1], "line2");
    EXPECT_EQ(lines[2], "line3");

    std::remove(fname.c_str());
}

// ---------------------------------------------------------------------------
// Пайплайн "корутинный продюсер + пул воркеров" (зеркало main.cpp step6)
// ---------------------------------------------------------------------------

TEST(CoroutineTest, PipelineMatchesSequentialStats) {
    std::string content;
    for (int i = 0; i < 500; ++i) {
        content += "1.1.1." + std::to_string(i % 7) + " - - [01/Jan/2024:00:00:00 +0000] "
                   "\"GET /p" + std::to_string(i % 5) + " HTTP/1.1\" 200 " +
                   std::to_string(100 + i) + " \"-\" \"-\"\n";
    }
    // Добавим битую строку и валидную с кодом 404.
    content += "BROKEN LINE\n";
    content += "1.1.1.1 - - [01/Jan/2024:00:00:00 +0000] \"GET /p HTTP/1.1\" 404 10 \"-\" \"-\"\n";

    const std::string fname = writeTempFile("test_coro_pipeline.log", content);

    // Последовательно — эталон.
    LogStats expected;
    for (const auto& line : LogReader(fname).readAllLines()) {
        expected.total_lines++;
        if (auto entry = parse_log_line(line)) {
            expected.parsed_ok++;
            accumulate(expected, *entry);
        } else {
            expected.parse_errors++;
        }
    }

    // Корутинный продюсер + пул потоков.
    struct alignas(64) Slot { LogStats stats; };
    ThreadPool pool(4);
    std::vector<std::unique_ptr<Slot>> slots;
    LogReader reader(fname);
    for (auto& chunk : reader.readChunks(64)) {
        auto slot = std::make_unique<Slot>();
        Slot* slot_ptr = slot.get();
        slots.push_back(std::move(slot));

        auto data = std::make_shared<std::vector<char>>(std::move(chunk.data));
        pool.enqueue_detach([slot_ptr, data] {
            for (std::string_view line : LogReader::getLineViews(*data)) {
                LogStats& local = slot_ptr->stats;
                local.total_lines++;
                if (auto entry = parse_log_line(line)) {
                    local.parsed_ok++;
                    accumulate(local, *entry);
                } else {
                    local.parse_errors++;
                }
            }
        });
    }
    pool.wait_all();

    LogStats actual;
    for (auto& slot : slots) actual.merge(slot->stats);

    EXPECT_EQ(actual.total_lines,  expected.total_lines);
    EXPECT_EQ(actual.parsed_ok,    expected.parsed_ok);
    EXPECT_EQ(actual.parse_errors, expected.parse_errors);
    EXPECT_EQ(actual.total_bytes,  expected.total_bytes);
    EXPECT_EQ(actual.status_codes, expected.status_codes);
    EXPECT_EQ(actual.ip_counts,    expected.ip_counts);
    EXPECT_EQ(actual.url_counts,   expected.url_counts);

    std::remove(fname.c_str());
}
