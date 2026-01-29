#include<cassert>
#include "bitio.hpp"
int main() {
    {
        BitWriter w("test.bin");
        w.write_bits(3, 5);   // 101
        w.write_bits(5, 0xF); // 01111
        w.write_bits(8, 42);  // Full byte
    }
    
    BitReader r("test.bin");
    assert(r.read_bits(3) == 5);
    assert(r.read_bits(5) == 0xF);
    assert(r.read_bits(8) == 42);
    std::printf("Bit I/O: PASS\n");
}
