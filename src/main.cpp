#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <thread>

#include "reader/reader.h"
#include "parser/parser.h"
#include "analyzer/analyzer.h"
#include "common/stats.h"
#include "common/thread_pool.h"
#include "common/timer.h"

// Слот для статистики одного потока, выровненный по границе кэш-линии (64 байта).
// Предотвращает false sharing: соседние слоты в векторе не делят кэш-линий,
// поэтому независимые записи разных потоков не вызывают cache line bouncing.
struct alignas(64) ThreadSlot {
    LogStats stats;
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <logfile> [threads]\n";
        return 1;
    }

    const std::string filename = argv[1];

    // Число потоков: явный аргумент или hardware_concurrency(); 0 недопустим,
    // т.к. ThreadPool требует хотя бы один рабочий поток.
    size_t n_threads = 0;
    if (argc >= 3) {
        try {
            n_threads = static_cast<size_t>(std::stoul(argv[2]));
        } catch (const std::exception&) {
            std::cerr << "Invalid thread count: " << argv[2] << "\n";
            return 1;
        }
        if (n_threads == 0) {
            std::cerr << "Thread count must be greater than 0\n";
            return 1;
        }
    } else {
        n_threads = static_cast<size_t>(std::thread::hardware_concurrency());
        if (n_threads == 0) n_threads = 1;  // fallback, если ОС не сообщает число ядер
    }

    Timer timer;

    // Шаг 1 (step6): ленивое чтение файла чанками через корутину.
    // readChunks() — корутинный генератор: каждый co_yield отдаёт порцию
    // полных строк и приостанавливает корутину до следующего возобновления,
    // поэтому файл не загружается в память целиком.
    LogReader reader(filename);

    // Шаг 2 (step6): совмещение I/O и обработки.
    // Главный поток — продюсер: возобновляет генератор (один read() на чанк)
    // и сразу ставит чанк задачей в ThreadPool. Воркеры парсят уже прочитанные
    // чанки, пока продюсер читает следующий, — чтение и CPU идут перекрыто.
    // Каждая задача пишет в собственный слот (shared-nothing, без мьютекса).
    ThreadPool pool(n_threads);
    std::vector<std::unique_ptr<ThreadSlot>> slots;
    slots.reserve(256);

    for (auto& chunk : reader.readChunks()) {
        auto slot = std::make_unique<ThreadSlot>();
        ThreadSlot* slot_ptr = slot.get();
        slots.push_back(std::move(slot));

        // Данные чанка передаются задаче через shared_ptr: буфер живёт, пока
        // задача его не обработает, и освобождается сразу после разбора.
        auto data = std::make_shared<std::vector<char>>(std::move(chunk.data));
        pool.enqueue_detach([slot_ptr, data] {
            const auto lines = LogReader::getLineViews(*data);
            LogStats& local = slot_ptr->stats;
            for (std::string_view line : lines) {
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

    // Шаг 3: слияние выполняется главным потоком после завершения всех задач.
    // N-1 операций merge без конкуренции вместо N последовательных lock+merge.
    LogStats global_stats;
    for (auto& slot : slots) {
        global_stats.merge(slot->stats);
    }

    double elapsed = timer.elapsed();
    global_stats.print(filename, elapsed);
    return 0;
}
