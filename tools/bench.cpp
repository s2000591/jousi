// Sustained chords on a single audio thread. No file I/O in the timed region.
#include "jousi/Performance.hpp"
#include "jousi/Presets.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <vector>

using Clock = std::chrono::steady_clock;
constexpr int rate = 48000;

void bench(int preset, int desks, int notes, bool stage, float surge, int block) {
    auto params = jousi::presets[preset].parameters;
    if (notes > 1) params.ensemble = 1;
    jousi::Performance section;
    section.prepare(rate, 123, params, 0, desks, false, stage, surge);
    const int keys[] = {48,55,60,64};
    for (int i=0; i<notes; ++i) section.noteOn(keys[i], .8f);
    float left[512], right[512];
    for (int n=0; n<rate; n+=block) section.process(left, right, block);
    const int blocks = 4*rate/block;
    std::vector<double> elapsed(blocks);
    const double deadline = double(block)/rate;
    const auto start = std::clock();
    int late = 0;
    for (double& duration : elapsed) {
        const auto before = Clock::now();
        section.process(left, right, block);
        duration = std::chrono::duration<double>(Clock::now()-before).count();
        if (duration > deadline) ++late;
    }
    const double cpu = double(std::clock()-start)/CLOCKS_PER_SEC;
    std::sort(elapsed.begin(), elapsed.end());
    std::printf("%d %d %d %d %.0f %d %.1f %.3f %.3f %d/%d\n",
                preset, desks, notes, stage, surge, block, 100*cpu/(blocks*deadline),
                1000*elapsed[blocks/2], 1000*elapsed[blocks*99/100], late, blocks);
    std::fflush(stdout);
}
int main() {
    std::puts("preset desks notes stage surge block cpu% median_ms p99_ms late");
    for (int block : {128,512}) {
        bench(11,1,1,false,0,block);
        bench(1,1,4,true,0,block);
        bench(1,2,4,true,1,block);
        bench(1,4,4,false,0,block);
        bench(1,4,4,true,0,block);
        bench(1,4,4,true,1,block);
        bench(12,4,4,true,1,block);
    }
}
