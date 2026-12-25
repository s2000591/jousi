// Offline renderer for measurements and listening tests. Not part of the engine.
// Usage: jousi_render out.wav [--preset N|"Name"] [--notes 48,55,60] [--vel 0.8]
//        [--hold 4] [--tail 1.5] [--sr 48000] [--seed 123] [--stagger 0]
//        [--set name=value]...   (name = any Parameters field)
// Writes a 32-bit float stereo WAV. Exit code 2 on bad arguments.
#include "jousi/Engine.hpp"
#include "jousi/Presets.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
using namespace jousi;

static bool setField(Parameters& p,const std::string& key,float v) {
    struct Field {const char* name; float Parameters::* member;};
    static const Field fields[]={
        {"body",&Parameters::body},{"pressure",&Parameters::pressure},{"speed",&Parameters::speed},
        {"position",&Parameters::position},{"grain",&Parameters::grain},{"wildness",&Parameters::wildness},
        {"life",&Parameters::life},{"vibrato",&Parameters::vibrato},{"ensemble",&Parameters::ensemble},
        {"width",&Parameters::width},{"attack",&Parameters::attack},{"release",&Parameters::release},
        {"gain",&Parameters::gain},{"bite",&Parameters::bite},{"bowChange",&Parameters::bowChange},
        {"depth",&Parameters::depth},{"focus",&Parameters::focus},
    };
    for(const auto& f:fields) if(key==f.name){p.*(f.member)=v;return true;}
    return false;
}
static void put(std::FILE* f,std::uint32_t v,int bytes){for(int i=0;i<bytes;++i){std::fputc(int(v&255u),f);v>>=8;}}

int main(int argc,char** argv) {
    if(argc<2){std::fprintf(stderr,"usage: jousi_render out.wav [options], see tools/render.cpp\n");return 2;}
    Parameters p{};
    std::vector<int> notes{55};
    float vel=.8f,hold=4,tail=1.5f,stagger=0;int sr=48000;std::uint32_t seed=123;
    for(int i=2;i<argc;++i) {
        const std::string a=argv[i];
        auto next=[&]()->const char*{if(i+1>=argc){std::fprintf(stderr,"missing value for %s\n",a.c_str());std::exit(2);}return argv[++i];};
        if(a=="--preset"){
            const std::string v=next();bool found=false;
            for(std::size_t k=0;k<presets.size();++k)
                if(v==std::to_string(k)||v==std::string(presets[k].name)){p=presets[k].parameters;found=true;}
            if(!found){std::fprintf(stderr,"unknown preset %s\n",v.c_str());return 2;}
        } else if(a=="--notes"){
            notes.clear();const std::string v=next();std::size_t pos=0;
            while(pos<v.size()){notes.push_back(std::atoi(v.c_str()+pos));pos=v.find(',',pos);if(pos==std::string::npos)break;++pos;}
        } else if(a=="--vel") vel=float(std::atof(next()));
        else if(a=="--hold") hold=float(std::atof(next()));
        else if(a=="--tail") tail=float(std::atof(next()));
        else if(a=="--stagger") stagger=float(std::atof(next()));
        else if(a=="--sr") sr=std::atoi(next());
        else if(a=="--seed") seed=std::uint32_t(std::strtoul(next(),nullptr,10));
        else if(a=="--set"){
            const std::string v=next();const auto eq=v.find('=');
            if(eq==std::string::npos||!setField(p,v.substr(0,eq),float(std::atof(v.c_str()+eq+1)))){std::fprintf(stderr,"bad --set %s\n",v.c_str());return 2;}
        } else {std::fprintf(stderr,"unknown option %s\n",a.c_str());return 2;}
    }
    auto engine=std::make_unique<Engine>();
    engine->setParameters(p);engine->prepare(sr,seed);
    const std::size_t holdFrames=std::size_t(hold*float(sr)),total=holdFrames+std::size_t(tail*float(sr));
    const std::size_t gap=std::size_t(stagger*float(sr));
    std::vector<float> l(total),r(total);
    std::size_t done=0,nextNote=0;
    while(done<total) {
        while(nextNote<notes.size()&&done>=nextNote*gap){engine->noteOn(notes[nextNote],vel);++nextNote;}
        if(done==holdFrames) engine->allNotesOff();
        std::size_t n=std::min<std::size_t>(240,total-done);
        if(done<holdFrames) n=std::min(n,holdFrames-done);
        if(nextNote<notes.size()&&nextNote*gap>done) n=std::min(n,nextNote*gap-done);
        engine->process(l.data()+done,r.data()+done,n);done+=n;
    }
    std::FILE* f=std::fopen(argv[1],"wb");
    if(!f){std::perror(argv[1]);return 1;}
    const std::uint32_t bytes=std::uint32_t(total*8);
    std::fwrite("RIFF",1,4,f);put(f,36+bytes,4);std::fwrite("WAVEfmt ",1,8,f);put(f,16,4);put(f,3,2);put(f,2,2);
    put(f,std::uint32_t(sr),4);put(f,std::uint32_t(sr)*8,4);put(f,8,2);put(f,32,2);std::fwrite("data",1,4,f);put(f,bytes,4);
    for(std::size_t i=0;i<total;++i){std::fwrite(&l[i],4,1,f);std::fwrite(&r[i],4,1,f);}
    std::fclose(f);
    return 0;
}
