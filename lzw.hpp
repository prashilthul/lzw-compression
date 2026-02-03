#pragma once
#include "bitio.hpp"
#include <vector>
#include <string>
#include <cstdint>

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