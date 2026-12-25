// Offline renderer for measurements and listening tests. Not part of the engine.
// Usage: jousi_render out.wav [--preset N|"Name"] [--notes 48,55,60] [--vel 0.8]
//        [--hold 4] [--tail 1.5] [--sr 48000] [--seed 123] [--stagger 0]
//        [--set name=value]...   (name = any Parameters field)
//        [--score file] [--bend semitones]
// --desks 1..4 layers four-player groups. --performer interprets a monophonic score.
// --stage fixes player seats. --surge 0..1 adds traveling swells and pitch drift.
// A score plays one melodic line instead of --notes. Lines, times in seconds:
//   n start end midi velocity    a note; it is slurred to the next one when
//                                that starts within 30 ms of its end
//   v time velocity              dynamics inside a note (crescendo, diminuendo)
//   # comment
// Writes a 32-bit float stereo WAV. Exit code 2 on bad arguments.
#include "jousi/Performance.hpp"
#include "jousi/Presets.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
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
        {"glass",&Parameters::glass},{"throat",&Parameters::throat},
        {"shimmer",&Parameters::shimmer},{"scatter",&Parameters::scatter},
        {"floatiness",&Parameters::floatiness},{"swarm",&Parameters::swarm},
        {"rear",&Parameters::rear},
        {"patina",&Parameters::patina},
        {"cacophony",&Parameters::cacophony},
        {"pizzicato",&Parameters::pizzicato},
        {"tremolo",&Parameters::tremolo},
        {"spiccato",&Parameters::spiccato},
        {"mute",&Parameters::mute},
        {"hairs",&Parameters::hairs},
        {"slide",&Parameters::slide},
        {"mic",&Parameters::mic},
        {"distance",&Parameters::distance},
        {"bass",&Parameters::bass},
        {"viola",&Parameters::viola},
        {"sleepwalk",&Parameters::sleepwalk},
        {"contagion",&Parameters::contagion},
        {"ghosts",&Parameters::ghosts},
        {"aging",&Parameters::aging},
        {"horror",&Parameters::horror},
        {"hysteria",&Parameters::hysteria},
        {"quality",&Parameters::quality},
        {"intonation",&Parameters::intonation},
        {"leader",&Parameters::leader},
        {"fatigue",&Parameters::fatigue},
        {"independence",&Parameters::independence},
        {"gravity",&Parameters::gravity},
        {"memory",&Parameters::memory},
        {"timeSlip",&Parameters::timeSlip},
        {"sympathy",&Parameters::sympathy},
        {"decayNoise",&Parameters::decayNoise},
        {"freeze",&Parameters::freeze},
        {"orchestra",&Parameters::orchestra},
        {"zPressure",&Parameters::zPressure},{"zSpread",&Parameters::zSpread},
        {"zX",&Parameters::zX},{"zY",&Parameters::zY},{"zMix",&Parameters::zMix},
        {"zRes",&Parameters::zRes},{"zDrive",&Parameters::zDrive},{"zHz",&Parameters::zHz},
        {"depth",&Parameters::depth},{"focus",&Parameters::focus},{"resonance",&Parameters::resonance},
    };
    for(const auto& f:fields) if(key==f.name){p.*(f.member)=v;return true;}
    return false;
}
static void put(std::FILE* f,std::uint32_t v,int bytes){for(int i=0;i<bytes;++i){std::fputc(int(v&255u),f);v>>=8;}}

int main(int argc,char** argv) {
    if(argc==2 && std::string(argv[1])=="--filters") {
        for(int i=0;i<Performance::modelCount();++i)
            std::printf("%d %s\n",i,Performance::modelName(i));
        return 0;
    }
    auto engine=std::make_unique<Performance>();
    int model=-1;
    float sweep=0;
    if(argc<2){std::fprintf(stderr,"usage: jousi_render out.wav [options], see tools/render.cpp\n");return 2;}
    Parameters p{};
    std::vector<int> notes{55};
    float vel=.8f,hold=4,tail=1.5f,stagger=0,bend=0;int sr=48000;std::uint32_t seed=123;
    int desks=1;
    bool performer=false, stage=false;
    float surge=0;
    std::string score;
    bool chords=false;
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
        else if(a=="--desks") desks=std::atoi(next());
        else if(a=="--performer") performer=true;
        else if(a=="--stage") stage=true;
        else if(a=="--surge") surge=float(std::atof(next()));
        else if(a=="--chords") chords=true;
        else if(a=="--score") score=next();
        else if(a=="--bend") bend=float(std::atof(next()));
        else if(a=="--seed") seed=std::uint32_t(std::strtoul(next(),nullptr,10));
        else if(a=="--route"){
            const std::string source=next();
            const std::string dest=next();
            const std::string depth=next();
            const char* sources[]={"vibrato","direction","dissonance","synchrony","chaos","cc1","cc11","pressure","spread"};
            const char* targets[]={"x","y","res","drive","mix","shift"};
            int s=0,d=0;
            while(s<Performance::Sources && source!=sources[s]) ++s;
            while(d<Performance::Destinations && dest!=targets[d]) ++d;
            char* end=nullptr;
            const float amount=std::strtof(depth.c_str(),&end);
            if(s==Performance::Sources || d==Performance::Destinations || end==depth.c_str() ||
               *end || !std::isfinite(amount) || std::abs(amount)>1) {
                std::fprintf(stderr,"invalid route\n");
                return 2;
            }
            engine->route(Performance::Source(s),Performance::Destination(d),amount);
        }
        else if(a=="--filter"){
            const std::string value=next();
            model=-1;
            for(int k=0;k<Performance::modelCount();++k)
                if(value==std::to_string(k)||value==Performance::modelName(k)) model=k;
            if(model<0){std::fprintf(stderr,"unknown filter %s\n",value.c_str());return 2;}
        }
        else if(a=="--sweep") sweep=float(std::atof(next()));
        else if(a=="--set"){
            const std::string v=next();const auto eq=v.find('=');
            if(eq==std::string::npos||!setField(p,v.substr(0,eq),float(std::atof(v.c_str()+eq+1)))){std::fprintf(stderr,"bad --set %s\n",v.c_str());return 2;}
        } else {std::fprintf(stderr,"unknown option %s\n",a.c_str());return 2;}
    }
    if(desks<1 || desks>4 || (performer && score.empty())) {
        std::fprintf(stderr,"Use --desks 1..4 and provide --score with --performer.\n");
        return 2;
    }
    engine->prepare(sr,seed,p,bend,desks,performer,stage,surge,model,sweep);
    struct Note {double start,end;int midi;float velocity;};
    struct Dynamic {double time;float velocity;};
    std::vector<Note> line;std::vector<Dynamic> dynamics;
    if(!score.empty()) {
        std::ifstream in(score);
        if(!in){std::fprintf(stderr,"cannot read %s\n",score.c_str());return 2;}
        std::string row;
        while(std::getline(in,row)) {
            std::istringstream s(row);char kind=0;s>>kind;
            if(kind=='n'){Note n{};if(s>>n.start>>n.end>>n.midi>>n.velocity) line.push_back(n);}
            else if(kind=='v'){Dynamic d{};if(s>>d.time>>d.velocity) dynamics.push_back(d);}
        }
        if(line.empty()){std::fprintf(stderr,"no notes in %s\n",score.c_str());return 2;}
        hold=float(line.back().end);
    }
    if(chords && !score.empty()) return 2;
    if(chords) hold=16;
    const std::size_t holdFrames=std::size_t(hold*float(sr)),total=holdFrames+std::size_t(tail*float(sr));
    const std::size_t gap=std::size_t(stagger*float(sr));
    std::vector<float> l(total),r(total);
    std::size_t done=0,nextNote=0;
    if(chords) {
        // Interval, major seventh, minor triad with octave doubling, close cluster.
        const int keys[][4]={{48,55,0,0},{48,55,59,64},{48,55,60,63},{48,55,62,63}};
        for (;done<total;++done) {
            if (done<=holdFrames && done%(4*sr)==0) {
                engine->allNotesOff();
                if (done<holdFrames)
                    for (int key:keys[done/(4*sr)]) if (key) engine->noteOn(key,vel);
            }
            const auto frame=engine->tick();
            l[done]=frame.left;
            r[done]=frame.right;
        }
    }
    if(!line.empty()) {
        // One line: slur while the notes touch, new stroke after a rest.
        std::size_t note=0,dyn=0;int sounding=-1;double until=0;
        for(;done<total;++done) {
            const double t=double(done)/sr;
            if(sounding>=0&&t>=until&&(note>=line.size()||line[note].start-until>.03)){engine->noteOff(sounding);sounding=-1;}
            if(note<line.size()&&t>=line[note].start) {
                const auto& n=line[note++];
                if(sounding<0||!engine->legato(sounding,n.midi,n.velocity)){if(sounding>=0)engine->noteOff(sounding);engine->noteOn(n.midi,n.velocity);}
                sounding=n.midi;until=n.end;
            }
            while(dyn<dynamics.size()&&t>=dynamics[dyn].time){if(sounding>=0)engine->dynamics(sounding,dynamics[dyn].velocity);++dyn;}
            if(performer && sounding>=0) {
                const bool linked=note<line.size() && line[note].start-until<=.03;
                const double boundary=linked ? line[note].start : until;
                engine->anticipate(float(boundary-t),linked ? line[note].midi : -1);
            }
            const auto s=engine->tick();l[done]=s.left;r[done]=s.right;
        }
    }
    while(done<total) {
        while(nextNote<notes.size()&&done>=nextNote*gap){engine->noteOn(notes[nextNote],vel);++nextNote;}
        if(done==holdFrames) engine->allNotesOff();
        std::size_t n=std::min<std::size_t>(240,total-done);
        if(done<holdFrames) n=std::min(n,holdFrames-done);
        if(nextNote<notes.size()&&nextNote*gap>done) n=std::min(n,nextNote*gap-done);
        engine->process(l.data()+done,r.data()+done,n);done+=n;
    }
    if(engine->latency()) {
        const size_t delay=engine->latency();
        for(size_t i=0;i<delay;++i) {
            const auto s=engine->tick();
            l.push_back(s.left);
            r.push_back(s.right);
        }
        l.erase(l.begin(),l.begin()+delay);
        r.erase(r.begin(),r.begin()+delay);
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
