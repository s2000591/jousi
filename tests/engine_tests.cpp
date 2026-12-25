#include "jousi/Engine.hpp"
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
int main() {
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
    auto c=p;c.body=0;auto v=p;v.body=1;
    const auto cello=probe(c),violin=probe(v);
    check(std::abs(cello.diff-violin.diff)>.005,"body morph changes spectrum");
    auto g=p;g.grain=1;g.wildness=.6f;const auto rough=probe(g);
    check(std::abs(rough.diff-probe(p).diff)>.003,"friction changes waveform spectrum");
    auto wide=p;wide.width=1;wide.ensemble=1;auto mono=wide;mono.width=0;
    auto ws=probe(wide),ms=probe(mono);
    check(ws.stereo>.05 && ms.stereo<1e-6,"ensemble stereo and mono compatibility");
    auto e=std::make_unique<Engine>();e->setParameters(p);e->prepare(48000,77);
    auto e2=std::make_unique<Engine>();e2->setParameters(p);e2->prepare(48000,77);
    e->noteOn(60,.7f);e2->noteOn(60,.7f);
    bool exact=true;std::vector<float> l(257),r(257);
    for(int k=0;k<40;++k){e->process(l.data(),r.data(),l.size());for(size_t i=0;i<l.size();++i){auto s=e2->tick();exact&=s.left==l[i]&&s.right==r[i];}}
    check(exact,"seed determinism and block-size invariance");
    // All controls automated across full range while holding 12 overlapping voices.
    auto start=std::chrono::steady_clock::now();
    e->reset();Parameters stress=p;stress.ensemble=1;stress.gain=1;stress.grain=1;stress.life=1;stress.wildness=1;
    stress.attack=.015f;stress.release=.05f;e->setParameters(stress);
    for(int i=0;i<16;++i)e->noteOn(36+4*i,1);
    check(e->activeVoices()==Engine::polyphony,"bounded polyphony and voice stealing");
    bool finite=true;double peak=0,energy=0;
    for(int i=0;i<48000*2;++i){
        if(i%128==0){const float z=float(i%9600)/9600;stress.position=z;stress.body=1-z;stress.pressure=z;stress.speed=1-z;e->setParameters(stress);}
        auto s=e->tick();finite&=std::isfinite(s.left)&&std::isfinite(s.right);
        peak=std::max(peak,double(std::max(std::abs(s.left),std::abs(s.right))));energy+=s.left*s.left+s.right*s.right;
    }
    check(finite&&peak<1&&energy>1,"automated dense polyphony bounded and audible");
    std::cout<<"12-voice 2s processing wall "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" s, peak "<<peak<<'\n';
    e->allNotesOff();for(int i=0;i<48000;++i)e->tick();
    check(e->activeVoices()==0,"all notes release and retire");
    stress.gain=std::numeric_limits<float>::quiet_NaN();stress.attack=-1;stress.position=std::numeric_limits<float>::infinity();
    e->setParameters(stress);e->noteOn(60,.9f);e->noteOn(-1,.9f);e->noteOn(127,1);
    finite=true;for(int i=0;i<10000;++i){auto s=e->tick();finite&=std::isfinite(s.left)&&std::isfinite(s.right);}
    check(finite&&e->activeVoices()==1,"nonfinite/out-of-range inputs sanitized");
    e->reset();auto silence=e->tick();check(silence.left==0&&silence.right==0,"reset is silent");
    for(const auto& preset:presets){
        auto s=probe(preset.parameters);
        std::cout<<preset.name<<" rms "<<s.rms<<" peak "<<s.peak<<'\n';
        check(std::isfinite(s.rms)&&s.rms>.002&&s.peak<.95,"preset finite, audible, bounded");
    }
    std::cout<<checks-failures<<"/"<<checks<<" checks passed\n";
    return failures?EXIT_FAILURE:EXIT_SUCCESS;
}
