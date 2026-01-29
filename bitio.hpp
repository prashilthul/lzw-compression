#pragma once
#include <cstdint>
#include <cstdio>

class BitWriter
{
    FILE *file;
    uint64_t buffer = 0;
    int bits = 0;

public:
    // TODO[] Add a simple checks for the file pointer not being null have to add this in multiple places
    BitWriter(const char *filename) : file(std::fopen(filename, "wb")) {}
    ~BitWriter()
    {
        flush();
        fclose(file);
    }

    void write_bits(int nbits, uint64_t value)
    {
        buffer = (buffer << nbits) | (value & ((1Ull << nbits) - 1));
        bits += nbits;
        while (bits >= 8)
        {
            std::fputc(buffer >> (bits - 8), file);
            buffer &= (1ULL << (bits - 8)) - 1;
            bits -= 8;
        }
    }

    void flush()
    {
        if (bits)
        {
            std::fputc(buffer << (8 - bits) & 0xFF, file);
            buffer = 0;
            bits = 0;
        }
    }
};

class BitReader
{
    FILE *file;
    uint64_t buffer = 0;
    int bits = 0;

public:
    BitReader(const char *filename) : file(std::fopen(filename, "rb")) {}
    ~BitReader() { fclose(file); }

    uint64_t read_bits(int nbits)
    {
        while (bits < nbits)
        {
            int b = std::fgetc(file);
            if (b == EOF)
                return 0;

            buffer = (buffer << 8) | b;
            bits += 8;
        }
        uint64_t result = buffer >> (bits - nbits);
        bits -= nbits;
        buffer &= (1ULL << bits) - 1;
        return result;
    }
};