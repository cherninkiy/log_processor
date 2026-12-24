#pragma once

#include <coroutine>
#include <cstddef>
#include <exception>
#include <iterator>
#include <utility>

// ---------------------------------------------------------------------------
// Generator<T> — ленивый корутинный генератор значений (C++20, step6).
//
// Корутина запускается не сразу: initial_suspend() приостанавливает её до
// первого вызова begin()/next(). Каждый co_yield возвращает очередное
// значение и снова приостанавливает корутину — потребитель получает
// элементы по одному, а не целиком в вектор.
//
// В проекте используется для ленивого чтения файла чанками
// (LogReader::readChunks): I/O-блок читается только тогда, когда
// предыдущий уже обработан, что позволяет совмещать чтение и парсинг.
//
// Генератор не копируется, только перемещается; при разрушении
// уничтожает свой coroutine frame.
// ---------------------------------------------------------------------------
template <typename T>
class Generator {
public:
    struct promise_type {
        T value{};                                // последнее выданное значение
        std::exception_ptr exception{nullptr};    // исключение из тела корутины

        Generator get_return_object() noexcept {
            return Generator{std::coroutine_handle<promise_type>::from_promise(*this)};
        }
        std::suspend_always initial_suspend() const noexcept { return {}; }
        std::suspend_always final_suspend() const noexcept { return {}; }

        std::suspend_always yield_value(T v) {
            value = std::move(v);
            return {};
        }
        void return_void() const noexcept {}
        void unhandled_exception() noexcept { exception = std::current_exception(); }
    };

    Generator() noexcept = default;
    explicit Generator(std::coroutine_handle<promise_type> handle) noexcept
        : handle_(handle) {}

    Generator(const Generator&) = delete;
    Generator& operator=(const Generator&) = delete;

    Generator(Generator&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}
    Generator& operator=(Generator&& other) noexcept {
        if (this != &other) {
            destroy();
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }

    ~Generator() { destroy(); }

    // Итератор: operator* возвращает неконстантную ссылку, чтобы потребитель
    // мог переместить значение (например, std::move(*it)) до возобновления
    // корутины. После ++ итератор ссылается уже на следующее значение.
    class iterator {
    public:
        using value_type      = T;
        using reference       = T&;
        using pointer         = T*;
        using difference_type = std::ptrdiff_t;
        using iterator_concept = std::input_iterator_tag;

        iterator() noexcept = default;
        explicit iterator(Generator* gen) noexcept : gen_(gen) {}

        T& operator*() const noexcept { return gen_->handle_.promise().value; }
        T* operator->() const noexcept { return &gen_->handle_.promise().value; }

        iterator& operator++() {
            gen_->resume();
            return *this;
        }
        void operator++(int) { gen_->resume(); }

        bool operator==(std::default_sentinel_t) const noexcept { return !gen_ || gen_->done(); }
        bool operator!=(std::default_sentinel_t s) const noexcept { return !(*this == s); }

    private:
        Generator* gen_ = nullptr;
    };

    iterator begin() {
        resume();          // ленивый старт: тело корутины исполняется до первого co_yield
        return iterator{this};
    }
    std::default_sentinel_t end() noexcept { return std::default_sentinel; }

    // Явный доступ без range-for (для ручного управления шагами).
    bool next() {
        resume();
        return !done();
    }
    T& value() noexcept { return handle_.promise().value; }

private:
    bool done() const noexcept { return !handle_ || handle_.done(); }

    void resume() {
        if (done()) return;
        handle_.resume();
        if (handle_.promise().exception)
            std::rethrow_exception(handle_.promise().exception);
    }

    void destroy() noexcept {
        if (handle_) handle_.destroy();
        handle_ = nullptr;
    }

    std::coroutine_handle<promise_type> handle_{nullptr};
};
