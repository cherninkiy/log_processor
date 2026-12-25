#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "common/coroutine.h"

// Чанк — порция файла, состоящая только из полных строк (заканчивается '\n',
// кроме самого последнего чанка, если файл не завершён переводом строки).
// Границы чанков всегда проходят по символу '\n', поэтому getLineViews()
// разбирает чанк так же, как целый файл.
struct LogChunk {
    std::vector<char> data;   // байты чанка (полные строки)
    size_t number{0};         // порядковый номер чанка (с 0)
};

class LogReader {
public:
    // Размер блока ленивого чтения по умолчанию (16 МиБ).
    static constexpr size_t kDefaultChunkSize = 16u * 1024u * 1024u;

    explicit LogReader(const std::string& filename);

    // Корутинный (step6) API: ленивый генератор чанков.
    // Файл читается блоками по chunk_size байт; каждый вызов next()
    // (итерация range-for) выполняет один read() и возвращает порцию
    // полных строк. Строка, разрезанная границей блока, переносится
    // в следующий чанк — потребитель никогда не видит разорванных строк.
    // Файл открывается лениво, при первом возобновлении корутины.
    Generator<LogChunk> readChunks(size_t chunk_size = kDefaultChunkSize) const;

    // Классический API: читает файл построчно, каждая строка — std::string (копия).
    std::vector<std::string> readAllLines();

    // Chunked API: читает весь файл одним блоком без построчного копирования.
    // readRawBuffer() возвращает сырые байты; время жизни буфера должно
    // превышать время жизни string_view-ов, возвращённых getLineViews().
    std::vector<char> readRawBuffer();

    // Разбивает буфер на строки без аллокации std::string.
    // Возвращает вектор string_view, указывающих прямо в buf.
    // Совместим с parse_log_line(string_view).
    static std::vector<std::string_view> getLineViews(const std::vector<char>& buf);

private:
    std::string filename_;
};