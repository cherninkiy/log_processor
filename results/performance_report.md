# Performance Report

Generated: 2026-12-23 22:13 UTC

## Branch: main

### 2026-03-15 01:22:06 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 4.26 µs | 4.20 µs |
| BM_Accumulate | 567.74 ns | 565.01 ns |
| BM_ProcessFile/iterations:1/real_time | 40905.48 ms | 40906.25 ms |
| BM_ReadFile/iterations:1/real_time | 3401.58 ms | 3390.62 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 10e49d4bda3dbe469136689da54b3229707c17ca

---

### 2026-03-15 00:48:17 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 4.30 µs | 4.30 µs |
| BM_Accumulate | 475.40 ns | 475.73 ns |
| BM_ProcessFile | 41785.45 ms | 41781.25 ms |
| BM_ReadFile | 3400.81 ms | 3375.00 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: b9f23efa72522cf80134a6c22bed4dbd7ec4f43e

---

## Branch: step1-sequential

### 2026-03-15 01:28:06 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 413.73 ns | 414.34 ns |
| BM_Accumulate | 497.10 ns | 500.00 ns |
| BM_ProcessFile/iterations:1/real_time | 13515.94 ms | 13437.50 ms |
| BM_ReadFile/iterations:1/real_time | 3333.12 ms | 3343.75 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 4c3daeb1484cac37f2a87055ba34601042af1aa2

---

### 2026-03-15 00:52:36 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 416.35 ns | 414.34 ns |
| BM_Accumulate | 471.76 ns | 464.91 ns |
| BM_ProcessFile | 16427.12 ms | 16234.38 ms |
| BM_ReadFile | 3407.63 ms | 3390.62 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: aa3ca9f79e88c9e6860fffc8f9cc54776bfcca1b

---

## Branch: step2-thread-manual

### 2026-03-15 02:04:20 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 410.17 ns | 408.06 ns |
| BM_Accumulate | 504.16 ns | 515.62 ns |
| BM_ProcessFile/iterations:1/real_time | 13278.92 ms | 13281.25 ms |
| BM_ReadFile/iterations:1/real_time | 3386.88 ms | 3390.62 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 10530.68 ms | 5015.62 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 44e11d260621c2d1b22764b0586d65d5e8781b16

---

### 2026-03-15 01:52:00 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 418.72 ns | 414.34 ns |
| BM_Accumulate | 534.24 ns | 531.25 ns |
| BM_ProcessFile/iterations:1/real_time | 12533.10 ms | 12500.00 ms |
| BM_ReadFile/iterations:1/real_time | 3405.76 ms | 3390.62 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 9949.52 ms | 4671.88 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 44e11d260621c2d1b22764b0586d65d5e8781b16

---

## Branch: step3-atomic-fixes

### 2026-03-19 00:51:11 (Linux)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 202.86 ns | 216.88 ns |
| BM_Accumulate | 493.85 ns | 528.00 ns |
| BM_ProcessFile/iterations:1/real_time | 9496.78 ms | 10354.74 ms |
| BM_ReadFile/iterations:1/real_time | 2652.75 ms | 2701.81 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 7620.03 ms | 2209.95 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 10561.11 ms | 10452.48 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 12013.90 ms | 11410.67 ms |
| BM_ReadFileRaw/iterations:1/real_time | 501.82 ms | 494.05 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 8740.49 ms | 8227.09 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0
- Git commit: 5bea1a1d412c8c356ede4946c0ac4303159c9154

---

### 2026-03-19 00:35:07 (Linux)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 196.47 ns | 214.33 ns |
| BM_Accumulate | 474.83 ns | 517.99 ns |
| BM_ProcessFile/iterations:1/real_time | 33805.78 ms | 13418.11 ms |
| BM_ReadFile/iterations:1/real_time | 26524.15 ms | 5083.53 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 31399.38 ms | 4675.82 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 34554.18 ms | 13729.48 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 36148.29 ms | 13407.27 ms |
| BM_ReadFileRaw/iterations:1/real_time | 5308.99 ms | 479.92 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 12840.07 ms | 8400.36 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0
- Git commit: 5bea1a1d412c8c356ede4946c0ac4303159c9154

---

### 2026-03-19 00:03:22 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 411.42 ns | 417.13 ns |
| BM_Accumulate | 493.23 ns | 500.00 ns |
| BM_ProcessFile/iterations:1/real_time | 12827.40 ms | 12828.12 ms |
| BM_ReadFile/iterations:1/real_time | 3326.80 ms | 3328.12 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 9942.99 ms | 4687.50 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 11902.21 ms | 10859.38 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 13946.84 ms | 12812.50 ms |
| BM_ReadFileRaw/iterations:1/real_time | 484.06 ms | 468.75 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 8956.51 ms | 8187.50 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: a0090d4358471f3646f14f6f2b6bcc617f25e05f

---

### 2026-03-18 23:44:08 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 418.86 ns | 414.34 ns |
| BM_Accumulate | 488.98 ns | 486.54 ns |
| BM_ProcessFile/iterations:1/real_time | 14250.52 ms | 14234.38 ms |
| BM_ReadFile/iterations:1/real_time | 3409.69 ms | 3390.62 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 10538.66 ms | 5125.00 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 12579.36 ms | 11734.38 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 14806.64 ms | 13343.75 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 62196eac5ff382ec926f386c0d6a27b2f4d6188d

---

### 2026-03-18 23:29:02 (Linux)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 187.78 ns | 202.84 ns |
| BM_Accumulate | 505.41 ns | 545.91 ns |
| BM_ProcessFile/iterations:1/real_time | 36215.87 ms | 14334.06 ms |
| BM_ReadFile/iterations:1/real_time | 27291.39 ms | 5258.09 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 29572.82 ms | 4485.14 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 30201.98 ms | 12703.33 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0
- Git commit: 62196eac5ff382ec926f386c0d6a27b2f4d6188d

---

### 2026-03-18 23:20:48 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 409.27 ns | 408.06 ns |
| BM_Accumulate | 499.22 ns | 500.00 ns |
| BM_ProcessFile/iterations:1/real_time | 13696.86 ms | 13687.50 ms |
| BM_ReadFile/iterations:1/real_time | 3488.90 ms | 3500.00 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 11255.70 ms | 5250.00 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 12622.70 ms | 11765.62 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 62196eac5ff382ec926f386c0d6a27b2f4d6188d

---

### 2026-03-18 23:10:05 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 406.62 ns | 408.06 ns |
| BM_Accumulate | 477.25 ns | 475.73 ns |
| BM_ProcessFile/iterations:1/real_time | 13324.06 ms | 13328.12 ms |
| BM_ReadFile/iterations:1/real_time | 4180.36 ms | 4109.38 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 10603.13 ms | 4984.38 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 12386.55 ms | 11578.12 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 62196eac5ff382ec926f386c0d6a27b2f4d6188d

---

### 2026-03-18 23:01:08 (Linux)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 2.10 µs | 2.32 µs |
| BM_Accumulate | 930.24 ns | 1.03 µs |
| BM_ProcessFile/iterations:1/real_time | 57934.99 ms | 40423.07 ms |
| BM_ReadFile/iterations:1/real_time | 28014.28 ms | 7243.03 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 38004.95 ms | 6601.27 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 41205.80 ms | 17940.93 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: debug
- Compiler: g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0
- Git commit: 62196eac5ff382ec926f386c0d6a27b2f4d6188d

---

### 2026-03-18 22:38:37 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 416.02 ns | 417.13 ns |
| BM_Accumulate | 503.05 ns | 500.00 ns |
| BM_ProcessFile/iterations:1/real_time | 12644.74 ms | 12609.38 ms |
| BM_ReadFile/iterations:1/real_time | 3394.63 ms | 3390.62 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 11364.61 ms | 5531.25 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 14644.16 ms | 13484.38 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 62196eac5ff382ec926f386c0d6a27b2f4d6188d

---

## Branch: step4-threadpool

### 2026-12-23 22:07:19 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 502.41 ns | 500.00 ns |
| BM_Accumulate | 483.13 ns | 478.52 ns |
| BM_ProcessFile/iterations:1/real_time | 11723.26 ms | 11718.75 ms |
| BM_ReadFile/iterations:1/real_time | 3146.09 ms | 3156.25 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 9157.94 ms | 4359.38 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 10972.27 ms | 10234.38 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 12898.33 ms | 11750.00 ms |
| BM_ReadFileRaw/iterations:1/real_time | 335.73 ms | 343.75 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 8098.24 ms | 7406.25 ms |
| BM_ProcessFileThreadPool/iterations:1/real_time | 8468.19 ms | 7281.25 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 97d77b9b451fd65325e94a5e5e557136e709a722

---

### 2026-12-23 22:05:29 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 498.37 ns | 515.62 ns |
| BM_Accumulate | 491.17 ns | 488.28 ns |
| BM_ProcessFile/iterations:1/real_time | 11744.80 ms | 11750.00 ms |
| BM_ReadFile/iterations:1/real_time | 3153.73 ms | 3140.62 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 9183.84 ms | 4359.38 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 10828.67 ms | 10109.38 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 12990.34 ms | 11750.00 ms |
| BM_ReadFileRaw/iterations:1/real_time | 332.29 ms | 343.75 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 8093.32 ms | 7390.62 ms |
| BM_ProcessFileThreadPool/iterations:1/real_time | 7966.30 ms | 7296.88 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 97d77b9b451fd65325e94a5e5e557136e709a722

---

### 2026-12-23 21:56:36 (WSL)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 196.02 ns | 196.01 ns |
| BM_Accumulate | 529.07 ns | 529.06 ns |
| BM_ProcessFile/iterations:1/real_time | 9544.92 ms | 9539.19 ms |
| BM_ReadFile/iterations:1/real_time | 2839.31 ms | 2565.17 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 7979.94 ms | 1919.85 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 11738.52 ms | 10276.02 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 11814.89 ms | 10129.88 ms |
| BM_ReadFileRaw/iterations:1/real_time | 580.46 ms | 499.11 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 8645.44 ms | 8126.80 ms |
| BM_ProcessFileThreadPool/iterations:1/real_time | 9074.58 ms | 8558.38 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++ (Ubuntu 11.4.0-1ubuntu1~22.04.5) 11.4.0
- Git commit: 97d77b9b451fd65325e94a5e5e557136e709a722

---

### 2026-12-23 21:53:42 (WSL)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 197.33 ns | 197.29 ns |
| BM_Accumulate | 526.65 ns | 526.62 ns |
| BM_ProcessFile/iterations:1/real_time | 8491.99 ms | 8489.05 ms |
| BM_ReadFile/iterations:1/real_time | 4073.67 ms | 3212.42 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 8200.51 ms | 1986.68 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 10780.93 ms | 9494.57 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 11671.05 ms | 9934.10 ms |
| BM_ReadFileRaw/iterations:1/real_time | 658.44 ms | 558.39 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 8725.70 ms | 8200.55 ms |
| BM_ProcessFileThreadPool/iterations:1/real_time | 9260.22 ms | 8733.23 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++ (Ubuntu 11.4.0-1ubuntu1~22.04.5) 11.4.0
- Git commit: 97d77b9b451fd65325e94a5e5e557136e709a722

---

### 2026-12-23 21:37:02 (Linux)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 211.26 ns | 211.22 ns |
| BM_Accumulate | 448.25 ns | 448.16 ns |
| BM_ProcessFile/iterations:1/real_time | 7061.29 ms | 7059.58 ms |
| BM_ReadFile/iterations:1/real_time | 1747.21 ms | 1746.30 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 5821.44 ms | 1473.96 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 7254.85 ms | 6616.64 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 7766.37 ms | 6674.73 ms |
| BM_ReadFileRaw/iterations:1/real_time | 236.16 ms | 236.11 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 6231.23 ms | 5728.78 ms |
| BM_ProcessFileThreadPool/iterations:1/real_time | 6526.28 ms | 6019.52 ms |

**Context**  
- CPUs: 16 @ 2900 MHz
- Build type: release
- Compiler: g++ (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0
- Git commit: 97d77b9b451fd65325e94a5e5e557136e709a722

---

### 2026-12-23 21:35:27 (Linux)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 206.39 ns | 206.32 ns |
| BM_Accumulate | 445.14 ns | 444.99 ns |
| BM_ProcessFile/iterations:1/real_time | 7067.60 ms | 7063.77 ms |
| BM_ReadFile/iterations:1/real_time | 1739.41 ms | 1739.02 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 5754.13 ms | 1447.87 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 7171.94 ms | 6533.36 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 7733.98 ms | 6623.74 ms |
| BM_ReadFileRaw/iterations:1/real_time | 234.35 ms | 234.31 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 6215.03 ms | 5706.96 ms |
| BM_ProcessFileThreadPool/iterations:1/real_time | 6489.27 ms | 5977.11 ms |

**Context**  
- CPUs: 16 @ 2900 MHz
- Build type: release
- Compiler: g++ (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0
- Git commit: 97d77b9b451fd65325e94a5e5e557136e709a722

---

### 2026-12-23 15:32:48 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 415.31 ns | 417.13 ns |
| BM_Accumulate | 491.01 ns | 498.05 ns |
| BM_ProcessFile/iterations:1/real_time | 11544.84 ms | 11546.88 ms |
| BM_ReadFile/iterations:1/real_time | 3163.84 ms | 3171.88 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 9225.63 ms | 4390.62 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 10869.62 ms | 10171.88 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 13386.74 ms | 12234.38 ms |
| BM_ReadFileRaw/iterations:1/real_time | 330.52 ms | 328.12 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 8246.49 ms | 7484.38 ms |
| BM_ProcessFileThreadPool/iterations:1/real_time | 8167.02 ms | 7406.25 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 4b64231b5325f4093babe645927e803e6abeb8ae

---

### 2026-05-06 15:32:43 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 414.28 ns | 417.13 ns |
| BM_Accumulate | 771.57 ns | 767.30 ns |
| BM_ProcessFile/iterations:1/real_time | 16800.64 ms | 16796.88 ms |
| BM_ReadFile/iterations:1/real_time | 3365.64 ms | 3343.75 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 10579.18 ms | 4578.12 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 13360.45 ms | 12562.50 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 14054.04 ms | 12828.12 ms |
| BM_ReadFileRaw/iterations:1/real_time | 575.59 ms | 500.00 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 8987.78 ms | 8281.25 ms |
| BM_ProcessFileThreadPool/iterations:1/real_time | 8720.16 ms | 8015.62 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 4b64231b5325f4093babe645927e803e6abeb8ae

---

### 2026-05-06 15:27:11 (Windows)

| Benchmark | real time | cpu time |
|-----------|-----------|----------|
| BM_ParseLine | 417.51 ns | 414.34 ns |
| BM_Accumulate | 542.63 ns | 546.88 ns |
| BM_ProcessFile/iterations:1/real_time | 13594.09 ms | 13593.75 ms |
| BM_ReadFile/iterations:1/real_time | 3324.57 ms | 3312.50 ms |
| BM_ProcessFileThreaded/iterations:1/real_time | 10533.90 ms | 4640.62 ms |
| BM_ProcessFileAtomicLocal/iterations:1/real_time | 12772.73 ms | 11437.50 ms |
| BM_ProcessFileConcurrentTBB/iterations:1/real_time | 13679.58 ms | 12390.62 ms |
| BM_ReadFileRaw/iterations:1/real_time | 595.71 ms | 468.75 ms |
| BM_ProcessFileChunked/iterations:1/real_time | 9172.78 ms | 8437.50 ms |
| BM_ProcessFileThreadPool/iterations:1/real_time | 8765.33 ms | 8000.00 ms |

**Context**  
- CPUs: 16 @ 2895 MHz
- Build type: release
- Compiler: g++.exe (Rev8, Built by MSYS2 project) 15.2.0
- Git commit: 4b64231b5325f4093babe645927e803e6abeb8ae

---

## Summary (latest runs)

| Branch | Platform | Date | Benchmark | real time |
|--------|----------|------|-----------|-----------|
| main | Windows | 2026-03-15 | BM_ParseLine | 4.26 µs |
| main | Windows | 2026-03-15 | BM_Accumulate | 567.74 ns |
| main | Windows | 2026-03-15 | BM_ProcessFile/iterations:1/real_time | 40905.48 ms |
| main | Windows | 2026-03-15 | BM_ReadFile/iterations:1/real_time | 3401.58 ms |
| step1-sequential | Windows | 2026-03-15 | BM_ParseLine | 413.73 ns |
| step1-sequential | Windows | 2026-03-15 | BM_Accumulate | 497.10 ns |
| step1-sequential | Windows | 2026-03-15 | BM_ProcessFile/iterations:1/real_time | 13515.94 ms |
| step1-sequential | Windows | 2026-03-15 | BM_ReadFile/iterations:1/real_time | 3333.12 ms |
| step2-thread-manual | Windows | 2026-03-15 | BM_ParseLine | 410.17 ns |
| step2-thread-manual | Windows | 2026-03-15 | BM_Accumulate | 504.16 ns |
| step2-thread-manual | Windows | 2026-03-15 | BM_ProcessFile/iterations:1/real_time | 13278.92 ms |
| step2-thread-manual | Windows | 2026-03-15 | BM_ReadFile/iterations:1/real_time | 3386.88 ms |
| step2-thread-manual | Windows | 2026-03-15 | BM_ProcessFileThreaded/iterations:1/real_time | 10530.68 ms |
| step3-atomic-fixes | Linux | 2026-03-19 | BM_ParseLine | 202.86 ns |
| step3-atomic-fixes | Linux | 2026-03-19 | BM_Accumulate | 493.85 ns |
| step3-atomic-fixes | Linux | 2026-03-19 | BM_ProcessFile/iterations:1/real_time | 9496.78 ms |
| step3-atomic-fixes | Linux | 2026-03-19 | BM_ReadFile/iterations:1/real_time | 2652.75 ms |
| step3-atomic-fixes | Linux | 2026-03-19 | BM_ProcessFileThreaded/iterations:1/real_time | 7620.03 ms |
| step3-atomic-fixes | Linux | 2026-03-19 | BM_ProcessFileAtomicLocal/iterations:1/real_time | 10561.11 ms |
| step3-atomic-fixes | Linux | 2026-03-19 | BM_ProcessFileConcurrentTBB/iterations:1/real_time | 12013.90 ms |
| step3-atomic-fixes | Linux | 2026-03-19 | BM_ReadFileRaw/iterations:1/real_time | 501.82 ms |
| step3-atomic-fixes | Linux | 2026-03-19 | BM_ProcessFileChunked/iterations:1/real_time | 8740.49 ms |
| step4-threadpool | Windows | 2026-12-23 | BM_ParseLine | 502.41 ns |
| step4-threadpool | Windows | 2026-12-23 | BM_Accumulate | 483.13 ns |
| step4-threadpool | Windows | 2026-12-23 | BM_ProcessFile/iterations:1/real_time | 11723.26 ms |
| step4-threadpool | Windows | 2026-12-23 | BM_ReadFile/iterations:1/real_time | 3146.09 ms |
| step4-threadpool | Windows | 2026-12-23 | BM_ProcessFileThreaded/iterations:1/real_time | 9157.94 ms |
| step4-threadpool | Windows | 2026-12-23 | BM_ProcessFileAtomicLocal/iterations:1/real_time | 10972.27 ms |
| step4-threadpool | Windows | 2026-12-23 | BM_ProcessFileConcurrentTBB/iterations:1/real_time | 12898.33 ms |
| step4-threadpool | Windows | 2026-12-23 | BM_ReadFileRaw/iterations:1/real_time | 335.73 ms |
| step4-threadpool | Windows | 2026-12-23 | BM_ProcessFileChunked/iterations:1/real_time | 8098.24 ms |
| step4-threadpool | Windows | 2026-12-23 | BM_ProcessFileThreadPool/iterations:1/real_time | 8468.19 ms |
