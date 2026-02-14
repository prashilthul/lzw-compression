#pragma once
#include "bitio.hpp"
#include <vector>
#include <string>
#include <cstdint>
#include <stdexcept>
class LZWCompressor
{
    BitWriter &writer;
    std::vector<std::string> dict;
    std::string buffer;
    int code_size = 9;

    uint16_t find(const std::string &s)
    {
        for (uint16_t i = 0; i < dict.size(); ++i)
        {
            if (dict[i] == s)
                return i;
        }
        return 0xFFFF;
    }
    void add(const std::string &s)
    {
        dict.push_back(s);
        if (dict.size() >= (1 << code_size) - 1 && code_size < 16)
            ++code_size;
    }

public:
    LZWCompressor(BitWriter &w) : writer(w)
    {
        // 12 bits --> 4096
        dict.reserve(4096);

        for (int i = 0; i < 256; ++i)
        {
            dict.push_back(std::string(1, i));
        }

        // Reserve 256 and 257 so the first learned code starts at 258
        dict.push_back(""); // 256: Clear Code
        dict.push_back(""); // 257: End Code
        // these 2 need to me reserved or this causes a bug in the future where we try to assign 256 and 257
        // to some other newer learned buffer with will cause confusion in the decompression part

        // The 9bit Number 256 is the clear code [Normal/Common convection]

        writer.write_bits(9, 256); //[CODE] 256: Clear
    }

    void compress(FILE *in)
    {
        int c;
        buffer.clear();
        while ((c = std::fgetc(in)) != EOF)
        {
            std::string candidate = buffer + char(c);
            uint16_t code = find(candidate);
            if (code != 0xFFFF)
            {
                buffer = candidate; // if the code is not FFFF i.e we found one in the dict then we add it in the buffer
            }
            else
            {
                // if we dont find the candidate/key [after adding the new char] we make a save the original buffer and then start a new one starting the current char c
                writer.write_bits(code_size, find(buffer));
                buffer = std::string(1, c);
                add(candidate);
            }
        }

        if (!buffer.empty())
            writer.write_bits(code_size, find(buffer));

        writer.write_bits(code_size, 257); //[CODE] 257: END
    }
};

class LZWDecompressor
{
    BitReader &reader;
    std::vector<std::string> dict;
    int code_size = 9;

public:
    LZWDecompressor(BitReader &r) : reader(r)
    {
        reset_dict();
    }

    void reset_dict()
    {
        dict.clear();
        // Reserve space to avoid newer/frequent allocations in memory
        dict.reserve(4096);

        for (int i = 0; i < 256; ++i)
        {
            dict.push_back(std::string(1, (char)i));
        }
        dict.push_back(""); // 256
        dict.push_back(""); // 257
        code_size = 9;
    }

    void decompress(FILE *out)
    {
        uint16_t prev_code = (uint16_t)reader.read_bits(code_size);

        if (prev_code == 256)
        {
            prev_code = (uint16_t)reader.read_bits(code_size);
        }
        if (prev_code == 257)
        {
            return;
        }

        std::string current_str = dict[prev_code];
        std::fwrite(current_str.data(), 1, current_str.size(), out);

        while (true)
        {
            uint16_t code = (uint16_t)reader.read_bits(code_size);
            if (code == 257)
            {
                break;
            }
            if (code == 256)
            {
                reset_dict();
                prev_code = (uint16_t)reader.read_bits(code_size);
                if (prev_code == 257)
                    break;
                current_str = dict[prev_code];
                std::fwrite(current_str.data(), 1, current_str.size(), out);
                continue;
            }

            std::string entry;
            if (code < dict.size())
            {
                entry = dict[code];
            }
            else if (code == dict.size())
            {
                entry = current_str + current_str[0];
            }
            else
            {
                throw std::runtime_error("Invalid LZW code");
            }

            std::fwrite(entry.data(), 1, entry.size(), out);

            dict.push_back((current_str + entry[0]));
            if (dict.size() >= (1 << code_size) - 1 && code_size < 16)
            {
                ++code_size;
            }

            current_str = entry;
        }
    }
};