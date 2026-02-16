# LZW Compression Utility

![Terminal Demo](image.png)

A high-performance C++ implementation of the Lempel-Ziv-Welch (LZW) lossless data compression algorithm. This utility features variable bit-width encoding and a robust synchronization mechanism to handle dictionary expansion without data corruption.

## Key Features

- **Lossless Compression**: Perfectly reconstructs the original data.
- **Variable Bit-Width**: Dynamically scales from 9-bit to 16-bit codes for optimal compression ratios.
- **Robust Synchronization**: Implements advanced look-ahead logic to keep the compressor and decompressor perfectly synced during bit-width transitions.
- **CLI Interface**: Easy-to-use command-line interface powered by cxxopts.

## Architecture

The project is structured for readability and performance:
- lzw.hpp: Core compression/decompression logic.
- bitio.hpp: Low-level bit-stream manipulation for efficient storage.
- main.cpp: CLI entry point and statistics reporter.

## Quick Start

### Build
Ensure you have a modern C++ compiler (C++17 or later).

```bash
g++ -O3 main.cpp -o lzw -I include
```

### Usage

**Compress a file:**
```bash
./lzw -c -i input.txt -o compressed.lzw
```

**Decompress a file:**
```bash
./lzw -d -i compressed.lzw -o restored.txt
```

## Performance Statistics

The utility provides real-time statistics on compression efficiency. For a typical text-heavy input like Sherlock Holmes (6.5 MB):

```text
Compressed: 6488666 -> 2671144 bytes (41.2% of the original)
```
