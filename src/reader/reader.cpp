#include "reader.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <utility>

LogReader::LogReader(const std::string& filename) : filename_(filename) {}

std::vector<std::string> LogReader::readAllLines() {
    std::vector<std::string> lines;
    std::ifstream file(filename_);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename_ << std::endl;
        return lines;
    }
    std::string line;
    line.reserve(512);  // типичная длина строки Apache CLF — избегаем лишних перевыделений
    while (std::getline(file, line)) {
        // std::getline убирает '\n', но на Windows файлы содержат "\r\n" —
        // удаляем '\r' вручную, чтобы парсер не видел мусорный символ
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        lines.push_back(line);
    }
    return lines;
}

std::vector<char> LogReader::readRawBuffer() {
    // Открываем в бинарном режиме и сразу ищем конец файла, чтобы
    // выделить буфер точного размера и прочитать всё за один вызов read().
    std::ifstream file(filename_, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename_ << std::endl;
        return {};
    }
    const auto size = static_cast<std::streamsize>(file.tellg());
    if (size <= 0) return {};
    file.seekg(0);
    std::vector<char> buf(static_cast<size_t>(size));
    file.read(buf.data(), size);
    return buf;
}

// ---------------------------------------------------------------------------
// readChunks — корутинный ленивый ридер (step6).
//
// Тело функции — корутина: каждый co_yield приостанавливает её и отдаёт
// потребителю очередной LogChunk. Следующий read() выполняется только
// после возобновления, т.е. когда потребитель обработал предыдущий чанк
// (в main.cpp — поставил его задачу в пул потоков), поэтому чтение и
// парсинг идут перекрыто, а не «прочитали всё → потом считаем».
// ---------------------------------------------------------------------------
Generator<LogChunk> LogReader::readChunks(size_t chunk_size) const {
    if (chunk_size == 0) chunk_size = kDefaultChunkSize;

    std::ifstream file(filename_, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename_ << std::endl;
        co_return;
    }

    std::vector<char> pending;          // хвост блока без завершающего '\n'
    std::vector<char> block(chunk_size);
    size_t number = 0;

    while (true) {
        file.read(block.data(), static_cast<std::streamsize>(chunk_size));
        const size_t n = static_cast<size_t>(file.gcount());

        if (n == 0) {                   // EOF
            if (!pending.empty()) {     // последняя строка без '\n' в конце файла
                LogChunk tail;
                tail.data   = std::move(pending);
                tail.number = number++;
                co_yield std::move(tail);
            }
            co_return;
        }

        // Ищем последний '\n' в блоке (обратный проход: обычно до него ~170 байт —
        // длина строки Apache CLF, поэтому цикл почти всегда делает 1 итерацию).
        bool   has_nl  = false;
        size_t take    = 0;             // block[0, take) — полные строки
        for (size_t i = n; i > 0; --i) {
            if (block[i - 1] == '\n') {
                take   = i;
                has_nl = true;
                break;
            }
        }

        if (!has_nl) {
            // Строка длиннее блока целиком: копим в pending и читаем дальше.
            pending.insert(pending.end(), block.data(), block.data() + n);
            continue;
        }

        LogChunk chunk;
        chunk.number = number++;
        chunk.data.reserve(pending.size() + take);
        chunk.data.insert(chunk.data.end(), pending.begin(), pending.end());
        chunk.data.insert(chunk.data.end(), block.data(), block.data() + take);
        pending.assign(block.begin() + static_cast<std::ptrdiff_t>(take),
                       block.begin() + static_cast<std::ptrdiff_t>(n));

        co_yield std::move(chunk);
    }
}

std::vector<std::string_view> LogReader::getLineViews(const std::vector<char>& buf) {
    std::vector<std::string_view> views;
    if (buf.empty()) return views;
    // Типичная длина строки Apache CLF ~170 байт; резервируем с запасом.
    views.reserve(buf.size() / 128);

    const char* data  = buf.data();
    const char* end   = data + buf.size();
    const char* start = data;

    while (start < end) {
        // memchr значительно быстрее посимвольного поиска (SIMD в libc)
        const char* nl = static_cast<const char*>(std::memchr(start, '\n', static_cast<size_t>(end - start)));
        const char* line_end = nl ? nl : end;
        // Убираем '\r' перед '\n' (Windows CRLF в бинарном режиме)
        if (line_end > start && *(line_end - 1) == '\r') --line_end;
        views.emplace_back(start, static_cast<size_t>(line_end - start));
        start = nl ? nl + 1 : end;
    }
    return views;
}