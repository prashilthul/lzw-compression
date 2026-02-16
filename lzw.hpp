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
    int32_t next_code = 258;
    void add(const std::string &s)
    {
        if (next_code < 65536)
        {
            dict.push_back(s);
            dict_map[s] = (uint16_t)next_code;
            next_code++;
            if (next_code > (1u << code_size) - 1 && code_size < 16)
            {
                ++code_size;
            }
        }
        else
        {
            reset();
        }
    }
    void reset()
    {
        writer.write_bits(code_size, 256);
        code_size = 9;
        next_code = 258;
        dict.clear();
        dict_map.clear();
        dict.reserve(65536);
        for (int i = 0; i < 256; ++i)
        {
            std::string s(1, static_cast<char>(i));
            dict.push_back(s);
            dict_map[s] = i;
        }
        dict.push_back("");
        dict.push_back("");
    }

public:
    LZWCompressor(BitWriter &w) : writer(w)
    {
        dict.reserve(4096);

        for (int i = 0; i < 256; ++i)
        {
            std::string s(1, static_cast<char>(i));
            dict.push_back(s);
            dict_map[s] = i;
        }

        dict.push_back(""); // 256: Clear Code
        dict.push_back(""); // 257: End Code

        writer.write_bits(9, 256);
    }

    void compress(FILE *in)
    {
        int c;
        buffer.clear();
        while ((c = std::fgetc(in)) != EOF)
        {
            std::string candidate = buffer + static_cast<char>(c);
            int32_t code = find(candidate);
            if (code != -1)
            {
                buffer = candidate;
            }
            else
            {
                // write code for current buffer
                uint16_t code_to_write = find(buffer);
                writer.write_bits(code_size, code_to_write);

                // add new candidate to dictionary
                add(candidate);

                // start new buffer with current char
                buffer = std::string(1, static_cast<char>(c));
            }
        }

        // write last buffer
        if (!buffer.empty())
        {
            uint16_t code_to_write = find(buffer);
            writer.write_bits(code_size, code_to_write);
        }

        writer.write_bits(code_size, 257);
    }
};
class LZWDecompressor
{
    BitReader &reader;
    std::vector<std::string> dict;
    int code_size = 9;
    int32_t next_code = 258;

public:
    LZWDecompressor(BitReader &r) : reader(r)
    {
        reset_dict();
    }

    void reset_dict()
    {
        dict.clear();
        dict.reserve(65536);

        for (int i = 0; i < 256; ++i)
        {
            dict.push_back(std::string(1, static_cast<char>(i)));
        }

        dict.push_back(""); // 256: CLEAR
        dict.push_back(""); // 257: END
        code_size = 9;
        next_code = 258;
    }

    void decompress(FILE *out)
    {
        uint64_t raw_first = reader.read_bits(code_size);
        if (raw_first == UINT64_MAX) return;
        uint16_t prev_code = static_cast<uint16_t>(raw_first);

        if (prev_code == 256)
        {
            reset_dict();
            raw_first = reader.read_bits(code_size);
            if (raw_first == UINT64_MAX) return;
            prev_code = static_cast<uint16_t>(raw_first);
        }

        if (prev_code == 257) return;

        std::string current_str = dict[prev_code];
        std::fwrite(current_str.data(), 1, current_str.size(), out);

        while (true)
        {
            uint64_t raw_code64 = reader.read_bits(code_size);
            if (raw_code64 == UINT64_MAX) break;

            uint16_t code = static_cast<uint16_t>(raw_code64);

            if (code == 256) // CLEAR code
            {
                reset_dict();
                raw_code64 = reader.read_bits(code_size);
                if (raw_code64 == UINT64_MAX) break;
                code = static_cast<uint16_t>(raw_code64);
                if (code == 257) break;
                current_str = dict[code];
                std::fwrite(current_str.data(), 1, current_str.size(), out);
                continue;
            }

            if (code == 257) break;

            std::string entry;
            if (code < (uint32_t)dict.size())
            {
                entry = dict[code];
            }
            else if (code == next_code)
            {
                entry = current_str + current_str[0];
            }
            else
            {
                throw std::runtime_error("Invalid LZW code / File Corrupted");
            }

            std::fwrite(entry.data(), 1, entry.size(), out);

            // Add new string to dictionary
            if (next_code < 65536)
            {
                dict.push_back(current_str + entry[0]);
                ++next_code;

                // Increase code_size if needed (accounting for lag)
                if ((next_code + 1) > ((1u << code_size) - 1) && code_size < 16)
                {
                    ++code_size;
                }
            }

            current_str = entry;
        }
    }
};
