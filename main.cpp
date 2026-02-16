#include "lzw.hpp"
#include "bitio.hpp"
#include "include/cxxopts.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>

int main(int argc, char **argv)
{
    cxxopts::Options cli("lzw", "LZW Compression Utility v1.0");
    cli.add_options()("c,compress", "Compress", cxxopts::value<bool>())("d,decompress", "Decompress", cxxopts::value<bool>())("i,input", "Input file", cxxopts::value<std::string>())("o,output", "Output file", cxxopts::value<std::string>())("v,verbose", "Verbose stats", cxxopts::value<bool>()->default_value("false"))("h,help", "Show help")("version", "Show version");

    auto args = cli.parse(argc, argv);

    if (args.count("help"))
    {
        std::cout << cli.help() << "\n";
        return 0;
    }

    if (args.count("version"))
    {
        std::cout << "lzw 1.0.0\n";
        return 0;
    }

    bool compress = args.count("compress");
    bool decompress = args.count("decompress");

    if ((compress + decompress != 1))
    {
        std::cerr << "Error: Use exactly one of the flag either -c or -d \n\n ";
        std::cout << cli.help() << std::endl;
        return 1;
    }
    std::string input = args["input"].as<std::string>();
    std::string output = args["output"].as<std::string>();

    if (input.empty() || output.empty())
    {
        std::cerr << "Error: -i <input> and -o <output> are required \n\n";
        return 1;
    }
    if (!std::filesystem::exists(input))
    {
        std::cerr << "Error: '" << input << "' not found\n";
        return 1;
    }
    auto orig_size = std::filesystem::file_size(input);

    if (compress)
    {
        BitWriter bw(output.c_str());
        FILE *fin = std::fopen(input.c_str(), "rb");
        if (!fin)
        {
            std::cerr << "Error: Cannot open input\n";
            return 1;
        }
        LZWCompressor lzw(bw);
        lzw.compress(fin);
        std::fclose(fin);

        auto new_size = std::filesystem::file_size(output);
        double ratio = 100.0 * new_size / orig_size;
        std::cout << std::fixed << std::setprecision(1);
        std::cout << "Compressed: " << orig_size << " -> " << new_size << " bytes (" << ratio << "% of the original)\n";
    }
    else
    {
        FILE *fout = std::fopen(output.c_str(), "wb");
        if (!fout)
        {
            std::cerr << "Error: Cannot open output\n";
            return 1;
        }
        BitReader br(input.c_str());
        LZWDecompressor lzw(br);
        lzw.decompress(fout);
        std::fclose(fout);

        std::cout << "Decompressed successfully\n";
    }
    return 0;
}