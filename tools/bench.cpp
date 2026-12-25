// Sustained chords on a single audio thread. No file I/O in the timed region.
#include "jousi/Performance.hpp"
#include "jousi/Presets.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <cstring>
#include <vector>

using Clock = std::chrono::steady_clock;
constexpr int rate = 48000;

void bench(int preset, int desks, int notes, bool stage, float surge, int block, int rear=-1, int mode=-1, float patina=0, bool full=false) {
    auto params = jousi::presets[preset].parameters;
    params.patina=patina;
    if(full) {
        params.gravity=params.sympathy=params.memory=params.orchestra=1;
        params.intonation=params.leader=params.fatigue=.8f;
        params.independence=params.timeSlip=params.decayNoise=params.freeze=.25f;
    }
    if (rear>0) params.rear=1;
    if (notes > 1) params.ensemble = 1;
    jousi::Performance section;
    section.prepare(rate, 123, params, 0, desks, false, stage, surge, mode, 5.f);
    if(full) {
        section.route(jousi::Performance::Chaos,jousi::Performance::X,.4f);
        section.route(jousi::Performance::Synchrony,jousi::Performance::Y,.8f);
    }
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
    if (rear>=0) {
        std::printf("%d %d %d %d %.0f %d ",preset,desks,notes,stage,surge,int(params.rear>0));
    } else {
        std::printf("%d %d %d %d %.0f ",preset,desks,notes,stage,surge);
    }
    std::printf("%d %.1f %.3f %.3f %d/%d\n",block,100*cpu/(blocks*deadline),
                1000*elapsed[blocks/2], 1000*elapsed[blocks*99/100], late, blocks);
    std::fflush(stdout);
}
int main(int argc, char** argv) {
    if (argc==2 && std::strcmp(argv[1],"--orchestra")==0) {
        std::puts("full preset desks notes stage surge block cpu% median_ms p99_ms late");
        for (int desks : {1,2,4}) for(bool full:{false,true}) {
            std::printf("%d ",int(full));
            bench(1,desks,4,true,0,512,-1,29,.52f,full);
        }
        return 0;
    }
    if (argc==2 && std::strcmp(argv[1],"--filters")==0) {
        std::puts("model patina preset desks notes stage surge block cpu% median_ms p99_ms late");
        for (int desks : {1,2,4}) {
            constexpr int modes[] = {-1,-1,23,29};
            for (int trial=0; trial<4; ++trial) {
                const int mode = modes[trial];
                const float wear = trial == 0 ? 0.f : .52f;
                std::printf("%d %.2f ",mode,wear);
                bench(1,desks,4,true,0,512,-1,mode,wear);
            }
        }
        return 0;
    }
    if (argc==2 && std::strcmp(argv[1],"--rows")==0) {
        std::puts("preset desks notes stage surge rear block cpu% median_ms p99_ms late");
        for (int block : {128,512}) {
            bench(1,1,4,true,0,block,0);
            bench(1,1,4,true,0,block,1);
            bench(1,2,4,true,0,block,0);
            bench(1,4,4,true,0,block,0);
            bench(13,1,4,true,0,block,0);
        }
        return 0;
    }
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
