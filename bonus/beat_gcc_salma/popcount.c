unsigned int popcount32(unsigned int x) {
    unsigned int count = 0;
    while (x != 0) {
        count += x & 1u;
        x >>= 1;
    }
    return count;
}
