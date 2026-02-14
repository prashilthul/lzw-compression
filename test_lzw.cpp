#include "lzw.hpp"
#include <cassert>
#include <cstdio>
int main()
{
    {
        BitWriter bw("test.lzw");
        LZWCompressor lzw(bw);
        FILE *in = std::fopen("input.txt", "rb");
        if (!in)
        {
            std::perror("Failed to open input.txt, no such file exists");
            return 1;
        }
        lzw.compress(in);
        fclose(in);
        std::printf("Compression Complete: input.txt -> test.lzw \n");
    }
    {
        BitReader br("test.lzw");
        LZWDecompressor lzw_d(br);
        FILE *out = std::fopen("output.txt","wb");
        if(!out){
            perror("Failed to open input.lzw, no such file exists");
        }
        lzw_d.decompress(out);
        std::fclose(out);
        std::printf("Decompression Complete: test.lzw -> output.txt\n");
    }
    return 0;
}
