#include "jousi/Engine.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace jousi {
namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr float tau = 2*pi;
float unit(float x, float fallback=.5f) noexcept {return std::isfinite(x)?std::clamp(x,0.f,1.f):fallback;}
float safeRange(float x,float lo,float hi,float fallback) noexcept {return std::isfinite(x)?std::clamp(x,lo,hi):fallback;}
float mix(float a,float b,float t) noexcept {return a+(b-a)*t;}
float hz(int midi) noexcept {return 440.f*std::exp2((midi-69)/12.f);}
float coeff(float sr,float seconds) noexcept {return 1.f-std::exp(-1.f/(sr*seconds));}
float smooth(float a,float b,float c) noexcept {return a+(b-a)*c;}
float peak(float f,float center,float width) noexcept {
    const float r=(f-center)/width; return 1/(1+r*r);
}
float wrap(float p) noexcept {return p-std::floor(p);}
float soft(float x) noexcept {return x/(1.f+std::abs(x));}
std::uint32_t scrambled(std::uint32_t s) noexcept {
    s ^= s>>16;s*=0x7feb352du;s^=s>>15;s*=0x846ca68bu;s^=s>>16;return s?s:1;
}
} // namespace

float Engine::Delay::read(float d) const noexcept {
    d=std::clamp(d,1.f,float(delaySize-2));
    const auto i=static_cast<unsigned>(d); const float frac=d-float(i);
    const auto a=(write-i)&(delaySize-1), b=(a-1)&(delaySize-1);
    return mix(data[a],data[b],frac);
}
void Engine::Delay::push(float x) noexcept {data[write]=x;write=(write+1)&(delaySize-1);}
void Engine::Delay::clear() noexcept {data.fill(0);write=0;}

float Engine::Player::random() noexcept {
    rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
    return (float(rng>>8)*(1.f/8388608.f))-1.f;
}
void Engine::Player::init(std::uint32_t s,float cents,float p) noexcept {
    // All storage is embedded; no heap allocation on note-on.
    bridge.clear();nut.clear();weights.fill(0);delta.fill(0);rng=s?s:1;
    phase=.5f+.5f*random();bowPhase=.5f+.35f*random();vibPhase=.5f+.5f*random();
    drift=driftTarget=0;contact=contactTarget=0;slip=slipTarget=0;ros=rosTarget=0;
    waveBridge=waveNut=waveDC=noiseLow=noiseMid=lastSlip=slipPulse=0;
    slide=releasePulse=scrape=turnMemory=0;
    sticking=released=false;
    detune=cents;pan=p;f0=0;refresh=0;activePartials=0;vibRate=4.8f+.9f*random();
}

// Two round-trip branches, joined at the bow. At the rigid ends velocity reflects
// with opposite sign. Simplified velocity-dependent friction, in normalized units.
// This branch contributes contact texture; the pitch scaffold remains independent.
float Engine::Player::contactModel(float sr,float pitch,float beta,float force,float bowSpeed,float rough) noexcept {
    // Two substeps at twice the host rate; short minimum delays preserve causality.
    const float os=2*sr;
    // A small correction for the phase of the loss filters.
    const float period=std::min(float(delaySize-4),std::max(5.f,os/pitch-1.0f));
    const float db=std::max(1.05f,beta*period);
    const float dn=std::max(1.05f,(1-beta)*period);
    released=false;
    float bridgeSignal=0, sliding=0;
    for(int sub=0;sub<2;++sub) {
        const float towardBridge=bridge.read(db);
        const float towardNut=nut.read(dn);
        // Passive one-pole termination losses. More loss in the bridge than in the nut.
        waveBridge=smooth(waveBridge,towardBridge,.63f);
        waveNut=smooth(waveNut,towardNut,.76f);
        const float fromBridge=-.965f*waveBridge;
        const float fromNut=-.987f*waveNut;
        const float freeVelocity=fromBridge+fromNut;
        const float rel=bowSpeed-freeVelocity;
        // Steep, continuously decreasing bow table; low relative speed sticks.
        const float z=std::abs(rel)/(0.042f+.47f*force*(1+.12f*ros));
        const float z2=z*z;
        const float grip=1.f/(1.f+z2*z2);
        // Schmitt thresholds avoid repeated attacks at a marginal contact.
        // Observe actual friction at both substeps, independent of oscillator phase.
        if (grip>.66f) sticking=true;
        else if (grip<.34f && sticking) {
            sticking=false;
            released=true;
        }
        sliding+=1-grip;
        const float coupling=std::clamp(grip*(.80f+.19f*force),0.f,.995f);
        const float impulse=std::clamp(.5f*rel*coupling,-.6f,.6f);
        const float micro=rough*.0035f*random()*(.15f+.85f*(1-grip));
        bridge.push(std::clamp(fromNut+impulse+micro,-2.f,2.f));
        nut.push(std::clamp(fromBridge+impulse+micro,-2.f,2.f));
        bridgeSignal+=towardBridge;
    }
    slide=.5f*sliding;
    bridgeSignal*=.5f;
    waveDC=smooth(waveDC,bridgeSignal,coeff(sr,.012f));
    return bridgeSignal-waveDC;
}

// Pitch-locked harmonic bridge-force scaffold. Harmonic-dependent bow-position
// comb with softened notches, rounded stick/slip edge, and morphing body resonances.
void Engine::Player::updateWeights(float sr,float pitch,float beta,float pressure,const Parameters& p) noexcept {
    const int stride=48;
    const int count=std::clamp(int(.43f*sr/pitch),1,partials);
    float total=0;
    std::array<float,partials> next{};
    for(int i=0;i<count;++i) {
        const float k=float(i+1),f=k*pitch;
        // ff reference medians ~ -9 dB/oct (amplitude ratio ~ k^-1.5).
        // Ponticello and increased pressure sharpen release; tasto rounds it.
        // Dynamics measurements (old Iowan sessions): the violin's upper-partial
        // slope changes about 5 dB/oct from pp to ff, the cello about 3.
        // Steer gently in that direction; newer sessions are substantially darker.
        const float base=mix(1.16f,1.52f,p.body);
        const float exponent=base+.72f*(.45f-p.position)
            +mix(.48f,.80f,p.body)*(.46f-pressure);
        const float comb=.28f+.72f*std::abs(std::sin(pi*k*beta));
        const float source=std::pow(k,-exponent)*comb;
        // Broad body formants, deliberately not a reconstruction of any recording.
        // Narrower peaks vary with pitch/vibrato as harmonics move across them.
        const float cello=.60f+1.00f*peak(f,195,95)+.75f*peak(f,420,155)
            +.45f*peak(f,760,220)+.54f*peak(f,1750,460);
        const float violin=.56f+.85f*peak(f,285,100)+.68f*peak(f,520,170)
            +.42f*peak(f,1030,210)+1.08f*peak(f,2650,650);
        const float radiation=mix(cello,violin,p.body);
        const float roll=1.f/(1.f+std::pow(f/mix(5500.f,9500.f,p.position),2.f));
        const float fade=unit((.46f*sr-f)/(.035f*sr));
        next[i]=source*radiation*roll*fade;
        total+=next[i]*next[i];
    }
    const float scale=.72f/std::sqrt(std::max(total,.001f));
    // Preserve fading-out partials while crossing Nyquist limit, sample-by-sample.
    for(int i=0;i<partials;++i) delta[i]=(next[i]*scale-weights[i])/stride;
    activePartials=partials;
}

float Engine::Player::tick(float sr,float pitch,float env,float velocity,const Parameters& p) noexcept {
    const float life=p.life;
    // A finite conceptual bow repeatedly changes direction. Timing is distinct
    // per player and moves slowly with speed; reversal has a short pressure dip.
    bowPhase=wrap(bowPhase+(.085f+.16f*p.speed)*(1+.08f*drift)/sr);
    const float motion=std::abs(std::cos(tau*bowPhase));
    const float reversal=std::pow(motion,.35f);
    // Model speed magnitude. A narrow slowdown precedes a slower pressure
    // recovery. The difference between current and remembered load gives
    // a one-sided regrip, distinct from the incoming stroke.
    const float width=.035f+.032f*p.speed;
    const float pause=width*width/(width*width+motion*motion);
    turnMemory=smooth(turnMemory,pause,coeff(sr,.043f));
    const float returnStroke=p.bowChange*std::max(0.f,turnMemory-pause);
    const float unload=p.bowChange*pause;
    const float turnDip=(1.f-.26f*life*(1-reversal))*(1-.18f*unload);
    if(refresh<=0) {
        driftTarget=smooth(driftTarget,random(),.035f+.12f*life);
        contactTarget=smooth(contactTarget,random(),.15f+.18f*p.wildness);
        rosTarget=smooth(rosTarget,random(),.23f);
        refresh=48;
    }
    drift=smooth(drift,driftTarget,coeff(sr,.13f));
    contact=smooth(contact,contactTarget,coeff(sr,.022f));
    ros=smooth(ros,rosTarget,coeff(sr,.007f));
    slip=smooth(slip,slipTarget,coeff(sr,.0035f));
    vibPhase=wrap(vibPhase+vibRate*(1+.08f*drift)/sr);
    const float vibratoDepth=p.vibrato*(5.f+19.f*p.vibrato)*std::min(1.f,env*2.f);
    const float cents=detune*p.ensemble+vibratoDepth*std::sin(tau*vibPhase)
        +8.f*life*drift+4.f*p.wildness*slip;
    f0=pitch*std::exp2(cents/1200.f);
    const float played=unit(p.pressure+.32f*(velocity-.5f)+life*.12f*contact);
    const float pressure=unit(played*turnDip*(1-.40f*unload)+.18f*returnStroke);
    // Loading the string close to the bridge takes more force, especially
    // at high speed. Keep this adjustment out of the pitch oscillator.
    const float bite=p.bite;
    const float load=unit(pressure*(1+bite*(.21f-.38f*p.position-.22f*p.speed)));
    const float beta=mix(.22f,.055f,p.position)+.012f*life*drift;
    if(refresh==48) updateWeights(sr,f0,beta,pressure,p);
    --refresh;
    const float oldPhase=phase;
    phase=wrap(phase+f0/sr);
    if(phase<oldPhase) {
        slipTarget=random(); // new microscopic distribution at each slip event
        lastSlip=unit(.5f+.5f*random());
        slipPulse=1;
    }
    slipPulse*=std::exp(-f0/(sr*.095f));
    const float slipTiming=.017f*life*slip+.052f*p.wildness*slip;
    const float theta=tau*(phase+slipTiming);
    const float sn=std::sin(theta),cs=std::cos(theta);
    float s=sn,c=cs,tonal=0;
    // Recursive harmonic rotation, avoiding a separate oscillator and phase per partial.
    for(int i=0;i<activePartials;++i) {
        weights[i]+=delta[i];
        // Individual high partials are not all modulated equally by the bow.
        const float high=float(i)/float(partials-1);
        const float rough=1+high*(.13f*life*ros+.29f*p.wildness*contact);
        tonal+=weights[i]*s*rough;
        const float ns=s*cs+c*sn; c=c*cs-s*sn;s=ns;
    }
    const float bowVelocity=(.12f+.55f*p.speed)*turnDip*(.30f+.70f*env)
        *(1+.09f*life*drift);
    const float travel=bowVelocity*(1-.98f*unload);
    const float physical=contactModel(sr,f0,beta,load,travel,p.grain);
    // Friction is not a stationary noise bed: slip velocity/context controls bursts.
    const float white=random();
    noiseLow=smooth(noiseLow,white,coeff(sr,.0017f));
    noiseMid=smooth(noiseMid,white,coeff(sr,.000085f));
    const float noise=noiseMid-noiseLow;
    const float burst=.11f+.89f*slipPulse*(.35f+.65f*lastSlip);
    // A friction release excites a short, filtered scrape. The weak
    // continuous component covers strokes that stay in sliding contact.
    if(released) releasePulse=.52f+.48f*load;
    else if(releasePulse>1e-10f) releasePulse*=1-1.f/(sr*(.00036f+.00054f*load));
    else releasePulse=0;
    scrape=smooth(scrape,releasePulse,coeff(sr,.000085f));
    if(scrape<1e-12f) scrape=0;
    const float articulation=(.45f+.55f*p.speed)*(.70f+.60f*p.position);
    const float friction=(.10f+.19f*slide+1.85f*scrape)*articulation;
    const float drive=mix(burst,friction,bite)*(1-.78f*unload)+.95f*returnStroke;
    const float texture=p.grain*(.045f+.14f*p.grain)*drive*noise
        *(1+.7f*p.wildness*std::abs(contact));
    const float physicalMix=p.grain*(.07f+.22f*p.wildness);
    const float tone=tonal*(1-.10f*p.grain)+physicalMix*soft(physical*5)+texture;
    return tone*turnDip*(.75f+.25f*p.speed);
}

void Engine::prepare(double rate,std::uint32_t seed) noexcept {
    sr_=std::isfinite(rate)?std::clamp(float(rate),32000.f,96000.f):48000.f;
    seed_=seed?seed:1;paramCoeff_=coeff(sr_,.035f);
    stealDecay_=1-coeff(sr_,.0018f);
    reset();
}
void Engine::reset() noexcept {
    for(auto& v:voices_) {v.note=-1;v.held=false;v.env=0;v.age=0;}
    stolen_={};releases_=0;
    current_=targets_;counter_=0;dcL_=dcR_=0;
}
void Engine::setParameters(Parameters p) noexcept {
    p.body=unit(p.body);p.pressure=unit(p.pressure);p.speed=unit(p.speed);p.position=unit(p.position);
    p.grain=unit(p.grain);p.wildness=unit(p.wildness);p.life=unit(p.life);p.vibrato=unit(p.vibrato);
    p.ensemble=unit(p.ensemble);p.width=unit(p.width);p.gain=unit(p.gain);
    p.attack=safeRange(p.attack,.015f,12.f,.65f);p.release=safeRange(p.release,.03f,18.f,1.4f);
    p.bite=unit(p.bite,0.f);p.bowChange=unit(p.bowChange,0.f);
    targets_=p;
}
void Engine::noteOn(int midi,float velocity) noexcept {
    if(midi<minNote||midi>maxNote||!std::isfinite(velocity))return;
    if(velocity<=0){noteOff(midi);return;}
    Voice* v=nullptr;
    // Prefer a free voice, then quietest released voice, then oldest held voice.
    for(auto& candidate:voices_) if(candidate.note<0){v=&candidate;break;}
    if(!v) for(auto& candidate:voices_) if(!candidate.held&&(!v||candidate.env<v->env))v=&candidate;
    if(!v) v=&*std::min_element(voices_.begin(),voices_.end(),[](const auto& a,const auto& b){return a.age<b.age;});
    // Carry only the last stereo value. No extra bow or delay buffers for
    // a stolen voice, even when several note-ons share a sample offset.
    if(v->note>=0) {
        stolen_.left+=v->last.left;
        stolen_.right+=v->last.right;
    }
    v->last={};
    v->note=midi;v->velocity=unit(velocity);v->env=0;v->held=true;v->age=++counter_;
    const auto s=scrambled(seed_^std::uint32_t(v->age)^std::uint32_t(midi*173));
    const float spread=float((s>>8)&255)/255.f;
    v->players[0].init(scrambled(s),-2.0f-spread*2.f,-.35f-.26f*spread);
    v->players[1].init(scrambled(s^0x9e3779b9u),2.8f+4.f*spread,.36f+.30f*spread);
}
void Engine::noteOff(int midi) noexcept {for(auto& v:voices_)if(v.note==midi)v.held=false;}
void Engine::allNotesOff() noexcept {for(auto& v:voices_)v.held=false;}
std::size_t Engine::activeVoices() const noexcept {
    return std::count_if(voices_.begin(),voices_.end(),[](const auto& v){return v.note>=0;});
}
Stereo Engine::tick() noexcept {
#define JOUSI_SMOOTH(f) current_.f=smooth(current_.f,targets_.f,paramCoeff_)
    JOUSI_SMOOTH(body);JOUSI_SMOOTH(pressure);JOUSI_SMOOTH(speed);JOUSI_SMOOTH(position);
    JOUSI_SMOOTH(grain);JOUSI_SMOOTH(wildness);JOUSI_SMOOTH(life);JOUSI_SMOOTH(vibrato);
    JOUSI_SMOOTH(ensemble);JOUSI_SMOOTH(width);JOUSI_SMOOTH(attack);JOUSI_SMOOTH(release);JOUSI_SMOOTH(gain);
    JOUSI_SMOOTH(bite);JOUSI_SMOOTH(bowChange);
#undef JOUSI_SMOOTH
    Stereo out=stolen_;
    stolen_.left=std::abs(stolen_.left)>1e-10f ? stolen_.left*stealDecay_ : 0;
    stolen_.right=std::abs(stolen_.right)>1e-10f ? stolen_.right*stealDecay_ : 0;
    const float attackStep=1/(sr_*current_.attack);
    const float releaseCoeff=coeff(sr_,current_.release*.19f);
    for(auto& v:voices_) {
        if(v.note<0)continue;
        if(v.held)v.env=std::min(1.f,v.env+attackStep);
        else {v.env*=1-releaseCoeff;if(v.env<.00008f){v.note=-1;v.env=0;continue;}}
        const float env=v.env*v.env*(3-2*v.env); // click-free, S-shaped swell
        const float gain=env*(.16f+.84f*v.velocity)*.23f*current_.gain;
        v.last={};
        const float pitch=hz(v.note);
        for(int i=0;i<2;++i) {
            auto& player=v.players[i];
            const float a=player.tick(sr_,pitch,env,v.velocity,current_);
            const float second=i==0?1.f:current_.ensemble;
            const float level=a*gain*second/std::sqrt(1+current_.ensemble*current_.ensemble);
            const float pan=player.pan*current_.width;
            const float l=level*std::sqrt(.5f*(1-pan));
            const float r=level*std::sqrt(.5f*(1+pan));
            out.left+=l;out.right+=r;
            v.last.left+=l;v.last.right+=r;
        }
        releases_+=v.players[0].released;
    }
    const float dcCoeff=coeff(sr_,.045f);
    dcL_=smooth(dcL_,out.left,dcCoeff);dcR_=smooth(dcR_,out.right,dcCoeff);
    out.left=soft(out.left-dcL_);out.right=soft(out.right-dcR_);
    if(!std::isfinite(out.left)||!std::isfinite(out.right)){reset();return {};}
    return out;
}
void Engine::process(float* l,float* r,std::size_t n) noexcept {
    for(std::size_t i=0;i<n;++i){const auto s=tick();if(l)l[i]=s.left;if(r)r[i]=s.right;}
}
} // namespace jousi
