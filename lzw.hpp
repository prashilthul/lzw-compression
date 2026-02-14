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
    uint16_t next_code = 258;
    void add(const std::string &s)
    {
        if (next_code < 65536)
        {

            dict.push_back(s);
            dict_map[s] = next_code;
            next_code++;
            if (next_code > (1u << code_size) - 1 && code_size < 16)
            {
                ++code_size;
                std::printf("[DEBUG] Compressor increased code_size to %d\n", code_size);
            }
        }
        else
        {
            reset();
        }
    }
    void reset()
    {
        writer.write_bits(9, 256);
        code_size = 9;
        next_code = 258;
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

    // void compress(FILE *in)
    // {
    //     int c = std::fgetc(in);
    //     if (c == EOF)
    //         return;
    //     buffer = std::string(1, static_cast<char>(c));
    //     uint16_t last_code = buffer[0];
    //     while ((c = std::fgetc(in)) != EOF)
    //     {
    //         std::string candidate = buffer + static_cast<char>(c);
    //         int32_t code = find(candidate);
    //         if (code != -1)
    //         {
    //             buffer = candidate; // if the code is not FFFF i.e we found one in the dict then we add it in the buffer

    //             last_code = code;
    //         }
    //         else
    //         {
    //             // if we dont find the candidate/key [after adding the new char] we make a save the original buffer and then start a new one starting the current char c
    //             writer.write_bits(code_size, last_code);
    //             add(candidate);
    //             buffer = std::string(1, static_cast<char>(c));
    //             last_code = buffer[0];
    //         }
    //     }

    //     if (!buffer.empty())
    //         writer.write_bits(code_size, last_code);

    //     writer.write_bits(code_size, 257); //[CODE] 257: END
    // }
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

        writer.write_bits(code_size, 257); // END code
    }
};
class LZWDecompressor
{
    BitReader &reader;
    std::vector<std::string> dict;
    int code_size = 9;
    uint16_t next_code = 258;

public:
    LZWDecompressor(BitReader &r) : reader(r)
    {
        reset_dict();
    }

    void reset_dict()
    {
        dict.clear();
        dict.reserve(65536); // large reserve to avoid reallocations

        for (int i = 0; i < 256; ++i)
        {
            dict.push_back(std::string(1, static_cast<char>(i)));
        }

        dict.push_back(""); // 256: CLEAR
        dict.push_back(""); // 257: END
        code_size = 9;
        next_code = 258;

        std::printf("[DEBUG] Dictionary reset. code_size=%d, next_code=%d\n", code_size, next_code);
    }

    void decompress(FILE *out)
    {
        uint16_t prev_code = static_cast<uint16_t>(reader.read_bits(code_size));
        std::printf("[DEBUG] First code read: %u\n", prev_code);

        if (prev_code == 256) // CLEAR code at start
        {
            reset_dict();
            prev_code = static_cast<uint16_t>(reader.read_bits(code_size));
            std::printf("[DEBUG] After CLEAR, first code: %u\n", prev_code);
        }

        if (prev_code == 257) // END code
        {
            std::printf("[DEBUG] First code is END. Nothing to decompress.\n");
            return;
        }

        std::string current_str = dict[prev_code];
        std::fwrite(current_str.data(), 1, current_str.size(), out);

        while (true)
        {
            uint64_t raw_code64 = reader.read_bits(code_size);
            if (raw_code64 == UINT64_MAX)
            {
                std::printf("[DEBUG] EOF reached.\n");
                break;
            }

            uint16_t code = static_cast<uint16_t>(raw_code64);
            std::printf("[DEBUG] Read code: %u, dict size: %zu, code_size: %d\n",
                        code, dict.size(), code_size);

            if (code == 256) // CLEAR code
            {
                reset_dict();
                code = static_cast<uint16_t>(reader.read_bits(code_size));
                std::printf("[DEBUG] Code after CLEAR: %u\n", code);
                if (code == 257)
                    break;
                current_str = dict[code];
                std::fwrite(current_str.data(), 1, current_str.size(), out);
                continue;
            }

            if (code == 257) // END code
            {
                std::printf("[DEBUG] END code encountered. Decompression finished.\n");
                break;
            }

            std::string entry;
            if (code < dict.size())
            {
                entry = dict[code];
            }
            else if (code == next_code) // Special KwKwK case
            {
                entry = current_str + current_str[0];
                std::printf("[DEBUG] Special case: code == next_code, entry = %s\n", entry.c_str());
            }
            else
            {
                std::printf("[DEBUG] Invalid code encountered: %u\n", code);
                throw std::runtime_error("Invalid LZW code / File Corrupted");
            }

            std::fwrite(entry.data(), 1, entry.size(), out);

            // Add new string to dictionary
            if (next_code < 65536)
            {
                dict.push_back(current_str + entry[0]);
                ++next_code;

                // ✅ Immediately increase code_size if needed
                if (next_code > ((1u << code_size) - 1) && code_size < 16)
                {
                    ++code_size;
                    std::printf("[DEBUG] Increased code_size to %d\n", code_size);
                }
            }

            current_str = entry;
        }
    }
};

// void decompress(FILE *out)
//     {
//         uint16_t prev_code = (uint16_t)reader.read_bits(code_size);

//         if (prev_code == 256)
//         {
//             prev_code = (uint16_t)reader.read_bits(code_size);
//         }
//         if (prev_code == 257)
//         {
//             return;
//         }

//         std::string current_str = dict[prev_code];
//         std::fwrite(current_str.data(), 1, current_str.size(), out);

//         while (true)
//         {
//             uint64_t raw_code = (uint16_t)reader.read_bits(code_size);
//             if (raw_code == UINT64_MAX)
//             {
//                 break;
//             }
//             uint16_t code = static_cast<uint16_t>(raw_code);
//             if (code == 256)
//             {
//                 reset_dict();
//                 code = (uint16_t)reader.read_bits(code_size);
//                 if (code == 257)
//                     break;
//                 current_str = dict[code];
//                 std::fwrite(current_str.data(), 1, current_str.size(), out);
//                 continue;
//             }

//             std::string entry;
//             if (code < dict.size())
//             {
//                 entry = dict[code];
//             }
//             else if (code == dict.size())
//             {
//                 entry = current_str + current_str[0];
//             }
//             else
//             {
//                 throw std::runtime_error("Invalid LZW code/ File Currupted");
//             }

//             std::fwrite(entry.data(), 1, entry.size(), out);
//             if (next_code < 65536)
//             {
//                 dict.push_back((current_str + entry[0]));
//                 ++next_code;
//                 if (next_code == (1 << code_size) && code_size < 16)
//                 {
//                     ++code_size;
//                 }
//             }
//             current_str = entry;
//         }
//     }