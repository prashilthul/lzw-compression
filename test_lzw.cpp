#include "lzw.hpp"
#include<cassert>

int main()
{
    BitWriter bw("test.lzw");
    LZWCompressor lzw(bw);
    FILE *in = std::fopen("input.txt", "rb");
    lzw.compress(in);
    fclose(in);
    std::printf("LZWCompress: File Created\n");
}