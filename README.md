<p align="center">
  <img src="https://img.shields.io/badge/C++-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++17"/>
  <img src="https://img.shields.io/badge/CMake-3.14+-064F8C?style=for-the-badge&logo=cmake&logoColor=white" alt="CMake"/>
  <img src="https://img.shields.io/badge/OpenSSL-1.1+-721412?style=for-the-badge&logo=openssl&logoColor=white" alt="OpenSSL"/>
  <img src="https://img.shields.io/badge/License-MIT-green?style=for-the-badge" alt="License"/>
</p>

<h1 align="center">🔒 OpenSSE Benchmark</h1>

<p align="center">
  <strong>High-performance Searchable Symmetric Encryption benchmarking suite in C++</strong>
</p>

<p align="center">
  Built on top of the <a href="https://github.com/OpenSSE/opensse-schemes">OpenSSE library</a> featuring forward-private and backward-private SSE schemes
</p>

<p align="center">
  <a href="#-features">Features</a> •
  <a href="#-quick-start">Quick Start</a> •
  <a href="#-sse-schemes">SSE Schemes</a> •
  <a href="#-usage">Usage</a> •
  <a href="#-results">Results</a> •
  <a href="#-documentation">Documentation</a>
</p>

---

## ✨ Features

<table>
<tr>
<td width="50%">

### 🛡️ Advanced SSE Schemes
State-of-the-art constructions with strong security:
- **Sophos** — Forward-private SSE
- **Diana** — Efficient forward-private
- **Janus** — Forward & backward private
- **Tethys** — Locality-aware SSE

</td>
<td width="50%">

### ⚡ High Performance
Native C++17 implementation:
- Zero-copy memory operations
- SIMD-optimized crypto
- Lock-free data structures
- Sub-millisecond search latency

</td>
</tr>
<tr>
<td width="50%">

### 📊 Comprehensive Metrics
- ⏱️ Nanosecond-precision timing
- 💾 Memory profiling (RSS, heap)
- 🔄 Throughput benchmarking
- 📈 Statistical analysis (mean, std, percentiles)

</td>
<td width="50%">

### 🔬 Security Analysis
Rigorous leakage evaluation:
- Search pattern analysis
- Access pattern tracking
- Forward privacy verification
- Backward privacy testing

</td>
</tr>
</table>

---

## 📋 Current Status

This project provides **two operational modes**:

### ✅ Standalone Implementation (Default)
Fully functional benchmarking with native implementations:
- **Schemes:** Diana, Baseline SSE
- **Storage:** In-memory (fast iteration, no persistence)
- **Dependencies:** OpenSSL, nlohmann/json (auto-fetched)
- **Platform Support:** Linux, macOS, Windows (MinGW)
- **Status:** ✅ **Fully tested and working**

### 🔧 OpenSSE Integration (Advanced)
Optional full integration with OpenSSE library:
- **Schemes:** All OpenSSE schemes (Sophos, Diana, Janus, Tethys, etc.)
- **Storage:** RocksDB backend for persistence
- **Dependencies:** gRPC, Protobuf, RocksDB (complex build)
- **Platform Support:** Linux/macOS recommended (Windows requires extensive setup)
- **Status:** ⚠️ **Requires separate build; gRPC/BoringSSL have complex Windows dependencies**

**Recommendation:** Start with **Standalone** mode (default) for development and testing. Use **OpenSSE Integration** on Linux/macOS for production deployments requiring advanced features.

---

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────────────────────┐
│                           CLIENT                                     │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────────────────┐  │
│  │   Dataset   │───▶│  Indexer    │───▶│  Encrypted Index (EDB)  │  │
│  │   Loader    │    │  (Setup)    │    │  + Trapdoor Generator   │  │
│  └─────────────┘    └─────────────┘    └───────────┬─────────────┘  │
│                                                     │                │
│                     ┌───────────────────────────────┘                │
│                     ▼                                                │
│  ┌─────────────────────────────────────────────────────────────┐    │
│  │                    Search Protocol                           │    │
│  │   Query ──▶ GenTrapdoor(k, w) ──▶ [τ] ──▶ Server            │    │
│  └─────────────────────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────────────┘
                                  │
                                  ▼
┌─────────────────────────────────────────────────────────────────────┐
│                           SERVER                                     │
│  ┌─────────────────────────────────────────────────────────────┐    │
│  │                   Encrypted Database                         │    │
│  │   ┌─────────┐   ┌─────────┐   ┌─────────┐   ┌─────────┐    │    │
│  │   │ Token 1 │   │ Token 2 │   │ Token 3 │   │   ...   │    │    │
│  │   │ ──────▶ │   │ ──────▶ │   │ ──────▶ │   │         │    │    │
│  │   │ Enc(id) │   │ Enc(id) │   │ Enc(id) │   │         │    │    │
│  │   └─────────┘   └─────────┘   └─────────┘   └─────────┘    │    │
│  └─────────────────────────────────────────────────────────────┘    │
│                                                                      │
│  Search(τ) ──▶ [Enc(id₁), Enc(id₂), ...] ──▶ Client                │
└─────────────────────────────────────────────────────────────────────┘
```

---

## 🚀 Quick Start

### Prerequisites

| Tool | Version | Installation |
|------|---------|--------------|
| C++ Compiler | GCC 9+ / Clang 10+ | `sudo apt install build-essential` |
| CMake | 3.14+ | `sudo apt install cmake` |
| OpenSSL | 1.1+ | `sudo apt install libssl-dev` |
| gRPC | 1.30+ | See [gRPC docs](https://grpc.io/docs/languages/cpp/quickstart/) |
| RocksDB | 6.0+ | `sudo apt install librocksdb-dev` |
| Python | 3.8+ | For dataset generation |

<details>
<summary>📋 <b>Ubuntu/Debian Installation</b></summary>

```bash
# Install all dependencies
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    git \
    autoconf \
    automake \
    libtool \
    pkg-config \
    libssl-dev \
    librocksdb-dev \
    libgrpc++-dev \
    libprotobuf-dev \
    protobuf-compiler-grpc \
    python3 \
    python3-pip

# Verify installations
cmake --version
g++ --version
openssl version
```

</details>

<details>
<summary>📋 <b>macOS Installation (Homebrew)</b></summary>

```bash
# Install Xcode Command Line Tools
xcode-select --install

# Install dependencies via Homebrew
brew install \
    cmake \
    openssl@3 \
    grpc \
    rocksdb \
    protobuf \
    automake \
    autoconf \
    libtool \
    python@3.11

# Set OpenSSL path
export OPENSSL_ROOT_DIR=$(brew --prefix openssl@3)
echo 'export OPENSSL_ROOT_DIR=$(brew --prefix openssl@3)' >> ~/.zshrc
```

</details>

### 4-Step Setup

#### Step 1️⃣ — Clone and Build OpenSSE Library

```bash
# Clone OpenSSE schemes repository
git clone https://github.com/OpenSSE/opensse-schemes.git
cd opensse-schemes

# Initialize submodules (includes crypto toolkit)
git submodule update --init --recursive

# Build
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Install (optional, for system-wide access)
sudo make install
cd ../..
```

#### Step 2️⃣ — Clone This Benchmark Project

```bash
git clone https://github.com/your-username/opensse-benchmark.git
cd opensse-benchmark
```

#### Step 3️⃣ — Generate Dataset

```bash
cd dataset
pip3 install -r requirements.txt
python3 generate_dataset.py --num-docs 1000 --output-dir ./data
cd ..
```

#### Step 4️⃣ — Build and Run

```bash
# Configure
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
make -j$(nproc)

# Run benchmark
./opensse_benchmark --data ../dataset/data
```

**One-liner for the impatient:**

```bash
mkdir build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && make -j$(nproc) && ./opensse_benchmark
```

### Windows / MinGW notes

If you are building on Windows with MinGW (gcc/g++ from Strawberry Perl or MSYS2), use the `MinGW Makefiles` generator and `g++` as the linker. Example:

```powershell
mkdir build
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\opensse_benchmark.exe --data ..\dataset\data
```

If you prefer to compile a quick single-file or small-source build with `g++`, include the `include/` directory explicitly:

```powershell
mkdir build
C:\Strawberry\c\bin\g++.exe -std=c++17 -O2 src\*.cpp -I include -o build\opensse_benchmark.exe
```

Note: building a single translation unit with `g++ src\main.cpp` will fail to link if other object implementations are required; compile all `.cpp` files or use CMake to ensure correct linking.

### Troubleshooting: FetchContent / nlohmann/json (SSL errors)

When CMake's `FetchContent` fails to clone `https://github.com/nlohmann/json.git` on Windows due to SSL certificate errors, configure Git to use the Windows certificate store (schannel) and re-run CMake:

```powershell
git config --global http.sslBackend schannel
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build --config Release
```

Alternative: vendor the `nlohmann/json` headers under `third_party/json` and modify `CMakeLists.txt` to use that folder, or run CMake on a machine with working TLS/git configuration.

### Missing source files or tests

If CMake fails with errors like `Cannot find source file: src/benchmark.cpp` or test sources missing, either:

- Ensure you performed a full `git clone` of the repo and that no files were omitted by sparse-checkout.
- Temporarily disable tests during configuration: `cmake -S . -B build -DENABLE_TESTS=OFF` to skip test targets when `tests/` is not present.


---

## **Technical implementation (detailed)**

Questa sezione descrive l'architettura interna del progetto, i file principali e come estendere o debuggare il benchmark.

### Overview runtime
- `main.cpp`: parsing CLI, costruzione di `BenchmarkConfig` e istanziazione di `BenchmarkRunner`.
- `BenchmarkRunner` (interfaccia in `include/benchmark.hpp`, implementazione in `src/benchmark.cpp`) gestisce il ciclo: carica il dataset, inizializza gli schemi, esegue warmup, misura query e aggrega i `BenchmarkResults`.
- I risultati vengono esportati tramite `json_exporter` (`include/json_exporter.hpp`, `src/json_exporter.cpp`).

### Struttura del codice e responsabilità principali
- `include/` — header delle API pubbliche:
  - `benchmark.hpp`: definisce `BenchmarkRunner`, `BenchmarkConfig` e le strutture risultato.
  - `dataset_loader.hpp`: parsing del dataset (`dataset.json` o `documents/`) e costruzione dell'indice di riferimento.
  - `metrics.hpp`: tipi per timing, memoria, aggregati e funzioni di utilità.
  - `schemes.hpp`: interfaccia `SSEScheme` e tipi per le proprietà di sicurezza.
  - `crypto_utils.hpp`: primitive crypto e utilità (HMAC, SHA256, AES-GCM, HKDF, hex/base64).
- `src/` — implementazioni:
  - `main.cpp` — entry point CLI e chiamata al runner.
  - `benchmark.cpp` — orchestrazione del benchmark (load/warmup/measure/export).
  - `dataset_loader.cpp` — parsing JSON/text, estrazione keywords e costruzione dell'indice di riferimento per verifica.
  - `metrics.cpp` — calcolo percentili e statistiche dalle misurazioni raw.
  - `json_exporter.cpp` — serializzazione in JSON/CSV dei risultati.
  - `src/schemes/` — implementazioni delle scheme (es. `baseline_sse.cpp`) e wrapper per OpenSSE quando disponibile.

### Formato del dataset
- `dataset.json`: array di oggetti documento con campi comuni:
  - `doc_id` (uint), `patient_id`, `first_name`, `last_name`, `age`, `department`, `diagnoses` (array), `treatments` (array), `admission_date`, `clinical_notes`, `keywords` (array opzionale).
- `documents/`: file `doc_<id>.txt` testuali; il `DatasetLoader` può estrarre linee con prefissi `Keywords:`, `Diagnoses:`, `Treatments:` e costruire le keywords automaticamente.
- `keyword_index.json` (opzionale): mappa keyword -> lista `doc_id` usata per verificare correttezza.

### Flusso `BenchmarkRunner` (internals)
1. Parse CLI e costruzione di `BenchmarkConfig`.
2. `load_dataset()` — il runner costruisce `DatasetLoader` e carica i documenti.
3. `create_scheme()` — factory che istanzia gli oggetti `SSEScheme` basati sui nomi in `config.schemes`.
4. Warmup: esegue iterazioni senza misurare per stabilizzare caching e comportamento runtime.
5. Misurazioni: per ogni query esegue N iterazioni, raccoglie tempi (ns).
6. Calcolo metriche con `TimingStats::compute(...)` e popolazione dei `SchemeResults`.
7. `export_results(...)` scrive `benchmark_results.json` e CSV di confronto.

### Schemi: come sono organizzati e come estenderli
- L'interfaccia `SSEScheme` definisce i metodi necessari: `setup`, `add_document`, `build_index`, `gen_trapdoor`, `search`.
- `baseline_sse.cpp` è un esempio didattico: costruisce un inverted index, serializza le posting list e le cifra con AES-GCM.
- Per aggiungere una nuova scheme:
  1. Implementare la classe che eredita `SSEScheme` e posizionarla in `src/schemes/`.
  2. Aggiornare la factory (es. `create_scheme` in `benchmark.cpp`) per restituire la nuova istanza.

### Dettagli crypto
- Tutte le primitive sono wrapper su OpenSSL (quando linkato):
  - `prf` -> HMAC-SHA256 per etichette/label
  - `aes_gcm_encrypt` / `aes_gcm_decrypt` -> AES-256-GCM (IV 12B, tag 16B)
  - `derive_key` -> HKDF per derivazione di subkeys
  - Funzioni utili: `to_hex`, `from_hex`, `to_base64`, `from_base64`.

### Testing, CI e insiemi di build
- Tests con GoogleTest: CMake usa `FetchContent` per scaricarlo. Se i sorgenti `tests/` non sono presenti la creazione del target test è saltata.
- Comandi utili su Windows (MinGW):
```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target opensse_benchmark
ctest --test-dir build --output-on-failure
```

### Performance e debug
- Usa `-DCMAKE_BUILD_TYPE=Release` e `-O3` per misurazioni realistiche.
- Linker errors: assicurati che tutti i `.cpp` siano compilati (CMake lo gestisce automaticamente); per build rapida `g++ src\*.cpp -I include -o build\opensse_benchmark.exe`.
- FetchContent su Windows: `git config --global http.sslBackend schannel` risolve molti problemi TLS.
- Warnings su designated initializers: sono feature C++20; se vuoi rimuoverli abilita `-std=c++20` nel `CMakeLists.txt`.

Se preferisci, posso estrarre questa sezione in `docs/IMPLEMENTATION.md` e mantenerla sincronizzata con il `README`.

## 🔬 SSE Schemes

### Comparison Table

| Scheme | Search | Update | Forward Private | Backward Private | Locality |
|--------|:------:|:------:|:---------------:|:----------------:|:--------:|
| **Sophos** | O(n_w) | O(1) | ✅ | ❌ | ❌ |
| **Diana** | O(n_w) | O(1) | ✅ | ❌ | ❌ |
| **Janus** | O(n_w) | O(log N) | ✅ | ✅ Type-II | ❌ |
| **Tethys** | O(n_w/p) | O(1) | ❌ | ❌ | ✅ |

> **Legend**: `n_w` = results for keyword w, `N` = total entries, `p` = page size

### Security Properties

```
┌────────────────────┬──────────┬──────────┬──────────┬──────────┐
│     Property       │  Sophos  │  Diana   │  Janus   │  Tethys  │
├────────────────────┼──────────┼──────────┼──────────┼──────────┤
│ Search Pattern     │ ⚠️ Leaked │ ⚠️ Leaked │ ⚠️ Leaked │ ⚠️ Leaked │
│ Access Pattern     │ ⚠️ Leaked │ ⚠️ Leaked │ ⚠️ Leaked │ ⚠️ Leaked │
│ Forward Privacy    │ ✅ Yes    │ ✅ Yes    │ ✅ Yes    │ ❌ No     │
│ Backward Privacy   │ ❌ No     │ ❌ No     │ ✅ Type-II│ ❌ No     │
│ Volume Hiding      │ ❌ No     │ ❌ No     │ ❌ No     │ ❌ No     │
│ Update Leakage     │ Minimal  │ Minimal  │ Minimal  │ Standard │
└────────────────────┴──────────┴──────────┴──────────┴──────────┘
```

### Scheme Details

<details>
<summary><b>🔐 Sophos (CCS 2016)</b></summary>

**Σoφoς** - First practical forward-private SSE scheme.

- **Construction**: RSA-based trapdoor permutation
- **Search**: Client sends token chain, server traverses
- **Security**: Forward-private (new docs don't reveal past queries)
- **Trade-off**: RSA operations are slow

```cpp
// Sophos search flow
Token τ = client.gen_search_token(keyword);
Results R = server.search(τ);  // Traverses token chain
```

**Paper**: [Bost, CCS 2016](https://eprint.iacr.org/2016/728)

</details>

<details>
<summary><b>⚡ Diana (USENIX 2017)</b></summary>

**Diana** - Efficient forward-private SSE using constrained PRFs.

- **Construction**: GGM-based constrained PRF
- **Search**: Single round-trip, parallelizable
- **Security**: Forward-private, minimal leakage
- **Performance**: 10-100x faster than Sophos

```cpp
// Diana search flow
auto [token, count] = client.gen_search_token(keyword);
Results R = server.search(token, count);  // Parallel lookup
```

**Paper**: [Bost et al., USENIX Security 2017](https://eprint.iacr.org/2017/126)

</details>

<details>
<summary><b>🔄 Janus (CCS 2017)</b></summary>

**Janus** - First backward-private SSE with practical efficiency.

- **Construction**: Puncturable encryption + Diana
- **Search**: Handles deletions securely
- **Security**: Forward + Type-II backward private
- **Trade-off**: Logarithmic update overhead

```cpp
// Janus supports deletions
client.insert(keyword, doc_id);
client.remove(keyword, doc_id);  // Secure deletion
Results R = server.search(client.gen_token(keyword));
```

**Paper**: [Bost et al., CCS 2017](https://eprint.iacr.org/2017/188)

</details>

---

## 💻 Usage

```bash
./opensse_benchmark [OPTIONS]
```

### Options

| Option | Description | Default |
|--------|-------------|---------|
| `-d, --data <path>` | Path to dataset directory | `./dataset/data` |
| `-o, --output <path>` | Output directory for results | `./results` |
| `-s, --schemes <list>` | Comma-separated schemes | `diana,sophos` |
| `--warmup <n>` | Warmup iterations | `5` |
| `-i, --iterations <n>` | Measurement iterations | `10` |
| `--db-path <path>` | RocksDB storage path | `/tmp/opensse_bench` |
| `--security` | Enable security analysis | Disabled |
| `-v, --verbose` | Verbose output | Disabled |
| `-j, --threads <n>` | Number of threads | Auto-detect |

### Examples

```bash
# Run Diana scheme benchmark
./opensse_benchmark -s diana -d ../dataset/data

# Full benchmark with all schemes
./opensse_benchmark -s sophos,diana,janus -i 20

# With security analysis and verbose output
./opensse_benchmark --security -v -o ./my_results

# High-performance mode (more iterations, parallel)
./opensse_benchmark -i 100 -j 8 --warmup 10
```

---

## 📈 Results

### Sample Output

```
╔══════════════════════════════════════════════════════════════════════════════╗
║                        OPENSSE BENCHMARK RESULTS                              ║
║══════════════════════════════════════════════════════════════════════════════║
║  System: Linux 5.15.0 | CPU: Intel i7-10700 (16 cores) | RAM: 32 GB          ║
║  Dataset: 1,000 documents | 101 keywords | 7,495 keyword-document pairs      ║
╚══════════════════════════════════════════════════════════════════════════════╝

┌────────────┬─────────────┬────────────┬─────────────┬─────────────┬──────────┐
│   Scheme   │ Setup Time  │ Index Size │ Avg Search  │     P99     │ Forward  │
├────────────┼─────────────┼────────────┼─────────────┼─────────────┼──────────┤
│ Sophos     │   1,245 ms  │   2.3 MB   │   12.45 ms  │   18.32 ms  │    ✅    │
│ Diana      │     312 ms  │   1.8 MB   │    0.89 ms  │    1.24 ms  │    ✅    │
│ Janus      │     856 ms  │   3.1 MB   │    2.34 ms  │    3.89 ms  │    ✅    │
│ Baseline*  │     125 ms  │   0.4 MB   │   45.67 ms  │   52.12 ms  │    ❌    │
└────────────┴─────────────┴────────────┴─────────────┴─────────────┴──────────┘
* Baseline: Simple encrypted inverted index (for comparison)

Query Breakdown (Diana):
┌──────────────────┬──────────┬────────────┬────────────┬────────────┐
│     Keyword      │ Results  │  Time (ms) │ Trapdoor   │  Response  │
├──────────────────┼──────────┼────────────┼────────────┼────────────┤
│ diabetes         │       78 │      0.92  │     64 B   │    936 B   │
│ COVID            │       77 │      0.88  │     64 B   │    924 B   │
│ cardiology       │       86 │      0.95  │     64 B   │   1032 B   │
│ insulin          │      114 │      1.12  │     64 B   │   1368 B   │
│ nonexistent      │        0 │      0.45  │     64 B   │      0 B   │
└──────────────────┴──────────┴────────────┴────────────┴────────────┘

Memory Usage:
  Peak RSS: 156 MB | Heap: 89 MB | Index in memory: 1.8 MB
```

### Output Files

```
results/
├── benchmark_results.json      # Complete metrics
├── comparison_table.csv        # Summary for papers/thesis
├── security_analysis.json      # Leakage evaluation
├── timing_raw.csv              # Raw timing data
└── system_info.json            # Hardware/software specs
```

<details>
<summary>📋 <b>JSON Output Format</b></summary>

```json
{
  "benchmark_info": {
    "tool": "OpenSSE",
    "version": "2.0.0",
    "language": "C++17",
    "compiler": "GCC 11.4.0",
    "timestamp": "2026-01-05T16:00:00Z",
    "system": {
      "os": "Ubuntu 22.04",
      "kernel": "5.15.0-generic",
      "cpu": "Intel i7-10700",
      "cores": 16,
      "ram_gb": 32,
      "openssl_version": "3.0.2"
    }
  },
  "dataset": {
    "path": "./dataset/data",
    "documents": 1000,
    "unique_keywords": 101,
    "total_pairs": 7495,
    "avg_keywords_per_doc": 7.495
  },
  "schemes": [
    {
      "name": "Diana",
      "type": "forward_private",
      "setup": {
        "time_ms": 312.45,
        "index_size_bytes": 1887436,
        "entries": 7495
      },
      "queries": [
        {
          "keyword": "diabetes",
          "results": 78,
          "expected": 78,
          "correct": true,
          "timing": {
            "mean_ms": 0.92,
            "std_ms": 0.08,
            "min_ms": 0.81,
            "max_ms": 1.15,
            "p50_ms": 0.91,
            "p95_ms": 1.05,
            "p99_ms": 1.12
          },
          "sizes": {
            "trapdoor_bytes": 64,
            "response_bytes": 936
          }
        }
      ],
      "aggregates": {
        "total_queries": 5,
        "avg_search_ms": 0.89,
        "throughput_qps": 1123.6,
        "correctness": 1.0
      },
      "security": {
        "forward_privacy": true,
        "backward_privacy": false,
        "search_pattern_leakage": true,
        "access_pattern_leakage": true
      }
    }
  ]
}
```

</details>

---

## 📁 Project Structure

```
opensse-benchmark/
│
├── 📄 CMakeLists.txt                    # Main CMake configuration
├── 📄 README.md                         # This file
│
├── 📂 cmake/
│   ├── FindOpenSSE.cmake                # OpenSSE finder module
│   └── CompilerFlags.cmake              # Compiler optimizations
│
├── 📂 include/
│   ├── 📄 benchmark.hpp                 # Benchmark runner interface
│   ├── 📄 dataset_loader.hpp            # Dataset loading
│   ├── 📄 metrics.hpp                   # Metrics collection
│   ├── 📄 schemes.hpp                   # Scheme wrappers
│   ├── 📄 security_analyzer.hpp         # Leakage analysis
│   └── 📄 json_exporter.hpp             # JSON output
│
├── 📂 src/
│   ├── 📄 main.cpp                      # Entry point
│   ├── 📄 benchmark.cpp                 # Benchmark implementation
│   ├── 📄 dataset_loader.cpp            # Dataset parsing
│   ├── 📄 metrics.cpp                   # Statistics computation
│   ├── 📂 schemes/
│   │   ├── 📄 sophos_wrapper.cpp        # Sophos integration
│   │   ├── 📄 diana_wrapper.cpp         # Diana integration
│   │   ├── 📄 janus_wrapper.cpp         # Janus integration
│   │   └── 📄 baseline_sse.cpp          # Simple baseline
│   ├── 📄 security_analyzer.cpp         # Security analysis
│   └── 📄 json_exporter.cpp             # Results export
│
├── 📂 dataset/
│   ├── 🐍 generate_dataset.py           # Python generator (shared)
│   ├── 📄 requirements.txt              # Python dependencies
│   └── 📂 data/                         # Generated data
│
├── 📂 results/                          # Output directory
│
├── 📂 tests/
│   ├── 📄 test_schemes.cpp              # Scheme correctness tests
│   └── 📄 test_benchmark.cpp            # Benchmark unit tests
│
└── 📂 docs/
    ├── 📄 SCHEMES.md                    # Scheme documentation
    ├── 📄 BUILDING.md                   # Build instructions
    └── 📄 TROUBLESHOOTING.md            # Common issues
```

---

## 🔧 Building

### Standard Build

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### Build Options

| Option | Description | Default |
|--------|-------------|---------|
| `CMAKE_BUILD_TYPE` | Build type (Debug/Release) | Release |
| `OPENSSE_PATH` | Path to OpenSSE installation | Auto-detect |
| `ENABLE_TESTS` | Build unit tests | ON |
| `ENABLE_ASAN` | Address sanitizer (debug) | OFF |
| `ENABLE_TSAN` | Thread sanitizer (debug) | OFF |

```bash
# Debug build with sanitizers
cmake .. -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON

# Custom OpenSSE path
cmake .. -DOPENSSE_PATH=/opt/opensse

# Disable tests for faster build
cmake .. -DENABLE_TESTS=OFF
```

### Running Tests

```bash
# Build and run tests
make test

# Or with CTest
ctest --output-on-failure
```

---

## 🔧 Troubleshooting

<details>
<summary><b>❌ OpenSSE not found</b></summary>

By default, the benchmark runs with **standalone implementations** (Diana, Baseline) which do not require external OpenSSE.

To use OpenSSE (gRPC-based schemes):

1. Build OpenSSE:
```bash
cd opensse-schemes
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

2. Specify the OpenSSE path during benchmark configuration:
```bash
cmake .. -DOPENSSE_PATH=/path/to/opensse-schemes/build
```

Or install OpenSSE system-wide:
```bash
cd opensse-schemes/build
sudo make install
```

**Note on Windows:** Full OpenSSE integration on Windows (MinGW) requires gRPC and BoringSSL, which have complex build dependencies that can be difficult to resolve on Windows. The standalone implementations provide a fully functional alternative.

</details>

<details>
<summary><b>❌ gRPC/Protobuf errors</b></summary>

Ensure versions are compatible:

```bash
# Check versions
grpc_cpp_plugin --version
protoc --version

# They should be from the same installation
# If using system packages, reinstall:
sudo apt install --reinstall libgrpc++-dev protobuf-compiler-grpc
```

</details>

<details>
<summary><b>❌ RocksDB errors</b></summary>

Install development headers:

```bash
# Ubuntu/Debian
sudo apt install librocksdb-dev

# Or build from source
git clone https://github.com/facebook/rocksdb.git
cd rocksdb
make shared_lib -j$(nproc)
sudo make install-shared
```

</details>

<details>
<summary><b>❌ Linker errors (undefined reference)</b></summary>

Check library paths:

```bash
# Add to CMake
cmake .. -DCMAKE_PREFIX_PATH="/usr/local;/opt/opensse"

# Or set environment
export LD_LIBRARY_PATH=/usr/local/lib:$LD_LIBRARY_PATH
```

</details>

<details>
<summary><b>❌ Slow performance</b></summary>

Ensure Release build:

```bash
cmake .. -DCMAKE_BUILD_TYPE=Release
make clean && make -j$(nproc)
```

Enable compiler optimizations:
```bash
cmake .. -DCMAKE_CXX_FLAGS="-O3 -march=native -mtune=native"
```

</details>

---

## 📚 Documentation

| Document | Description |
|----------|-------------|
| [SCHEMES.md](docs/SCHEMES.md) | Detailed SSE scheme explanations |
| [BUILDING.md](docs/BUILDING.md) | Complete build instructions |
| [TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) | Common issues and solutions |
| [API.md](docs/API.md) | C++ API reference |

### Academic References

- 📄 [Bost, CCS 2016](https://eprint.iacr.org/2016/728) — Σoφoς: Forward Secure SSE
- 📄 [Bost et al., USENIX 2017](https://eprint.iacr.org/2017/126) — Diana: Forward Secure SSE with Optimal Locality
- 📄 [Bost et al., CCS 2017](https://eprint.iacr.org/2017/188) — Janus: Forward and Backward Private SSE
- 📄 [Demertzis et al., 2020](https://eprint.iacr.org/2020/1449) — Tethys: Locality-Aware SSE

---

## 🆚 Comparison with Other Implementations

This benchmark is designed to produce **comparable results** with:

| Implementation | Language | Schemes | Dataset Compatible |
|----------------|----------|---------|:------------------:|
| [Clusion Benchmark](../clusion-sse-benchmark) | Java | ZMF, 2Lev, IEX | ✅ |
| [CipherSweet Benchmark](../ciphersweet-benchmark) | PHP | Blind Index | ✅ |
| [MongoDB QE Benchmark](../mongodb-qe-benchmark) | Python | Queryable Encryption | ✅ |
| [Findex Benchmark](../findex-benchmark) | Rust | Findex | ✅ |

All benchmarks use the **same dataset format** and **same test queries** for fair comparison.

---

## 🤝 Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

---

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

<p align="center">
  <sub>Built with 🔐 for the Searchable Encryption research community</sub>
</p>

<p align="center">
  <a href="https://github.com/OpenSSE/opensse-schemes">
    <img src="https://img.shields.io/badge/Powered%20by-OpenSSE-blue?style=flat-square" alt="Powered by OpenSSE"/>
  </a>
</p>
