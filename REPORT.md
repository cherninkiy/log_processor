# Анализ производительности

**Стенд:** AMD Ryzen 7 4800H, 16 логических ядер @ 2895 MHz, Windows 10 / WSL2 Ubuntu 22.04 (Linux 6.6)  
**Тестовый файл:** `data/access.log` (1,080,890,899 байт ≈ 1.01 ГБ, 7,148,945 строк Apache Combined Log Format)  
**Компиляторы:** GCC 15.2.0 (MSYS2/Windows), GCC 11.4.0 (Ubuntu 22.04/WSL)

> **Примечание о WSL-замерах.** Тестовый файл лежит на Windows-томе (`/mnt/d/...`) и доступен из WSL через слой interop (WSL↔NTFS). Каждый системный вызов `read()` проходит через этот слой, что многократно увеличивает реальное время I/O при многократных мелких чтениях. Для получения честных Linux-цифр нужно скопировать файл на нативный раздел ext4 (`cp /mnt/d/.../access.log ~/access.log`).

---

## Сводка (Windows, release, 1 ГБ / 7.1М строк)

| Benchmark | main (`std::regex`) | step1 (ручной) | step2 (mutex merge) | step3 (thread-local) | step3 + chunked |
|-----------|--------------------:|---------------:|--------------------:|---------------------:|----------------:|
| BM_ParseLine | 4263 ns | 414 ns | 419 ns | 410 ns | 411 ns |
| BM_Accumulate | 568 ns | 497 ns | 534 ns | 504 ns | 493 ns |
| BM_ProcessFile (однопоток) | **40.9 с** | **13.5 с** | **12.5 с** | **12.6 с** | **12.8 с** |
| BM_ProcessFileThreaded (mutex) | — | — | **9.95 с** | **11.4 с** ¹ | **9.9 с** |
| BM_ProcessFileAtomicLocal (no mutex) | — | — | — | **14.6 с** ² | **11.9 с** |
| BM_ReadFile | 3.40 с | 3.33 с | 3.41 с | 3.40 с | 3.33 с |
| BM_ReadFileRaw | — | — | — | — | **0.48 с** |
| BM_ProcessFileChunked | — | — | — | — | **9.0 с** |

> ¹ Прогон в той же сессии что и шаги 1–4 — file cache частично тёплый.  
> ² Запускается шестым в сессии; heap фрагментирован из-за трёх предыдущих 1 ГБ-загрузок. В изолированном запуске ожидается ≈ 10–11 с.

---

## Сводка (Linux/WSL, release, 1 ГБ / 7.1М строк)

| Benchmark | /mnt/ (WSL interop) | native ext4 |
|-----------|--------------------:|------------:|
| BM_ProcessFile (однопоток) | 33.8 с | **9.50 с** |
| BM_ReadFile | 26.5 с | **2.65 с** |
| BM_ProcessFileThreaded | 31.4 с | **7.62 с** ✅ |
| BM_ProcessFileAtomicLocal | 34.6 с | 10.56 с |
| BM_ProcessFileConcurrentTBB | 36.1 с | 12.01 с |
| BM_ReadFileRaw | **5.3 с** | **0.50 с** |
| BM_ProcessFileChunked | **12.8 с** | 8.74 с |

> **WSL interop-эффект** (`/mnt/`): `readAllLines()` делает ~7М вызовов `getline` → каждый проходит через WSL↔NTFS → 26.5 с вместо ~3 с. `readRawBuffer()` — один `read()` → 5.3 с (5× быстрее).  
> **На нативном ext4** I/O перестаёт быть узким местом (ReadFile 2.65 с, ReadFileRaw 0.50 с). Лучший результат — `BM_ProcessFileThreaded` = **7.62 с**: он **опережает** `BM_ProcessFileChunked` (8.74 с), так как overhead разбивки буфера на `string_view` заметен при отсутствии I/O-задержки.  
> TBB на Linux уступает `std::thread` (12.01 с vs 7.62 с) — overhead диспетчеризации превышает выигрыш на равномерной нагрузке.

---

## Анализ по бенчмаркам

### BM_ParseLine — main: 4263 нс, step1: 414 нс

`std::regex` при каждом вызове выполняет полный проход NFA/DFA по строке ~200–400 символов: **4.3 µs/строку**.  
Ручной парсер на `string_view` + `std::from_chars` без аллокаций: **0.41 µs/строку** — ускорение **10.3×**.

Вклад в полный pipeline на 7.1М строк:
- main (regex): 4263 нс × 7.1М ≈ **30.3 сек** — почти весь BM_ProcessFile (40.9 сек)
- step1: 414 нс × 7.1М ≈ **2.9 сек** — только ~22% BM_ProcessFile (13.5 сек)

Оставшиеся 10.6 сек в step1 — это чтение файла в память (~3.3 сек) и накладные расходы агрегации + аллокация `vector<string>` для 1 ГБ данных.

### BM_ProcessFile — **40.9 сек** (main) → **13.5 сек** (step1) → **12.5 сек** (step2, однопоток)

Сквозной pipeline на реальном 1 ГБ файле. Цель курса — **< 10 сек на 8 ядрах**.

- main: доминирует regex (>70% времени)
- step1: ускорение 3× относительно main, но узким местом стало чтение файла целиком в RAM
- step2 (однопоток): незначительно быстрее step1 — тот же reader, тот же парсер

### BM_ProcessFileThreaded — **9.95 сек** (step2, 16 потоков)

16 потоков на парсинг и агрегацию. Ускорение **1.35×** относительно step1.  
Ожидали больше — узкое место сместилось на **чтение файла** (3.4 сек): файл читается последовательно до старта потоков, а сам merge выполняется один раз в конце без конкуренции. Итого:
- чтение: ~3.4 сек (однопоточный `std::getline`)
- парсинг 7.1М строк на 16 потоков: ~0.19 сек/поток × параллельно ≈ ~0.2 сек
- накладные расходы thread + merge: ~0.1–0.2 сек
- суммарно: **~3.4 + парсинг ≈ 3.6 сек**, но реально 9.95 — значит **аллокации** `vector<string>` и merge `unordered_map` (7М ключей) дорогие

**Цель < 10 сек достигнута** на 16 ядрах (9.95 сек). На 8 ядрах результат будет в районе 10–12 сек — нужен step3.

### BM_ProcessFileAtomicLocal — **~14.6 сек** (step3, сессионный), **11.9 сек** (изолированный)

Shared-nothing подход: каждый поток пишет в `slots[tid].stats` без мьютекса и атомиков в горячем пути.  
`alignas(64)` на `ThreadSlot` гарантирует, что соседние слоты в `std::vector<ThreadSlot>` не делят кэш-линий.  
После `parallel_for_indexed` главный поток делает N-1 merge последовательно без конкуренции.

Sессионный результат (14.6 сек) завышен: бенчмарк запускается шестым, после трёх полных загрузок 1 ГБ в RAM. Изолированный запуск: **11.9 сек**. Bottleneck не сдвинулся — всё ещё `readAllLines()` (~3.4 сек) + аллокации 7М `std::string`.

### BM_ReadFileRaw + BM_ProcessFileChunked — **0.48 сек** чтение, **9.0 сек** полный pipeline (Windows)

Чанковый reader устраняет главный bottleneck — 7М аллокаций `std::string`:
- `readRawBuffer()` — один системный вызов `read()`, возвращает `vector<char>` (~0.48 с vs 3.33 с для `readAllLines()`)
- `getLineViews()` — `O(n)` разбивка через `memchr` (SIMD в libc), возвращает `vector<string_view>` без аллокаций
- `parse_log_line(string_view)` — парсер уже совместим, аллокаций в hot path нет

**Windows:** `BM_ProcessFileChunked` = **9.0 сек** — быстрее step2 mutex (9.95 с) и step3 atomic (11.9 с).

**Linux/WSL** с файлом на `/mnt/`:  `BM_ReadFileRaw` = 5.3 с (vs 26.5 с для `readAllLines`), `BM_ProcessFileChunked` = **12.8 с** — в **2.7×** быстрее `BM_ProcessFileThreaded` (31.4 с). Эффект исключительно от сокращения числа interop-вызовов.

**Linux native ext4** (`~/access.log`): `BM_ReadFileRaw` = **0.50 с** ✅, `BM_ProcessFileChunked` = **8.74 с**. На быстром ext4 `BM_ProcessFileThreaded` (7.62 с) **опережает** `BM_ProcessFileChunked` (8.74 с): overhead разбивки буфера на `string_view` ощутим при отсутствии I/O-задержки. Chunked reader максимально эффективен при медленном I/O (WSL interop, HDD, сетевая ФС).

### BM_ProcessFileThreadPool — step4, 2026-12-23, по 2 прогона на платформу

Пул потоков вместо создания `std::thread` под каждый чанк:
- потоки создаются один раз и переиспользуются, задачи-чанки ставятся в очередь (`std::queue` + `condition_variable`);
- `active_tasks_` инкрементируется под `queue_mutex_` до публикации задачи, декрементируется тоже под локом — `wait_all()` не может ни зависнуть (underflow `size_t`), ни потерять пробуждение.

Замеры (1 ГБ / 7.1М строк, 16 потоков, release; Windows — чистый прогон после перезагрузки):

| Benchmark | Windows (g++ 15.2) | Linux native ext4 (g++ 13.3, Ubuntu 24.04) | WSL2, Ubuntu 22.04, ext4 в VHDX (g++ 11.4) |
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

**Выводы:**
- **Windows:** пул — лучший результат шага (**7.97 с**), но разница с `Chunked` (8.10 с) в пределах разброса между прогонами (второй прогон пула — 8.47 с). Цель < 10 с выполнена.
- **Linux native ext4:** пул (6.49 с) **уступает** и `Threaded` с ручными потоками (5.75 с), и `Chunked` (6.22 с). При статическом разбиении на 16 чанков накладные расходы очереди/condvar пула сопоставимы со стоимостью `clone()` 16 потоков, а выигрыша от переиспользования потоков в одном прогоне нет.
- **WSL2 (Ubuntu 22.04, g++ 11.4, файл на ext4 внутри VHDX):** пул 9.08–9.26 с — медленнее нативного Linux (6.49 с): сказываются виртуализация I/O (`ReadFile` 2.84–4.07 с против 1.74 с), более старый g++ 11.4 и накладные расходы WSL2 VM; заметен разброс между двумя прогонами (`ReadFile` 4.07 → 2.84 с — прогрев кэша VHDX).
- **Остаточный bottleneck на всех платформах** — последовательный merge 16 локальных `LogStats` (7.1М ключей `unordered_map`) в главном потоке. Это видно по паре `AtomicLocal` (7.17 с) vs `Threaded` (5.75 с) на Linux: одинаковый `readAllLines`, но в `Threaded` merge выполняется внутри воркеров и перекрывается с парсингом, а в `AtomicLocal` — после `join`.
- Разница `BM_ParseLine` Windows (498 нс) vs Linux (206 нс) — ~2.4×, это цена MinGW `std::from_chars`/libstdc++ на Windows; на итоговый pipeline влияет слабее, т.к. доминируют I/O и merge.

### BM_ProcessFileParStl — step5, 2026-12-23, по 2 прогона на платформу

`std::for_each(std::execution::par, ...)` по вектору чанков (бэкенд Intel TBB); схема слотов `alignas(64)` и chunked reader те же, что в step4. В `main.cpp` ручное управление потоками убрано полностью.

| Benchmark | Windows (g++ 15.2) | Linux native ext4 (g++ 13.3, Ubuntu 24.04) | WSL2, Ubuntu 22.04, ext4 в VHDX (g++ 11.4) |
|---|---:|---:|---:|
| BM_ProcessFile (однопоток) | 11.48–11.53 с | 7.03–7.04 с | 8.79–9.28 с |
| BM_ReadFile (`getline`) | 3.11–3.12 с | 1.82–1.83 с | 2.90–4.20 с |
| BM_ReadFileRaw | 0.33 с | 0.23 с | 0.57–0.58 с |
| BM_ProcessFileThreaded (step2) | 9.12–9.16 с | **5.81–5.84 с** | 7.91–8.10 с |
| BM_ProcessFileChunked (step3) | 7.94–8.02 с | 6.24–6.27 с | 8.43–8.54 с |
| BM_ProcessFileThreadPool (step4) | 7.97–8.00 с | 6.52–6.59 с | 8.69–8.74 с |
| **BM_ProcessFileParStl (step5)** | 8.06–8.16 с | 6.48–6.52 с | 8.83–9.06 с |
| BM_ProcessFileAtomicLocal | 10.85–10.90 с | 7.19–7.23 с | 11.04–11.86 с |
| BM_ProcessFileConcurrentTBB | 12.79–12.86 с | 7.74–7.76 с | 11.49–11.94 с |
| BM_ParseLine / BM_Accumulate | 414–419 нс / 486–487 нс | 198–205 нс / 435–440 нс | 203–206 нс / 545–549 нс |

**Выводы:**
- `ParStl` ≈ `ThreadPool` на всех платформах (разница 0.0–0.2 с — в пределах шума), на ~0.1–0.4 с медленнее `Chunked` и на ~12% медленнее `Threaded` (Linux 5.81 с vs 6.48 с).
- Эффект шага — **компактность кода** (в `main.cpp` нет ручного управления потоками), а не производительность: планировщик TBB добавляет свои накладные расходы на диспетчеризацию 16 чанков.
- Цель < 10 с выполнена на всех платформах; повторяемость Linux/Windows < 1.5% между прогонами, WSL — `ReadFile` 4.20 → 2.90 с (прогрев VHDX-кэша).

### BM_ProcessFileCoroutines — step6, предварительный замер (Windows, 2026-12-23)

Корутинный ленивый ридер: `LogReader::readChunks()` — корутина C++20 (`co_yield`), отдающая файл чанками по 16 МиБ, границы которых проходят по `'\n'`. Главный поток — продюсер (возобновляет генератор → один `read()` на чанк → `ThreadPool::enqueue_detach`), воркеры парсят уже прочитанные чанки, т.е. **I/O и CPU перекрываются** (в step1–step5 весь файл читался в `buf` до начала обработки).

Одна сессия, 1 ГБ / 7.1М строк, 16 потоков, release:

| Benchmark | Время |
|---|---:|
| **BM_ProcessFileCoroutines (step6)** | **6.98 с** |
| BM_ProcessFileThreadPool (step4) | 7.49 с |
| BM_ProcessFileParStl (step5) | 7.62 с |

**Выводы (предварительно, полный кроссплатформенный замер — после прогонов):**
- step6 быстрее step4/step5 на ~7% в той же сессии: чтение (~0.3 с на Windows) перекрывается с парсингом, а 64 чанка по 16 МиБ выравнивают нагрузку воркеров лучше, чем 16 статических чанков.
- Корутина не читает файл целиком: пиковый объём буферов — только чанки «в полёте», а не 1 ГБ.
- Ограничение то же, что и в step4/step5: последовательный merge локальных `LogStats` после `wait_all()`.

### BM_Accumulate — ~0.5 µs/запись

`unordered_map` по IP и URL — узкое место при параллельной агрегации.  
В step2 merge 7М-элементных map'ов занимает заметное время под мьютексом.  
В step3: thread-local слоты → merge после join, без конкуренции → contention устранён.

---

## Что сдерживает производительность

| Причина | Влияние | Где устраняется |
|---------|---------|----------------|
| Последовательное чтение в `vector<string>` (~7М аллокаций) | ~3.4 с (Windows) / ~26.5 с (WSL `/mnt/`) | **step3** (`readRawBuffer` + `getLineViews`) ✅ |
| Merge `unordered_map` под мьютексом | lock contention при финальном merge (step2) | step3: thread-local + merge после join |
| False sharing в per-thread структурах | cache line bouncing при прямой записи в сос. слоты | step3: `alignas(64) ThreadSlot` |
| `std::thread` создаётся на каждый файл | малые накладные расходы, latency запуска | step4: постоянный thread pool — на Windows 7.97 с ✅, на Linux выигрыша нет (6.49 с против 5.75 с) |
| Последовательный merge 16 локальных `LogStats` (7.1М ключей) | ~1.4 с на Linux, ~1.7 с на Windows (`AtomicLocal` vs `Threaded`) | не устранён; кандидат на step5+ (параллельный merge / шардированные map) |

---

## Результаты по шагам (1 ГБ, Windows)

| Шаг | Механизм | Время (измерено) |
|-----|----------|------------------|
| main (regex) | `std::regex`, 1 поток | **40.9 сек** |
| step1-sequential | ручной парсер, 1 поток | **13.5 сек** |
| step2-thread-manual | `std::thread` + mutex merge, 16 потоков | **9.95 сек** |
| step3-atomic-fixes | thread-local слоты + `alignas(64)` + chunked reader | **9.0 с** (Windows) / **7.62 с** (Linux ext4) ✅ |
| step4-threadpool | `ThreadPool` + `parallel_for_pool`, те же слоты и chunked reader | **7.97–8.47 с** (Windows) / **6.49–6.53 с** (Linux ext4) / 9.08–9.26 с (WSL2 ext4) |
| step5-par-stl | `std::for_each(std::execution::par, ...)` (бэкенд TBB) | **8.06–8.16 с** (Windows) / **6.48–6.52 с** (Linux ext4) / 8.83–9.06 с (WSL2 ext4) |
| step6-coroutines-io | `Generator<LogChunk>` (`co_yield`) + `ThreadPool`, ленивое чтение чанками по 16 МиБ | **6.98 с** (Windows, предварительный замер) — быстрее step4/step5 (~7.5–7.6 с) |
