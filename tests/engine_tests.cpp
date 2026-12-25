#include "jousi/Engine.hpp"
#include "jousi/Performance.hpp"
#include "jousi/Presets.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <vector>
#include <chrono>
using namespace jousi;
static int checks=0, failures=0;
void check(bool result,const char* what) {
    ++checks; if(!result){++failures;std::cerr<<"FAIL ";} else std::cout<<"PASS ";
    (result?std::cout:std::cerr)<<what<<'\n';
}
struct Stats {double rms{},diff{},stereo{},peak{},pitch{};};
Stats probe(Parameters p,int midi=60,int sr=48000) {
    auto e=std::make_unique<Engine>();e->setParameters(p);e->prepare(sr,123);e->noteOn(midi,.8f);
    const int n=sr*2;std::vector<float> x(n);
    Stats s; double sum=0,d=0,st=0;float prev=0;
    for(int i=0;i<sr*3;++i) {
        const auto v=e->tick();if(i<sr)continue;
        float m=(v.left+v.right)*.5f;x[i-sr]=m;
        sum+=m*m;d+=(m-prev)*(m-prev);st+=(v.left-v.right)*(v.left-v.right);
        prev=m;s.peak=std::max(s.peak,double(std::max(std::abs(v.left),std::abs(v.right))));
    }
    s.rms=std::sqrt(sum/n);s.diff=std::sqrt(d/std::max(sum,1e-12));s.stereo=std::sqrt(st/std::max(sum,1e-12));
    const double nominal=440*std::exp2((midi-69)/12.);
    int lo=int(sr/(nominal*1.06)),hi=int(sr/(nominal*.94))+1,best=lo; double bestc=-1;
    for(int lag=lo;lag<=hi;++lag) {
        double dot=0,p1=0,p2=0;for(int i=lag;i<n;i+=4){dot+=x[i]*x[i-lag];p1+=x[i]*x[i];p2+=x[i-lag]*x[i-lag];}
        double c=dot/std::sqrt(std::max(1e-15,p1*p2));if(c>bestc){bestc=c;best=lag;}
    }
    s.pitch=double(sr)/best;
    return s;
}
// Use identical timing and input for all variants. Nothing is written to disk.
void contactTest() {
    auto engine=std::make_unique<Engine>();
    auto motion=[&](Parameters p) {
        engine->setParameters(p);
        engine->prepare(48000,123);
        engine->noteOn(60,.8f);
        double sum=0,difference=0;
        float last=0;
        for(int i=0;i<6*48000;++i) {
            float x=engine->tick().left;
            if(i<48000) continue;
            sum+=x*x;
            difference+=(x-last)*(x-last);
            last=x;
        }
        const double roughness=std::sqrt(difference/sum);
        std::cout<<"bite "<<p.bite<<" turn "<<p.bowChange<<" releases "<<engine->contactReleases()
                 <<" rms "<<std::sqrt(sum/(5*48000))<<" relative difference "<<roughness<<'\n';
        return roughness;
    };
    const auto old=presets[5].parameters;
    auto contact=old;
    contact.bite=.85f;
    const auto before=motion(old);
    const auto baseEvents=engine->contactReleases();
    const auto after=motion(contact);
    const auto newEvents=engine->contactReleases();
    check(newEvents>0 && newEvents!=baseEvents,"contact reacts to load without changing the note");
    check(std::abs(after-before)>.005,"contact changes the normalized first difference");
    contact.bowChange=.8f;
    const auto stroke=motion(contact);
    check(std::abs(after-stroke)>.0005 && engine->contactReleases()!=newEvents,
          "turnaround alters grip history and waveform");
    engine->reset();
    check(engine->contactReleases()==0,"contact diagnostics reset");

    // An opt-in change of friction must neither shift the fundamental nor
    // modify the oscillator when the physical and noise layers are muted.
    contact.ensemble=contact.life=contact.vibrato=contact.wildness=0;
    for(int sr:{32000,48000,96000}){
        auto r=probe(contact,60,sr);
        check(std::abs(r.pitch/261.625565-1)<.01,"contact keeps fundamental stable");
    }
    auto classic=std::make_unique<Engine>();
    contact.grain=0;
    engine->setParameters(contact);
    contact.bite=0;
    classic->setParameters(contact);
    for(auto* e:{classic.get(),engine.get()}){e->prepare(44100,136);e->noteOn(60,.8f);}
    bool identical=true;
    for(int i=0;i<44100;i++){
        auto a=engine->tick(), b=classic->tick();
        identical&=a.left==b.left && a.right==b.right;
    }
    check(identical,"bite alone is inaudible at zero grain");
}

void stealTest(){
    auto e=std::make_unique<Engine>();
    auto p=presets[7].parameters;p.attack=.015f;
    e->setParameters(p);e->prepare(48000,44);
    auto fill=[&](){for(std::size_t k=0;k<Engine::polyphony;++k)e->noteOn(60,1.f);};
    fill();
    Stereo prev{};
    for(int n=0;n<4800;++n) prev=e->tick();
    for(int i=0;i<4800 && std::abs(prev.left)<.08f;i++)prev=e->tick();
    fill();fill(); // Double steal before next tick must not re-add stale values.
    const auto now=e->tick();
    const float jump=std::max(std::abs(now.left-prev.left),std::abs(now.right-prev.right));
    std::cout<<"steal jump "<<jump<<" from left "<<prev.left<<'\n';
    check(std::abs(prev.left)>.05f && jump<.001f,"overwritten voices retain stereo continuity");
    e->reset();
    auto silence=e->tick();
    check(silence.left==0 && silence.right==0,"reset clears steal compensation");
}

// A patch without drift, vibrato, jitter, friction or a second player:
// every partial sits on an exact multiple of the note.
Parameters still() {
    Parameters p{};p.ensemble=0;p.vibrato=0;p.life=0;p.wildness=0;p.grain=0;p.attack=.04f;
    return p;
}
std::vector<float> renderMono(Parameters p,const std::vector<int>& notes,float velocity,double seconds,int sr=48000,double skip=1.0) {
    auto e=std::make_unique<Engine>();e->setParameters(p);e->prepare(sr,123);
    for(int n:notes)e->noteOn(n,velocity);
    for(int i=0;i<int(skip*sr);++i)e->tick();
    std::vector<float> x(std::size_t(seconds*sr));
    for(auto& v:x){const auto s=e->tick();v=.5f*(s.left+s.right);}
    return x;
}
// Hann-windowed power at one frequency.
double powerAt(const std::vector<float>& x,double hz,int sr) {
    const double pi=3.14159265358979323846,w=2*pi*hz/sr,n=double(x.size());
    double re=0,im=0;
    for(std::size_t i=0;i<x.size();++i){
        const double h=.5-.5*std::cos(2*pi*double(i)/n);
        re+=h*x[i]*std::cos(w*double(i));im+=h*x[i]*std::sin(w*double(i));
    }
    return re*re+im*im;
}
// Shares of the harmonic energy as in docs/reference-analysis.md, plus the
// energy found halfway between the partials relative to the harmonics.
struct Spectrum {double first3{},upper{},between{},centroid{};};
Spectrum spectrum(Parameters p,int midi,float velocity,int sr=48000) {
    const auto x=renderMono(p,{midi},velocity,1.0,sr);
    const double f0=440*std::exp2((midi-69)/12.);
    const int count=int(std::min(12000.,.45*sr)/f0);
    double total=0,first=0,upper=0,between=0,weighted=0;
    for(int k=1;k<=count;++k){
        const double h=powerAt(x,k*f0,sr);
        total+=h;weighted+=h*k*f0;
        if(k<=3)first+=h;
        if(k>=8)upper+=h;
        between+=powerAt(x,(k+.5)*f0,sr);
    }
    return {100*first/total,100*upper/total,between/total,weighted/total};
}
double median3(double a,double b,double c){return std::max(std::min(a,b),std::min(std::max(a,b),c));}

// 0.3.0: spectrum against the reference recordings, velocity, body and friction.
void toneTest() {
    for(int body=0;body<2;++body) {
        auto p=still();p.body=float(body);
        const int base=body?55:43; // same ranges as the measured G and D strings
        double upper[3],first[3];
        const float dynamics[3]={.2f,.6f,1.f};
        for(int d=0;d<3;++d) {
            const auto a=spectrum(p,base,dynamics[d]),b=spectrum(p,base+6,dynamics[d]),c=spectrum(p,base+12,dynamics[d]);
            upper[d]=median3(a.upper,b.upper,c.upper);first[d]=median3(a.first3,b.first3,c.first3);
        }
        std::cout<<(body?"violin":"cello")<<" partials 8+ pp/mf/ff "<<upper[0]<<" "<<upper[1]<<" "<<upper[2]
                 <<" %, partials 1-3 "<<first[0]<<" "<<first[1]<<" "<<first[2]<<" %\n";
        // Reference medians: cello 8.0 / 13.8 / 25.6 %, violin 1.5 / 5.0 / 11.9 %.
        check(upper[2]>2.5*upper[0]&&first[2]<first[0]-10,"velocity changes the spectrum, not only the level");
        if(body==0) check(upper[1]>9&&upper[1]<20&&upper[0]>4&&upper[2]<36,"cello upper partials near the reference recordings");
        else check(upper[1]>3&&upper[1]<8&&upper[0]>.7&&upper[2]<19,"violin upper partials near the reference recordings");
    }
    auto p=still();
    // The two bodies share the overall slope at one pitch; the formants differ.
    auto c=p;c.body=0;auto v=p;v.body=1;
    const auto cello=renderMono(c,{55},.6f,1.0),violin=renderMono(v,{55},.6f,1.0);
    double difference=0;
    for(int k=1;k<=12;++k) difference+=std::abs(10*std::log10(powerAt(cello,k*195.9977,48000)/powerAt(violin,k*195.9977,48000)))/12;
    std::cout<<"G3 cello against violin body: mean partial difference "<<difference<<" dB\n";
    check(difference>1.5,"body morph changes spectrum");
    const auto low=spectrum(p,60,.6f,44100),high=spectrum(p,60,.6f,96000);
    check(std::abs(low.upper-high.upper)<.15*high.upper,"spectrum independent of sample rate");
    auto g=p;g.grain=1;
    const auto clean=spectrum(p,60,.6f),rosin=spectrum(g,60,.6f);
    std::cout<<"energy between partials: grain 0 "<<clean.between<<", grain 1 "<<rosin.between<<'\n';
    check(rosin.between>1000*clean.between&&rosin.between>.0001,"grain is audible between the partials");
    auto bright=g;bright.position=1;auto dark=g;dark.position=0;
    check(spectrum(bright,60,.6f).between>1.3*spectrum(dark,60,.6f).between,"rosin noise opens toward the bridge");
}

// 0.3.0: linear output, limiter, level.
void outputTest() {
    auto run=[](float gain,const std::vector<int>& notes,float velocity,float& minGain,double& peak) {
        auto p=still();p.gain=gain;
        auto e=std::make_unique<Engine>();e->setParameters(p);e->prepare(48000,9);
        for(int n:notes)e->noteOn(n,velocity);
        std::vector<float> x(48000);minGain=1;peak=0;
        for(int i=0;i<96000;++i){
            const auto s=e->tick();minGain=std::min(minGain,e->limiterGain());
            peak=std::max(peak,double(std::max(std::abs(s.left),std::abs(s.right))));
            if(i>=48000)x[std::size_t(i-48000)]=s.left;
        }
        return x;
    };
    float quietGain,loudGain;double quietPeak,loudPeak;
    const std::vector<int> chord{48,55,64};
    const auto quiet=run(.1f,chord,.8f,quietGain,quietPeak),loud=run(.65f,chord,.8f,loudGain,loudPeak);
    double worst=0,size=0;
    for(std::size_t i=0;i<quiet.size();++i){worst=std::max(worst,double(std::abs(loud[i]-6.5f*quiet[i])));size=std::max(size,double(std::abs(loud[i])));}
    std::cout<<"three-note chord peak "<<loudPeak<<", deviation from linear "<<worst/size<<'\n';
    check(quietGain==1&&loudGain==1&&worst<1e-3*size,"output is linear for an ordinary chord");
    check(loudPeak>.25&&loudPeak<.70,"an ordinary chord sits below the limiter threshold");
    const std::vector<int> cluster{36,43,48,52,55,59,60,62,64,67,71,72};
    float clusterGain;double clusterPeak;
    run(1.f,cluster,1.f,clusterGain,clusterPeak);
    std::cout<<"twelve notes at full gain: peak "<<clusterPeak<<", limiter gain down to "<<clusterGain<<'\n';
    check(clusterGain<.9f&&clusterPeak<=.9701,"limiter holds a dense fortissimo under the ceiling");
    float one;double onePeak;
    const auto single=run(.65f,{55},.6f,one,onePeak);
    double sum=0;for(float v:single)sum+=double(v)*v;
    const double level=10*std::log10(sum/double(single.size()));
    std::cout<<"one mezzo-forte note "<<level<<" dBFS RMS per channel\n";
    check(level>-27&&level<-17,"single-note level in the intended range");
}

// 0.3.0: players, panorama, contact in the top octave, bend and pedal.
void ensembleTest() {
    auto measure=[](Parameters p,double& correlation,double& balance) {
        auto e=std::make_unique<Engine>();e->setParameters(p);e->prepare(48000,5);
        for(int n:{48,55,64})e->noteOn(n,.8f);
        double ll=0,rr=0,lr=0;
        for(int i=0;i<48000*5;++i){const auto s=e->tick();if(i<48000)continue;ll+=double(s.left)*s.left;rr+=double(s.right)*s.right;lr+=double(s.left)*s.right;}
        correlation=lr/std::sqrt(ll*rr);balance=10*std::log10(ll/rr);
    };
    Parameters p{};p.attack=.04f;
    double corr,balance;
    auto wide=p;wide.ensemble=1;wide.width=1;measure(wide,corr,balance);
    std::cout<<"four players, full width: L/R correlation "<<corr<<", balance "<<balance<<" dB\n";
    check(corr<.72&&corr>.1&&std::abs(balance)<1.5,"full ensemble is wide and balanced");
    auto solo=p;solo.ensemble=0;solo.width=1;measure(solo,corr,balance);
    std::cout<<"one player: correlation "<<corr<<", balance "<<balance<<" dB\n";
    check(corr>.999&&std::abs(balance)<.01,"a single player sits in the centre");
    auto duo=p;duo.ensemble=.5f;duo.width=1;measure(duo,corr,balance);
    check(corr<.9&&std::abs(balance)<2,"half ensemble already spreads to the sides");

    // Heavy, slow bow near the bridge: 0.2.0 stuck for good in the top octaves.
    auto heavy=still();heavy.grain=1;heavy.pressure=1;heavy.speed=.1f;heavy.position=.77f;
    for(int note:{84,96}) {
        auto e=std::make_unique<Engine>();e->setParameters(heavy);e->prepare(48000,3);e->noteOn(note,.8f);
        for(int i=0;i<48000;++i)e->tick();
        const auto before=e->contactReleases();
        for(int i=0;i<48000;++i)e->tick();
        std::cout<<"heavy bow, note "<<note<<": "<<e->contactReleases()-before<<" releases in the second second\n";
        check(e->contactReleases()-before>200,"contact keeps slipping under a heavy slow bow");
    }

    auto bent=std::make_unique<Engine>();bent->setParameters(still());bent->prepare(48000,123);
    bent->setPitchBend(12);bent->noteOn(48,.8f);
    std::vector<float> x(48000);
    for(int i=0;i<48000;++i)bent->tick();
    for(auto& v:x)v=bent->tick().left;
    const double octave=powerAt(x,261.6256,48000),original=powerAt(x,130.8128,48000);
    check(octave>1000*original,"pitch bend of twelve semitones plays the octave");
    bent->setPitchBend(std::numeric_limits<float>::quiet_NaN());
    for(int i=0;i<48000;++i)bent->tick();
    for(auto& v:x)v=bent->tick().left;
    check(powerAt(x,130.8128,48000)>1000*powerAt(x,196.2192,48000),"nonfinite bend returns to the note");

    auto pedal=std::make_unique<Engine>();auto quick=still();quick.release=.05f;
    pedal->setParameters(quick);pedal->prepare(48000,1);
    pedal->setSustain(true);pedal->noteOn(60,.8f);pedal->noteOn(64,.8f);pedal->noteOff(60);pedal->noteOff(64);
    for(int i=0;i<48000;++i)pedal->tick();
    check(pedal->activeVoices()==2,"sustain pedal holds released notes");
    pedal->noteOn(67,.8f);pedal->setSustain(false);
    for(int i=0;i<48000;++i)pedal->tick();
    check(pedal->activeVoices()==1,"lifting the pedal releases only the notes no longer held");
    pedal->setSustain(true);pedal->noteOff(67);pedal->allNotesOff();
    for(int i=0;i<48000;++i)pedal->tick();
    check(pedal->activeVoices()==0,"all notes off overrides the pedal");
}

void celloTest() {
    auto e=std::make_unique<Engine>();
    auto p=presets[9].parameters;
    p.attack=.06f;p.release=.08f;
    e->setParameters(p);
    for(int sr:{32000,48000,96000}) {
        e->prepare(sr,123);
        check(!e->legato(43,50,.7f),"legato requires an active key");
        e->noteOn(43,.7f);e->process(nullptr,nullptr,sr/5);
        check(!e->legato(43,97,.7f)&&!e->legato(43,50,0.f)&&
              !e->legato(43,50,std::numeric_limits<float>::quiet_NaN()),
              "bad legato input leaves source intact");
        check(e->legato(43,45,.8f)&&e->activeVoices()==1,"transfer a held key");
        e->noteOff(43);
        double energy=0;
        for(int i=0;i<sr/50;++i) {
            const auto v=e->tick();energy+=v.left*v.left;
        }
        check(energy/(sr/50)>.0001,"linked stroke has no second attack from silence");
        e->process(nullptr,nullptr,sr/4);
        check(e->activeVoices()==1,"noteOff on previous key leaves destination alive");
        e->setSustain(true);e->noteOff(45);
        check(!e->legato(45,48,.65f),"pedal-only note is not a depressed finger");
        e->setSustain(false);e->process(nullptr,nullptr,sr/3);
        check(e->activeVoices()==0,"destination releases normally");
        e->noteOn(36,.8f);e->process(nullptr,nullptr,sr/4);
        e->reset();
        auto s=e->tick();check(s.left==0&&s.right==0,"reset clears shared body modes");
    }
    // Project a long, steady C2 onto the second and third harmonics.
    auto ratio=[&](float focus) {
        p.focus=focus;p.grain=p.vibrato=p.life=p.wildness=0;
        e->setParameters(p);e->prepare(48000,123);e->noteOn(36,.62f);
        e->process(nullptr,nullptr,24000);
        double a=0,b=0,c=0,d=0;
        for(int i=0;i<24000;++i) {
            const auto s=e->tick();
            const double t=6.283185307179586*65.4063913*i/48000.;
            a+=s.left*std::cos(2*t);b+=s.left*std::sin(2*t);
            c+=s.left*std::cos(3*t);d+=s.left*std::sin(3*t);
        }
        return (a*a+b*b)/(c*c+d*d+1e-20);
    };
    check(ratio(.04f)>2 && ratio(.96f)<.5,"C2 body focus selects H2 or H3");
    p.depth=0;
    check(ratio(.04f)==ratio(.96f),"zero depth bypasses focus");
    e->reset();e->noteOn(36,.7f);e->noteOn(50,.7f);
    bool ok=true;
    int key=36;
    for(int i=0;i<60000;++i) {
        if(i%257==0) {
            int to=key==36 ? 96 : 36;
            ok&=e->legato(key,to,.9f);key=to;
            p.depth=key==36?1.f:0.f;p.focus=1-p.focus;
            e->setParameters(p);
        }
        const auto v=e->tick();
        ok&=std::isfinite(v.left)&&std::abs(v.left)<.98f;
    }
    check(ok&&e->activeVoices()==2,"rapid transfers and mode automation preserve second key");
}

int main() {
    celloTest();
    contactTest();stealTest();toneTest();outputTest();ensembleTest();
    Parameters p{};p.ensemble=0;p.vibrato=0;p.life=0;p.wildness=0;p.attack=.04f;
    p.grain=0;
    for(int rate:{32000,44100,48000,96000}) for(int note:{36,60,84,96}) {
        auto s=probe(p,note,rate);
        const double target=440*std::exp2((note-69)/12.);
        std::cout<<"rate "<<rate<<" note "<<note<<" rms "<<s.rms<<" pitch "<<s.pitch<<" peak "<<s.peak<<'\n';
        check(std::isfinite(s.rms)&&s.rms>.005&&s.peak<.95,"single-note finite/non-silent");
        // Integer-lag estimate is coarse at high notes.
        check(std::abs(s.pitch/target-1)<.045,"pitch remains within autocorrelation resolution");
    }
    auto t=p;t.position=0;auto b=p;b.position=1;
    auto tasto=probe(t),pont=probe(b);
    std::cout<<"tasto normalized difference "<<tasto.diff<<" ponticello "<<pont.diff<<'\n';
    check(pont.diff>tasto.diff*1.08,"ponticello brighter than tasto");
    auto low=p;low.pressure=0;auto high=p;high.pressure=1;
    auto lowStat=probe(low),highStat=probe(high);
    std::cout<<"pressure low "<<lowStat.diff<<" high "<<highStat.diff<<'\n';
    check(highStat.diff>lowStat.diff*1.04,"pressure increases spectral energy in higher partials");
    auto g=p;g.grain=1;g.wildness=.6f;const auto rough=probe(g);
    check(std::abs(rough.diff-probe(p).diff)>.003,"friction changes waveform spectrum");
    auto wide=p;wide.width=1;wide.ensemble=1;auto mono=wide;mono.width=0;
    auto ws=probe(wide),ms=probe(mono);
    check(ws.stereo>.05 && ms.stereo<1e-6,"ensemble stereo and mono compatibility");
    p.bite=.81f;p.bowChange=.92f;p.grain=.71f;
    auto e=std::make_unique<Engine>();e->setParameters(p);e->prepare(48000,77);
    auto e2=std::make_unique<Engine>();e2->setParameters(p);e2->prepare(48000,77);
    e->noteOn(60,.7f);e2->noteOn(60,.7f);
    bool exact=true;std::vector<float> l(257),r(257);
    for(int k=0;k<40;++k){e->process(l.data(),r.data(),l.size());for(size_t i=0;i<l.size();++i){auto s=e2->tick();exact&=s.left==l[i]&&s.right==r[i];}}
    check(exact,"seed determinism and block-size invariance");
    // Automate both new controls and vary position, body, pressure and speed at full polyphony.
    auto start=std::chrono::steady_clock::now();
    e->reset();Parameters stress=p;stress.ensemble=1;stress.gain=1;stress.grain=1;stress.life=1;stress.wildness=1;
    stress.attack=.015f;stress.release=.05f;e->setParameters(stress);
    for(int i=0;i<16;++i)e->noteOn(36+4*i,1);
    check(e->activeVoices()==Engine::polyphony,"bounded polyphony and voice stealing");
    bool finite=true;double peak=0,energy=0;
    for(int i=0;i<48000*2;++i){
        if(i%128==0){
            const float z=float(i%9600)/9600;
            stress.position=z;stress.body=1-z;stress.pressure=z;stress.speed=1-z;
            stress.bite=z;stress.bowChange=1-z;
            e->setParameters(stress);
        }
        auto s=e->tick();finite&=std::isfinite(s.left)&&std::isfinite(s.right);
        peak=std::max(peak,double(std::max(std::abs(s.left),std::abs(s.right))));energy+=s.left*s.left+s.right*s.right;
    }
    check(finite&&peak<1&&energy>1,"automated dense polyphony bounded and audible");
    std::cout<<"12-voice 2s processing wall "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" s, peak "<<peak<<'\n';
    e->allNotesOff();for(int i=0;i<48000;++i)e->tick();
    check(e->activeVoices()==0,"all notes release and retire");
    stress.gain=std::numeric_limits<float>::quiet_NaN();stress.bite=stress.bowChange=stress.gain;stress.attack=-1;stress.position=std::numeric_limits<float>::infinity();
    e->setParameters(stress);e->noteOn(60,.9f);e->noteOn(-1,.9f);e->noteOn(127,1);
    finite=true;for(int i=0;i<10000;++i){auto s=e->tick();finite&=std::isfinite(s.left)&&std::isfinite(s.right);}
    check(finite&&e->activeVoices()==1,"nonfinite/out-of-range inputs sanitized");
    e->reset();auto silence=e->tick();check(silence.left==0&&silence.right==0,"reset is silent");
    for(const auto& preset:presets){
        auto s=probe(preset.parameters);
        std::cout<<preset.name<<" rms "<<s.rms<<" peak "<<s.peak<<'\n';
        check(std::isfinite(s.rms)&&s.rms>.002&&s.peak<.95,"preset finite, audible, bounded");
    }
    {
        // Modal body. Envelope modulation at the fundamental in 800-3200 Hz tells
        // a pulse train (near 1 or above) from a body-scrambled tone (well below).
        auto buzz=[](float resonance) {
            Parameters p=presets[11].parameters;p.resonance=resonance;p.vibrato=p.life=p.wildness=p.grain=0;
            auto e=std::make_unique<Engine>();e->setParameters(p);e->prepare(48000,123);e->noteOn(43,.8f);
            const int n=48000;std::vector<double> band(n);
            // Two cascaded band-pass sections around 1.6 kHz, then the squared envelope.
            double z[4]{};const double w=2*3.14159265358979*1600/48000,al=std::sin(w)/(2*.7),b0=al/(1+al),a1=-2*std::cos(w)/(1+al),a2=(1-al)/(1+al);
            for(int i=0;i<2*n;++i) {
                const auto s=e->tick();double x=.5*(s.left+s.right);
                for(int k=0;k<2;++k){const double u=x*b0,y=u+z[2*k];z[2*k]=z[2*k+1]-a1*y;z[2*k+1]=-u-a2*y;x=y;}
                if(i>=n) band[i-n]=x*x;
            }
            const double f0=440*std::exp2((43-69)/12.);double mean=0,re=0,im=0;
            for(int i=0;i<n;++i){mean+=band[i];re+=band[i]*std::cos(2*3.14159265358979*f0*i/48000);im+=band[i]*std::sin(2*3.14159265358979*f0*i/48000);}
            return 2*std::sqrt(re*re+im*im)/mean;
        };
        const double pulse=buzz(0),scrambled=buzz(1);
        std::cout<<"envelope modulation at f0, 1.6 kHz band: formant "<<pulse<<", modal "<<scrambled<<'\n';
        check(scrambled<.75*pulse&&scrambled<1.0,"modal body breaks up the pulse train");
        Parameters p=presets[11].parameters;
        auto e=std::make_unique<Engine>();e->setParameters(p);e->prepare(48000,5);e->noteOn(48,.7f);
        double corr=0,pl=0,pr=0;
        for(int i=0;i<96000;++i){const auto s=e->tick();if(i>24000){corr+=s.left*s.right;pl+=s.left*s.left;pr+=s.right*s.right;}}
        corr/=std::sqrt(pl*pr);
        std::cout<<"Cello Solo L/R correlation "<<corr<<'\n';
        check(corr>.8&&corr<.9999,"modal body gives a soloist two slightly different microphones");
        e->noteOff(48);double tail=0;
        for(int i=0;i<3*48000;++i){const auto s=e->tick();if(i>=3*48000-4800)tail=std::max(tail,double(std::max(std::abs(s.left),std::abs(s.right))));}
        check(e->activeVoices()==0&&tail<1e-6,"modal body rings out to silence");
        // Sweeping the morph and the mix while playing stays finite and bounded.
        e->noteOn(40,.9f);e->noteOn(64,.9f);bool finite=true;double peak=0;
        for(int i=0;i<96000;++i) {
            if(i%480==0){p.body=float(i%19200)/19200.f;p.resonance=float((i/480)%7)/6.f;p.width=float((i/480)%5)/4.f;e->setParameters(p);}
            const auto s=e->tick();finite&=std::isfinite(s.left)&&std::isfinite(s.right);peak=std::max(peak,double(std::max(std::abs(s.left),std::abs(s.right))));
        }
        check(finite&&peak<1,"modal body stays bounded under automation");
        for(int sr:{32000,44100,96000}) {
            auto s=probe(presets[11].parameters,36,sr),h=probe(presets[11].parameters,84,sr);
            check(std::isfinite(s.rms)&&s.rms>.002&&s.peak<.95&&h.rms>.002&&h.peak<.95&&std::abs(1200*std::log2(h.pitch/1046.502))<25,"modal body at other sample rates");
        }
    }
    {
        Performance section;
        const auto solo = presets[11].parameters;
        section.prepare(48000, 123, solo, 0, 4, true);
        check(!section.legato(-1, 50, .5f), "no gesture before the first note");
        section.noteOn(48, .5f);
        double energy = 0;
        for (int i = 0; i < 16000; ++i) {
            if (i == 6000) section.noteOn(50, .55f);
            if (i == 7000) section.noteOff(48);
            if (i == 8000) check(section.legato(50, 62, .9f), "large leap after overlapping keys");
            const auto frame = section.tick();
            energy += frame.left*frame.left + frame.right*frame.right;
        }
        check(std::isfinite(energy) && energy > .001, "layered performer sounds");
        section.allNotesOff();
        check(!section.legato(62, 60, .6f), "all notes off clears performer");
        section.prepare(48000, 123, solo, 0);
        auto reference = std::make_unique<Engine>();
        reference->setParameters(solo);
        reference->prepare(48000, 123);
        section.noteOn(48, .6f);
        reference->noteOn(48, .6f);
        bool identical = true;
        for (int i = 0; i < 8192; ++i) {
            const auto a = section.tick(), b = reference->tick();
            identical &= a.left == b.left && a.right == b.right;
        }
        check(identical, "default performance preserves Engine output");
    }
    {
        Performance pad;
        auto silk = presets[1].parameters;
        silk.attack = .02f;
        auto render = [&](bool stage, float surge, int block) {
            pad.prepare(48000, 123, silk, 0, 2, false, stage, surge);
            for (int key : {48, 55, 60, 64}) pad.noteOn(key, .8f);
            std::vector<float> audio(32768);
            for (int i=0; i<16384; i+=block)
                pad.process(audio.data()+i, audio.data()+16384+i, block);
            return audio;
        };
        const auto seated = render(true, 0, 128);
        const auto wave = render(true, 1, 128);
        check(seated != render(false, 0, 128), "stage changes the stereo distribution");
        check(wave != seated && wave == render(true, 1, 512), "surge is independent of buffer size");
        check(std::all_of(wave.begin(),wave.end(),[](float x){return std::isfinite(x) && std::abs(x)<1;}),
              "finite surge output");
    }
    {
        Performance pad;
        auto render = [&](Parameters p, bool fifth) {
            p.attack=.03f;
            pad.prepare(48000, 123, p, 0, 1, false, true);
            pad.noteOn(48,.8f);
            if (fifth) pad.noteOn(55,.8f);
            std::vector<float> audio(24000);
            pad.process(audio.data(),nullptr,12000);
            pad.setSustain(true);
            pad.noteOff(55);
            pad.process(audio.data()+12000,nullptr,6000);
            pad.setSustain(false);
            pad.process(audio.data()+18000,nullptr,6000);
            return audio;
        };
        Parameters dry=presets[4].parameters;
        auto reference=render(dry,true);
        for (auto field : {&Parameters::glass,&Parameters::throat,&Parameters::shimmer,
                           &Parameters::scatter,&Parameters::floatiness,&Parameters::swarm,&Parameters::rear,&Parameters::patina}) {
            auto wet=dry;
            wet.*field=1;
            const auto audio=render(wet,true);
            check(audio!=reference && std::all_of(audio.begin(),audio.end(),[](float x){
                return std::isfinite(x) && std::abs(x)<1;
            }),"individual color changes a fifth and stays bounded");
        }
        auto shimmer=dry;
        shimmer.shimmer=1;
        check(render(shimmer,false)==render(dry,false),"shimmer leaves an isolated note alone");
        BackRows rows;
        for (float rate : {32000.f,96000.f}) {
            rows.prepare(rate,1);
            rows.tick({1,1});
            float tail=0;
            for (int i=0;i<rate;++i) {
                auto frame=rows.tick({});
                if(i>rate*.2f) tail=std::max(tail,std::abs(frame.left));
            }
            check(tail<1.e-6f,"back rows decay to silence");
        }
    }
    {
        Performance dry, filtered;
        Parameters p;
        p.zMix=0;
        p.attack=.01f;
        dry.prepare(48000,123,p,0);
        filtered.prepare(48000,123,p,0,1,false,false,0,29);
        check(dry.latency()==0 && filtered.latency()==31,"filter latency");
        dry.noteOn(55,.8f);
        filtered.noteOn(55,.8f);
        for (int i=0;i<filtered.latency();++i) filtered.tick();
        bool aligned=true;
        for (int i=0;i<4096;++i) {
            const auto a=dry.tick(), b=filtered.tick();
            aligned &= a.left==b.left && a.right==b.right;
        }
        check(aligned,"dry path matches after delay");
        p.zMix=1;
        for (int m=0;m<Performance::modelCount();++m) {
            filtered.prepare(32000,123,p,0,1,false,false,0,m,.12f);
            filtered.noteOn(55,.8f);
            bool valid=true;
            float peak=0;
            for (int i=0;i<4096;++i) {
                const auto a=filtered.tick();
                valid &= std::abs(a.left)<=1 && std::abs(a.right)<=1;
                peak=std::max(peak,std::abs(a.left));
            }
            check(valid && peak>0,"filtered sweep finite and audible");
        }
    }
    {
        auto renderMod = [](float ensemble, float pressure, float spread) {
            Parameters p;
            p.attack=.01f;
            p.ensemble=ensemble;
            p.zPressure=pressure;
            p.zSpread=spread;
            p.zX=p.zY=.5f;
            Performance section;
            section.prepare(48000,123,p,0,1,false,true,0,24);
            section.noteOn(55,.8f);
            section.noteOn(67,.8f);
            std::vector<float> audio(8192);
            section.process(audio.data(),nullptr,audio.size());
            return audio;
        };
        auto dry=renderMod(1,0,0);
        check(renderMod(1,.5f,0)!=dry,"bow pressure moves X");
        check(renderMod(1,0,.5f)!=dry,"player offsets move Y");
        check(renderMod(1,-.5f,0)!=renderMod(1,.5f,0),"signed pressure");
        check(renderMod(1,0,-.5f)!=renderMod(1,0,.5f),"signed spread");
    }
    {
        auto renderSection=[](Parameters p,int cc) {
            Performance play;
            play.prepare(48000,91,p,0,1,false,true,0,24);
            play.route(Performance::Wheel,Performance::X,.8f);
            play.midiCC(1,cc);
            for (int key:{48,55,60,64}) play.noteOn(key,.8f);
            std::vector<float> out(14000);
            play.process(out.data(),nullptr,8000);
            play.allNotesOff();
            play.noteOn(62,.7f);
            play.process(out.data()+8000,nullptr,6000);
            return out;
        };
        Parameters p;
        p.ensemble=1;
        p.attack=.06f;
        const auto dry=renderSection(p,0);
        check(renderSection(p,127)!=dry,"CC1 controls filter");
        for (auto field : {&Parameters::cacophony,&Parameters::orchestra,&Parameters::intonation,&Parameters::leader,
             &Parameters::independence,&Parameters::fatigue,&Parameters::memory,&Parameters::sympathy,
             &Parameters::gravity,&Parameters::freeze,&Parameters::timeSlip,&Parameters::decayNoise}) {
            auto wet=p;
            wet.*field=1;
            const auto audio=renderSection(wet,0);
            check(audio!=dry && std::all_of(audio.begin(),audio.end(),[](float x){
                return std::abs(x)<=1;
            }),"orchestra control changes output within range");
        }
    }
    {
        auto instrument=[](Parameters p) {
            Performance play;
            p.attack=.03f;
            p.ensemble=1;
            play.prepare(48000,91,p,0,1,false,true);
            play.noteOn(28,.7f);
            play.noteOn(55,.8f);
            std::vector<float> audio(24000);
            play.process(audio.data(),nullptr,12000);
            play.legato(55,59,.8f);
            play.process(audio.data()+12000,nullptr,12000);
            return audio;
        };
        Parameters p;
        const auto dry=instrument(p);
        for(auto f:{&Parameters::pizzicato,&Parameters::tremolo,&Parameters::spiccato,
                    &Parameters::mute,&Parameters::hairs,&Parameters::slide,&Parameters::mic,
                    &Parameters::distance,&Parameters::bass,&Parameters::viola,&Parameters::ghosts,
                    &Parameters::aging,&Parameters::horror,&Parameters::hysteria,&Parameters::contagion}) {
            Parameters wet=p;
            wet.*f=1;
            const auto audio=instrument(wet);
            check(audio!=dry && std::all_of(audio.begin(),audio.end(),[](float x){
                return std::abs(x)<=1;
            }),"new control changes tone safely");
        }
    }
    std::cout<<checks-failures<<"/"<<checks<<" checks passed\n";
    return failures?EXIT_FAILURE:EXIT_SUCCESS;
}
