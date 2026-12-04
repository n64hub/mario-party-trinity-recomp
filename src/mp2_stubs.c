// Stand-ins for src/combined.cpp's natives that mp2-patches/*.c call, for MP2's own program alone, which is built for
// its objects and never run (cmake/inject_mp2.cmake). The combined program links combined.cpp's.

void combined_mp2_name(void* rdram, void* ctx) {
    (void)rdram;
    (void)ctx;
}
