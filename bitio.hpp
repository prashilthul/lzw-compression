#pragma once
#include <cstdint>
#include <cstdio>
#include <stdexcept>
class BitWriter
{
    FILE *file;
    uint64_t buffer = 0;
    int bits = 0;

public:
    BitWriter(const char *filename)
    {
        file = std::fopen(filename, "wb");
        if (!file)
            throw std::runtime_error("Failed to open file for writing");
    }
    ~BitWriter()
    {
        flush();
        if (file)
            fclose(file);
    }

    void write_bits(int nbits, uint64_t value)
    {
        buffer = (buffer << nbits) | (value & ((1ULL << nbits) - 1));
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
            uint8_t byte = (buffer << (8 - bits)) & 0xFF;
            std::fputc(byte, file);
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
    BitReader(const char *filename)
    {
        file = std::fopen(filename, "rb");
        if (!file)
            throw std::runtime_error("Failed to open file for reading");
    }
    ~BitReader()
    {
        if (file)
            fclose(file);
    }

    uint64_t read_bits(int nbits)
    {
        while (bits < nbits)
        {
            int b = std::fgetc(file);
            if (b == EOF)
                return UINT64_MAX;

            buffer = (buffer << 8) | b;
            bits += 8;
        }
        uint64_t result = buffer >> (bits - nbits);
        bits -= nbits;
        if (bits < 64)
            buffer &= (1ULL << bits) - 1;
        else
            buffer = 0;
        return result;
    }
};