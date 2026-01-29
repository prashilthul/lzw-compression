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
};