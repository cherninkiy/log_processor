# Log Processor — многопоточный обработчик логов

**Log Processor** - это финальный проект курса **«Многопоточность»** из готовящегося образовательного блока **Expert C++**.  
Блок находится в стадии подготовки к пилотному запуску и пока не опубликован.

Проект представляет собой **эволюционную реализацию** высокопроизводительного обработчика логов Apache Combined Log. Каждая оптимизация (ручные потоки, атомики, пул, корутины) вынесена в отдельную ветку Git, что позволяет наглядно измерить вклад каждого улучшения.

Полная программа блока **Expert C++** охватывает управление памятью, сети, высокопроизводительные вычисления и другие темы — все материалы ориентированы на современный C++ и лучшие индустриальные практики.

## Задача

Разработать программу, обрабатывающую **1 ГБ логов** в формате Apache Combined Log **менее чем за 10 секунд** на 8‑ядерной системе.  
Программа должна собирать статистику:
- общее количество запросов;
- количество уникальных IP‑адресов;
- распределение HTTP‑кодов ответа;
- топ‑10 URL;
- объём переданных данных.

## Эволюционный подход

Проект реализуется поэтапно: каждая оптимизация вынесена в отдельную ветку Git, что позволяет измерить её вклад в производительность.  
Запланированные шаги: последовательная обработка, ручные потоки, атомики и thread‑local, пул потоков, параллельные алгоритмы STL, корутины C++20 для асинхронного ввода‑вывода. Финальная версия объединит лучшие практики и должна уложиться в целевые 10 секунд.

## Структура проекта

```
log_processor/
├── README.md
├── REPORT.md                 # Анализ производительности baseline и прогноз по шагам
├── CMakeLists.txt
├── src/                      # Исходный код
│   ├── main.cpp
│   ├── reader/
│   │   ├── reader.h         # LogReader: readAllLines / readRawBuffer+getLineViews / readChunks (корутина, step6)
│   │   └── reader.cpp
│   ├── parser/
│   │   ├── parser.h
│   │   └── parser.cpp
│   ├── analyzer/
│   │   ├── analyzer.h
│   │   └── analyzer.cpp
│   └── common/
│       ├── stats.h           # LogStats — структура агрегированной статистики
│       ├── stats.cpp
│       ├── scheduler.h       # parallel_for / parallel_for_indexed / parallel_for_pool / parallel_for_par
│       ├── thread_pool.h     # ThreadPool — постоянный пул потоков (step4+)
│       ├── coroutine.h       # Generator<T> — ленивый корутинный генератор (step6+)
│       ├── concurrent_stats.h # TBB concurrent_hash_map вариант (для сравнения)
│       └── timer.h           # RAII-таймер
├── tests/                    # Модульные тесты (GTest)
│   ├── CMakeLists.txt
│   ├── test_parser.cpp
│   ├── test_analyzer.cpp
│   ├── test_reader.cpp
│   ├── test_stats.cpp
│   ├── test_threading.cpp    # Параллельная корректность (step2+)
│   ├── test_atomics.cpp      # thread-local слоты, false sharing, merge (step3+)
│   ├── test_threadpool.cpp   # ThreadPool и parallel_for_pool (step4+)
│   ├── test_par_stl.cpp      # parallel_for_par — std::execution::par (step5+)
│   └── test_coroutines.cpp   # Generator<T> и readChunks — корутинный I/O (step6+)
├── benchmarks/               # Бенчмарки (Google Benchmark)
│   ├── CMakeLists.txt
│   └── benchmark.cpp         # Измеряет парсинг, агрегацию, чтение, полный pipeline
├── data/                     # Тестовые данные (игнорируются git)
│   └── sample.log            # ~10 МБ для быстрого тестирования
├── results/                  # Результаты замеров (генерируются, не в git)
│   └── performance_report.md # Сводный отчёт
└── scripts/                  # Вспомогательные скрипты
    ├── generate_logs.py      # Генератор синтетических логов заданного размера
    ├── run_benchmarks.sh     # Запуск бенчмарков в Linux/WSL, сохранение результатов
    ├── run_benchmarks.ps1    # Запуск бенчмарков в Windows
    ├── generate_report.py    # Построение отчёта по сохранённым результатам
    ├── _parse_results.py     # Вспомогательный парсер всех benchmark.json
    └── _check_latest.py      # Быстрая инспекция последнего benchmark.json
```

---

### Формат входных данных

Apache Combined Log Format — каждая строка имеет вид:

```
127.0.0.1 - frank [10/Oct/2000:13:55:36 -0700] "GET /apache_pb.gif HTTP/1.1" 200 2326 "http://referer.com/" "Mozilla/5.0 ..."
```

Поля: `ip`, `ident`, `user`, `time`, `method`, `url`, `protocol`, `status`, `bytes`, `referer`, `user_agent`.

### Пример вывода программы

```
=== Log Processing Results ===
File:             access.log (1.02 GB)
Total lines:      8 547 231
Parsed OK:        8 543 100
Parse errors:     4 131

Total requests:   8 543 100
Unique IPs:       124 803
Total bytes:      873 041 MB

HTTP status codes:
  200 OK:         7 102 445  (83.1%)
  301 Redirect:     412 008  ( 4.8%)
  404 Not Found:    721 900  ( 8.5%)
  500 Error:        306 747  ( 3.6%)

Top 10 URLs:
  1.  /index.html              —  982 341 hits
  2.  /api/v1/status           —  701 200 hits
  ...

Processing time:  7.43 sec
Throughput:       137 MB/s
```

---

## Требования к реализации

| Требование | Описание |
|---|---|
| **Корутины C++20** | Асинхронное чтение файла через корутину-генератор, не блокирующее потоки обработки |
| **Параллельный парсинг** | `std::execution::par` или пул потоков; файл делится на чанки по границам строк |
| **Отсутствие гонок данных** | Подтверждено ThreadSanitizer (TSAN); `std::atomic` для счётчиков, thread-local буферы для агрегации |
| **Отчёт о производительности** | Автоматически генерируемый отчёт с замерами до/после каждой оптимизации |
| **Качество кода** | Читаемый, документированный код, разбитый на логические модули |

### Критерии оценки

- Время выполнения < 10 секунд на 1 ГБ
- Эффективное использование всех ядер CPU (нет простоя потоков)
- Корректность: нет утечек памяти, нет гонок данных
- Читаемость и поддерживаемость кода
- Полнота тестов и бенчмарков

---

## Идея: эволюция проекта через ветки Git

Проект разрабатывается **поэтапно** — каждая ветка добавляет один новый механизм и позволяет измерить его вклад в производительность. Это превращает разработку в наглядное исследование.

| Ветка | Механизм | Результат |
|---|---|---|
| `step1-sequential` | Последовательное чтение, ручной парсинг (`string_view` + `from_chars`) | Baseline: **13.5 сек** на 1 ГБ (Windows, однопоток) |
| `step2-thread-manual` | `std::thread` + `std::mutex` для агрегации | **9.95 сек** (16 потоков, Windows) — ускорение **1.35×** vs step1 |
| `step3-atomic-fixes` | `alignas(64)` thread-local слоты, merge без mutex после join; chunked reader (`readRawBuffer` + `getLineViews`) | **9.0 с** (Windows, 16 потоков) — bottleneck устранён ✅ |
| `step4-threadpool` | Пул потоков, очередь задач-чанков | **7.97–8.47 с** (Windows, 16 потоков); на Linux пул уступает ручным потокам (6.49 vs 5.75 с) |
| `step5-par-stl` | `std::for_each(std::execution::par, ...)` | **8.06–8.16 с** (Windows) / 6.48–6.52 с (Linux) — на уровне step4, выигрыш в компактности кода |
| `step6-coroutines-io` | Корутины C++20 (`Generator<LogChunk>`), ленивое чтение чанками по 16 МиБ, продюсер + `ThreadPool` | **7.24–7.59 с** (Windows) / **5.67–5.70 с** (Linux) / 7.19–7.57 с (WSL2) — лучший результат на всех платформах |
| `main` | Оптимальная комбинация всех техник | Цель: < 10 сек |

### Шаг 1 — `step1-sequential`
Простейшая реализация: читаем файл строка за строкой (`std::getline`), парсим каждую строку **вручную** (`string_view` + `std::from_chars`), обновляем счётчики. Никакой многопоточности. Служит **baseline** — отправной точкой для сравнения всех последующих шагов.

Особенности реализации:
- `reader.cpp`: `std::ifstream` + `std::getline`, `line.reserve(512)`, strip `\r`
- `parser.cpp`: ручной парсер на `string_view` без `std::regex`; числа через `std::from_chars`; `"-"` для bytes → 0
- `analyzer.cpp`: `accumulate()` заполняет `status_codes`, `ip_counts`, `url_counts`, `total_bytes`
- 5 unit-тестов для `parse_log_line()` — все проходят

Baseline на 1 ГБ (7.1М строк, Windows, однопоток): **13.5 сек**, 0 ошибок парсинга. Для сравнения: вариант с `std::regex` — **40.9 сек** на том же файле.

### Шаг 2 — `step2-thread-manual`
Файл делится на N примерно равных чанков по границам строк (N = число ядер) с помощью вспомогательного шаблона `parallel_for` из `src/common/scheduler.h`. Каждый чанк обрабатывается в отдельном `std::thread`. Результаты агрегируются через `std::mutex` — один `lock_guard` на поток после завершения локальной обработки. Проявляются первые проблемы: последовательное чтение файла в память не параллелится, merge `unordered_map` с 7М ключами дорогой.

Особенности реализации:
- `main.cpp`: `parallel_for(total, n_threads, [&](start, end) { ... })` — управление потоками скрыто за шаблоном
- `common/scheduler.h`: header-only `parallel_for<Worker>`, статическое равномерное разбиение, `thread::join` в конце
- `tests/test_threading.cpp`: 4 теста — параллельный результат = последовательному, edge cases, корректность счётчиков
- Mutex берётся 1 раз на поток (не в hot path)

На 1 ГБ (7.1М строк, Windows, 16 потоков): **9.95 сек**, ускорение **1.35×** vs step1. Узкое место: последовательное чтение (`~3.4 сек`) + merge map; устраняется в step3 через thread-local буферы.

### Шаг 3 — `step3-atomic-fixes`
Вместо `local + mutex.merge` используем подход **shared-nothing**: каждый тред пишет в `slots[tid].stats` без мьютекса и атомиков. `alignas(64)` на `ThreadSlot` гарантирует, что соседние слоты в `vector<ThreadSlot>` не делят кэш-линий (false sharing устранён). После `parallel_for_indexed` главный поток делает N-1 merge без конкуренции.

Дополнительно устраняется главный I/O-bottleneck — 7М аллокаций `std::string` при чтении:
- `reader.cpp`: `readRawBuffer()` — читает 1 ГБ одним `read()` (0.48 с vs 3.33 с на Windows)
- `reader.cpp`: `getLineViews()` — zero-copy разбивка буфера на `string_view` через `memchr` (SIMD в libc), без аллокаций строк
- `main.cpp`: переведён на chunked-путь; `parse_log_line(string_view)` уже совместим

Особенности реализации:
- `main.cpp`: `parallel_for_indexed(total, n, [&](start, end, tid) { ... })` — нет мьютекса в хот пути
- `struct alignas(64) ThreadSlot { LogStats stats; }` — соседние слоты на разных кэш-линиях
- `common/scheduler.h`: добавлен `parallel_for_indexed<Worker>(total, n, worker(start, end, tid))`
- `tests/test_reader.cpp`: +7 тестов для `readRawBuffer` / `getLineViews` (Unix/CRLF/пустой буфер/совпадение с classic)

**Результаты (1 ГБ, 7.1М строк, 16 потоков):**
- Windows: `BM_ProcessFileChunked` = **9.0 с** — быстрее step2 mutex (9.95 с) ✅
- Linux native ext4: `BM_ProcessFileThreaded` = **7.62 с** ✅ (лучший результат этапа)
- Linux `/mnt/` (WSL interop): `BM_ProcessFileChunked` = 12.8 с (в **2.7×** быстрее 31.4 с без chunked)

> **WSL-примечание.** Файл на `/mnt/` проходит через WSL↔NTFS interop-слой. `readAllLines()` давал ~26.5 с реального времени при 5.1 с CPU-времени. Для честных Linux-цифр: `cp /mnt/d/.../access.log ~/access.log`.

### Шаг 4 — `step4-threadpool`
Вместо создания N потоков под каждый файл — **постоянный пул потоков**. Чанки ставятся в очередь задач (`std::queue` + condvar). Потоки берут задачи по мере готовности. Снижаются накладные расходы на `thread::join`, улучшается балансировка при неравных чанках.

Особенности реализации:
- `common/thread_pool.h`: класс `ThreadPool` — header-only, постоянные рабочие потоки, шаблонный `enqueue()` с `std::future`, `enqueue_detach()` для void-задач, `wait_all()` через condition_variable + атомарный счётчик активных задач
- `common/scheduler.h`: добавлен `parallel_for_pool<Worker>(pool, total, n_threads, worker)` — статическое разбиение через ThreadPool, интерфейс совместим с `parallel_for_indexed`
- `main.cpp`: `parallel_for_indexed` заменён на `parallel_for_pool`, `ThreadPool` создаётся один раз на время обработки; число потоков валидируется (0 или нечисловое значение → ошибка)
- `ThreadPool(0)` бросает `std::invalid_argument`
- `tests/test_threadpool.cpp`: 14 тестов — базовое выполнение, 1 поток, повторный enqueue, future-возврат, parallel_for_pool vs sequential (4/1/8 потоков), валидация 0 потоков, `wait_all` без задач, стресс-тесты (5000 задач × 5 раундов, смешанный `enqueue`/`enqueue_detach`, несколько потоков-продюсеров), `enqueue` после `stop()` бросает исключение, `stop()` дожидается уже поставленных задач
- `benchmarks/benchmark.cpp`: добавлен `BM_ProcessFileThreadPool`
- CI (`.github/workflows/ci.yml`): добавлен job `tsan` — Ubuntu, Debug + `-DUSE_TSAN=ON`, прогон всех тестов под ThreadSanitizer

**Исправленная гонка (фикс step4).** В ранней версии `active_tasks_` инкрементировался *после* публикации задачи в очередь и вне мьютекса: воркер мог успеть взять задачу, выполнить её и декрементировать счётчик раньше инкремента → `size_t` уходил в `SIZE_MAX`, и `wait_all()` зависал. Теперь инкремент выполняется под `queue_mutex_` до `emplace` задачи, декремент — тоже под `queue_mutex_`, а `wait_all()` проверяет предикат под тем же мьютексом, что исключает потерянное пробуждение (`cv_all_.notify_all()`).

**Результаты (1 ГБ / 7.1М строк, 16 потоков, release, 2026-12-23, по 2 прогона на платформу):**

| Benchmark | Windows (g++ 15.2) | Linux native ext4 (g++ 13.3) | WSL2, Ubuntu 22.04, ext4 в VHDX (g++ 11.4) |
|---|---:|---:|---:|
| BM_ProcessFile (однопоток) | 11.72–11.75 с | 7.06–7.07 с | 8.49–9.55 с |
| BM_ReadFile (`getline`) | 3.15 с | 1.74 с | 2.84–4.07 с |
| BM_ReadFileRaw | 0.33 с | 0.23 с | 0.58–0.66 с |
| BM_ProcessFileThreaded (step2) | 9.16–9.18 с | **5.75–5.82 с** | 7.98–8.20 с |
| BM_ProcessFileChunked (step3) | 8.09–8.10 с | 6.22–6.23 с | 8.65–8.73 с |
| **BM_ProcessFileThreadPool (step4)** | **7.97–8.47 с** | 6.49–6.53 с | 9.08–9.26 с |
| BM_ProcessFileAtomicLocal (step3, `readAllLines`) | 10.83–10.97 с | 7.17–7.26 с | 10.78–11.74 с |
| BM_ProcessFileConcurrentTBB | 12.90–12.99 с | 7.73–7.77 с | 11.67–11.82 с |
| BM_ParseLine / BM_Accumulate | 498–502 нс / 483–491 нс | 206–211 нс / 445–448 нс | 196–197 нс / 527–529 нс |

Выводы:
- **Windows:** пул — лучший результат шага (**7.97 с**), но разница с `Chunked` (8.10 с) в пределах разброса между прогонами (второй прогон пула — 8.47 с). Цель < 10 с выполнена.
- **Linux native ext4:** пул (6.49 с) **уступает** и `Threaded` с ручными потоками (5.75 с), и `Chunked` (6.22 с): при статическом разбиении на 16 чанков накладные расходы очереди/condvar пула сопоставимы со стоимостью создания 16 потоков, а финальный merge `unordered_map` (7.1М ключей) остаётся последовательным.
- **WSL2 (Ubuntu 22.04, g++ 11.4, файл на ext4 внутри VHDX):** пул 9.08–9.26 с — медленнее нативного Linux (6.49 с): сказываются виртуализация I/O (`ReadFile` 2.84–4.07 с против 1.74 с), более старый g++ 11.4 и накладные расходы WSL2 VM; заметен и разброс между двумя прогонами (`ReadFile` 4.07 → 2.84 с — прогрев кэша VHDX).
- **Остаточный bottleneck на всех платформах** — последовательный merge 16 локальных `LogStats`: `AtomicLocal` (7.17 с) и `Chunked` (6.22 с) используют одинаковый `readAllLines`/`readRawBuffer`, но платят за merge в главном потоке.

### Шаг 5 — `step5-par-stl`
Ручное управление потоками заменено на параллельный алгоритм STL: `std::for_each(std::execution::par, chunks.begin(), chunks.end(), ...)` по вектору чанков. В `main.cpp` больше нет ни `ThreadPool`, ни `std::thread` — код обработки стал заметно компактнее.

Особенности реализации:
- `common/scheduler.h`: `parallel_for_par<Worker>(total, n_threads, worker)` — строит `vector<Chunk>` со статическим разбиением (как в `parallel_for_indexed`), затем `std::for_each(std::execution::par, ...)`; интерфейс совместим с `parallel_for_indexed` / `parallel_for_pool`
- бэкенд PSTL — Intel TBB: CMake линкует `TBB::tbb` и определяет `HAVE_TBB` для `log_processor`, тестов и бенчмарка; если TBB не найден, `parallel_for_par` деградирует до `parallel_for_indexed` (`std::thread`), и сборка остаётся рабочей
- под ThreadSanitizer (`-DUSE_TSAN=ON`) TBB принудительно отключается (`TBB_FOUND FALSE` в корневом `CMakeLists.txt`): TBB не инструментирован под TSan и его внутренности (`tbb::detail::d1::start_for`, `check_being_stolen`) дают ложные data race, из-за которых падал CI-job `tsan` на `test_par_stl`; в TSAN-сборке используется fallback `parallel_for_indexed` (`std::thread`), который TSan видит корректно
- `main.cpp`: `parallel_for_pool` заменён на `parallel_for_par`; `ThreadPool` из `main.cpp` убран (остаётся в `common/thread_pool.h` для шага 4 и тестов)
- `tests/test_par_stl.cpp`: 7 тестов — par = sequential (4/1/8 потоков), пустой вход, 0 потоков, чанки не пересекаются и покрывают весь диапазон, подсчёт ошибок парсинга
- `benchmarks/benchmark.cpp`: добавлен `BM_ProcessFileParStl`

**Результаты (1 ГБ / 7.1М строк, 16 потоков, release, 2026-12-23, по 2 прогона на платформу):**

| Benchmark | Windows (g++ 15.2) | Linux native ext4 (g++ 13.3) | WSL2, Ubuntu 22.04, ext4 в VHDX (g++ 11.4) |
|---|---:|---:|---:|
| BM_ProcessFile (однопоток) | 11.48–11.53 с | 7.03–7.04 с | 8.79–9.28 с |
| BM_ReadFile (`getline`) | 3.11–3.12 с | 1.82–1.83 с | 2.90–4.20 с |
| BM_ReadFileRaw | 0.33 с | 0.23 с | 0.57–0.58 с |
| BM_ProcessFileThreaded (step2) | 9.12–9.16 с | **5.81–5.84 с** | 7.91–8.10 с |
| BM_ProcessFileChunked (step3) | 7.94–8.02 с | 6.24–6.27 с | 8.43–8.54 с |
| BM_ProcessFileThreadPool (step4) | 7.97–8.00 с | 6.52–6.59 с | 8.69–8.74 с |
| **BM_ProcessFileParStl (step5)** | 8.06–8.16 с | 6.48–6.52 с | 8.83–9.06 с |
| BM_ParseLine / BM_Accumulate | 414–419 нс / 486–487 нс | 198–205 нс / 435–440 нс | 203–206 нс / 545–549 нс |

Выводы:
- `BM_ProcessFileParStl` ≈ `BM_ProcessFileThreadPool` на всех платформах (разница 0.0–0.2 с, в пределах шума), но на ~0.1–0.4 с медленнее `Chunked` и на ~12% медленнее `Threaded` (Linux).
- Эффект шага — **компактность кода** (в `main.cpp` нет ни пула, ни `std::thread`), а не скорость: планировщик TBB добавляет собственные накладные расходы.
- Цель < 10 с выполнена на всех платформах.
- Повторяемость: Linux и Windows — разброс между прогонами < 1.5%; WSL — `ReadFile` 4.20 → 2.90 с (прогрев VHDX-кэша).

### Шаг 6 — `step6-coroutines-io`
Корутинный **ленивый** ридер: файл больше не читается целиком в память (`readRawBuffer`), а отдаётся чанками через корутину C++20 `Generator<LogChunk>` (`co_yield` + `promise_type` + `suspend_always`). Продюсер (главный поток) возобновляет генератор — один `read()` на чанк 16 МиБ — и сразу ставит чанк задачей в `ThreadPool`; воркеры парсят уже прочитанные чанки, пока продюсер читает следующий. **I/O и CPU перекрываются.**

Особенности реализации:
- `common/coroutine.h`: `Generator<T>` — минимальный корутинный генератор: `promise_type` с `initial_suspend`/`final_suspend` = `std::suspend_always` (ленивый старт), `yield_value`, проброс исключений из тела корутины, input-итератор для range-for, `next()`/`value()` для ручного управления; move-only, при разрушении уничтожает coroutine frame
- `reader/reader.h`, `reader/reader.cpp`: `LogReader::readChunks(chunk_size = 16 МиБ)` — корутина: читает блоки `ifstream::read()`, ищет последний `'\n'` в блоке (обратный проход — обычно ~170 байт) и `co_yield`-ит `LogChunk{data, number}` только из **полных строк**; хвост без `'\n'` переносится в следующий чанк (строка, разрезанная границей блока, склеивается; строка длиннее блока копится до `'\n'`); последняя строка без завершающего `'\n'` отдаётся отдельным чанком; файл открывается лениво — при первом возобновлении
- `main.cpp`: цикл `for (auto& chunk : reader.readChunks())` — продюсер; слот на каждый чанк (`alignas(64)`, shared-nothing), данные чанка передаются задаче через `shared_ptr<vector<char>>` и освобождаются сразу после разбора; после цикла `pool.wait_all()` и последовательный merge слотов
- `tests/test_coroutines.cpp`: 13 тестов — ленивость `Generator` (тело не исполняется до `begin()`), порядок значений, проброс исключений, пустой диапазон; `readChunks` = `readAllLines` при малом размере блока, границы чанков не рвут строки и нумеруются с 0, строка длиннее блока, файл без финального `'\n'`, пустой и отсутствующий файл, `chunk_size=0` → размер по умолчанию, CRLF; пайплайн «генератор + `ThreadPool`» даёт те же `LogStats`, что последовательный проход
- `benchmarks/benchmark.cpp`: добавлен `BM_ProcessFileCoroutines`

**Результаты (1 ГБ / 7.1М строк, 16 потоков, release, 2026-12-25, по 2 прогона на платформу):**

| Benchmark | Windows (g++ 15.2) | Linux native ext4 (g++ 13.3) | WSL2, Ubuntu 22.04, ext4 в VHDX (g++ 11.4) |
|---|---:|---:|---:|
| BM_ProcessFile (однопоток) | 11.35–11.46 с | 7.05–7.09 с | 8.96–9.54 с |
| BM_ReadFile (`getline`) | 3.08–3.09 с | 1.74–1.76 с | 2.24–4.18 с |
| BM_ReadFileRaw | 0.33 с | 0.23 с | 0.57–0.64 с |
| BM_ProcessFileThreaded (step2) | 9.10–9.13 с | 5.77–5.80 с | 7.83–8.58 с |
| BM_ProcessFileChunked (step3) | 8.06–8.19 с | 6.22–6.26 с | 8.49–8.59 с |
| BM_ProcessFileThreadPool (step4) | 7.98–8.22 с | 6.48–6.52 с | 8.93–9.03 с |
| BM_ProcessFileParStl (step5) | 8.13–8.39 с | 6.50–6.52 с | 8.91–8.94 с |
| **BM_ProcessFileCoroutines (step6)** | **7.24–7.59 с** | **5.67–5.70 с** | **7.19–7.57 с** |
| BM_ProcessFileAtomicLocal | 10.42–10.79 с | 7.20–7.24 с | 11.38–11.61 с |
| BM_ProcessFileConcurrentTBB | 12.60–12.73 с | 7.72–7.78 с | 11.41–11.87 с |
| BM_ParseLine / BM_Accumulate | 403–407 нс / 495–504 нс | 224–225 нс / 436–441 нс | 202–204 нс / 542–543 нс |

Выводы:
- **step6 — лучший результат на всех трёх платформах**: Windows 7.24–7.59 с (vs 7.98–8.22 с у step4/step5), Linux **5.67–5.70 с** (vs 6.48–6.52 с), WSL2 7.19–7.57 с (vs 8.93–9.03 с). На Linux корутинный пайплайн обгоняет даже `Threaded` (5.77–5.80 с) — единственный шаг, который это сделал.
- Прирост дают два фактора: (1) **совмещение I/O и парсинга** — продюсер читает чанк N+1, пока воркеры парсят N (в step1–step5 весь гигабайт читался в `buf` до старта обработки); (2) **более мелкое динамическое разбиение** — 64 чанка по 16 МиБ вместо 16 статических, воркеры не простаивают на «хвостах».
- Память: корутина не держит файл целиком — живут только чанки «в полёте» (буфер освобождается сразу после разбора задачи).
- Ограничение то же, что и в step4/step5: последовательный merge локальных `LogStats` после `wait_all()`; на Linux он теперь главный кандидат на оптимизацию.

### Финальная ветка — `main` (`final`)
Объединяет лучшие практики всех шагов: корутина для I/O (`Generator<LogChunk>` + `ThreadPool`) + `alignas(64)` thread-local слоты для агрегации + `string_view`/`from_chars` парсер. В `main` влита ветка `step6-coroutines-io`; полная проверка TSAN (CI-job `tsan`), генерация отчёта.

**Финальный прогон (1 ГБ / 7.1М строк, 16 потоков, release, коммит `935ef9e`, 2026-12-25, по 2 прогона на платформу, после перезагрузки без фоновых приложений):**

| Benchmark | Windows (g++ 15.2) | Linux native ext4 (g++ 13.3) | WSL2, Ubuntu 22.04, ext4 в VHDX (g++ 11.4) |
|---|---:|---:|---:|
| BM_ProcessFile (однопоток) | 11.40–11.44 с | 7.07–7.12 с | 8.62–9.18 с |
| BM_ReadFile (`getline`) | 3.11–3.13 с | 1.82 с | 2.22–3.83 с |
| BM_ReadFileRaw | 0.32–0.33 с | 0.24 с | 0.57–0.80 с |
| BM_ProcessFileThreaded (step2) | 9.05–9.14 с | 5.79–5.79 с | 7.27–7.77 с |
| BM_ProcessFileChunked (step3) | 8.05–8.35 с | 6.29–6.29 с | 8.18–8.54 с |
| BM_ProcessFileThreadPool (step4) | 7.96–8.44 с | 6.62–6.63 с | 8.25–8.52 с |
| BM_ProcessFileParStl (step5) | 8.18–8.55 с | 6.62–6.62 с | 8.57–8.67 с |
| **BM_ProcessFileCoroutines (`main`)** | **7.30–7.31 с** | **5.66–5.69 с** | **7.02–7.10 с** |
| BM_ProcessFileAtomicLocal | 10.75–10.81 с | 7.24–7.29 с | 10.48–10.74 с |
| BM_ProcessFileConcurrentTBB | 12.92–12.94 с | 7.78–7.80 с | 10.93–11.55 с |
| BM_ParseLine / BM_Accumulate | 407–411 нс / 436–493 нс | 225–227 нс / 443–444 нс | 188 нс / 485–499 нс |

Итог: **`main` (`final`) — 7.30–7.31 с (Windows), 5.66–5.69 с (Linux ext4), 7.02–7.10 с (WSL2)** — лучший и самый стабильный результат на всех платформах (разброс между прогонами ~0.1–0.3 %), цель < 10 с выполнена с запасом; на Linux пайплайн быстрее даже ручных потоков step2 (5.79 с).

---

## Сборка

```bash
git clone <url>
cd log_processor
mkdir build && cd build

# Release (для замеров)
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j

# Debug + ThreadSanitizer (для проверки корректности)
cmake .. -DCMAKE_BUILD_TYPE=Debug -DUSE_TSAN=ON
cmake --build .

# С тестами и бенчмарками
cmake .. -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=ON -DBUILD_BENCHMARKS=ON
cmake --build . -j
```

## Запуск

```bash
# Генерация тестового файла (Python 3)
python3 scripts/generate_logs.py --size-gb 1 --output data/test_1gb.log

# Обработка файла лога (для Windows запускать с powershell ...)
./build/${PLATFORM}/src/log_processor /path/to/access.log

# Запуск бенчмарков (для Windows запускать с powershell ...)
./build/${PLATFORM}/benchmarks/log_benchmark

# Запуск тестов (для Windows запускать с powershell ...)
ctest --test-dir ./build/${PLATFORM}/tests

# Запуск бенчмарков с сохранением результатов (Linux/WSL)
./scripts/run_benchmarks.sh

# Запуск бенчмарков в Windows (PowerShell)
.\scripts\run_benchmarks.ps1

# Генерация сводного отчёта по всем сохранённым замерам
python3 scripts/generate_report.py

```

---

## Производительность

Замеры проводятся автоматически с помощью скриптов `run_benchmarks.sh` (Linux/WSL) и `run_benchmarks.ps1` (Windows). Каждый запуск сохраняет результаты в папку `results/<имя_ветки>/` в двух файлах:
- `<timestamp>_benchmark.json` — результаты бенчмарков в формате JSON (Google Benchmark).
- `<timestamp>_info.txt` — информация об окружении: ветка, дата, тестовый файл, версия компилятора, хэш коммита.

После серии замеров на разных ветках можно сгенерировать сводный отчёт в формате Markdown:

```bash
python scripts/generate_report.py
```

Отчёт будет сохранён в `results/performance_report.md` и содержит таблицы со временем выполнения каждого бенчмарка для всех запусков, а также контекстную информацию.

Включённые метрики:

- Время обработки (реальное и процессорное) для каждого бенчмарка.

- Тестовая среда: CPU, ОС, версия компилятора, флаги оптимизации (из `info.txt`).

- Количество строк в тестовом файле и доля успешно распарсенных (из бенчмарка `BM_ProcessFile`).

Кроме того, при необходимости можно запустить обработчик лога вручную — он выводит в stdout детальную статистику по файлу (количество строк, уникальных IP, HTTP-коды, топ URL, суммарный объём трафика).

### Анализ производительности

Файл `REPORT.md` в корне проекта содержит:
- сводные таблицы release-замеров по платформам (Windows / Linux / WSL);
- анализ каждого бенчмарка с экстраполяцией на 1 ГБ;
- таблицу узких мест и способов их устранения;
- фактические результаты по каждому шагу эволюции (step1–step6) на 1 ГБ.

> `results/performance_report.md` генерируется автоматически скриптом `generate_report.py` и не предназначен для ручного редактирования.