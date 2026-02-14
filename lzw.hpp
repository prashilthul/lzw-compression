#pragma once
#include "bitio.hpp"
#include <map>
#include <vector>
#include <string>
#include <cstdint>
#include <stdexcept>
class LZWCompressor
{
    BitWriter &writer;
    std::vector<std::string> dict;
    std::map<std::string, uint16_t> dict_map;
    std::string buffer;
    int code_size = 9;

    int32_t find(const std::string &s)
    {
        auto it = dict_map.find(s);
        if (it != dict_map.end())
        {
            return it->second;
        }
        return -1;
    }
    void add(const std::string &s)
    {
        if (dict.size() < 65536)
        {

            dict.push_back(s);
            dict_map[s] = dict.size() - 1;
            if (dict.size() == (1 << code_size) && code_size < 16)
                ++code_size;
        }
        else
        {
            reset();
        }
    }
    void reset()
    {
        writer.write_bits(code_size, 256);
        dict.clear();
        dict_map.clear();
        dict.reserve(65536); // 12 bit works as well
        for (int i = 0; i < 256; ++i)
        {
            std::string s(1, static_cast<char>(i));
            dict.push_back(s);
            dict_map[s] = i;
        }
        dict.push_back("");
        dict.push_back("");
        code_size = 9;
    }

public:
    LZWCompressor(BitWriter &w) : writer(w)
    {
        // 12 bits --> 4096
        dict.reserve(4096);

        for (int i = 0; i < 256; ++i)
        {
            std::string s(1, static_cast<char>(i));
            dict.push_back(s);
            dict_map[s] = i;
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
        uint16_t last_code = 0xFFFF;
        while ((c = std::fgetc(in)) != EOF)
        {
            std::string candidate = buffer + static_cast<char>(c);
            int32_t code = find(candidate);
            if (code != -1)
            {
                buffer = candidate; // if the code is not FFFF i.e we found one in the dict then we add it in the buffer

                last_code = code;
            }
            else
            {
                // if we dont find the candidate/key [after adding the new char] we make a save the original buffer and then start a new one starting the current char c
                writer.write_bits(code_size, last_code);
                buffer = std::string(1, static_cast<char>(c));
                last_code = (uint8_t)c;
                add(candidate);
            }
        }

        if (!buffer.empty())
            writer.write_bits(code_size, last_code);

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
            dict.push_back(std::string(1, static_cast<char>(i)));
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
                uint16_t next_code = (uint16_t)reader.read_bits(code_size);
                if (next_code == 257)
                    break;
                current_str = dict[next_code];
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
                throw std::runtime_error("Invalid LZW code/ File Currupted");
            }

            std::fwrite(entry.data(), 1, entry.size(), out);
            if (dict.size() < 65536)
            {
                dict.push_back((current_str + entry[0]));
                if (dict.size() == (1 << code_size) && code_size < 16)
                {
                    ++code_size;
                }
            }
            current_str = entry;
        }
    }
};