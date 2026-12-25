#include "jousi/Engine.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace jousi {
namespace {
constexpr int openKeys[]={28,33,38,43,36,43,50,57,48,55,62,69,55,62,69,76};
#include "CelloBody.inc"
constexpr int maxPartials=80;
constexpr float pi = 3.14159265358979323846f;
constexpr float tau = 2*pi;
float unit(float x, float fallback=.5f) noexcept {return std::isfinite(x)?std::clamp(x,0.f,1.f):fallback;}
float safeRange(float x,float lo,float hi,float fallback) noexcept {return std::isfinite(x)?std::clamp(x,lo,hi):fallback;}
float mix(float a,float b,float t) noexcept {return a+(b-a)*t;}
float geo(float a,float b,float t) noexcept {return a*std::pow(b/a,t);}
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

// Body model, shared by the harmonic weights and the filter for the friction
// layers. Broad formants, deliberately not a reconstruction of any recording.
// The rising tilt stands for the weak radiation of the lowest partials: with
// it a sawtooth-like string force (k^-1) lands on the measured spectra.
struct BodyTable {float center[4],width[4],gain[4],base,tilt,tiltHz;};
constexpr BodyTable cello {{195,420,760,1750},{95,155,220,460},{.95f,.25f,3.6f,3.6f},.40f,2.4f,1500};
constexpr BodyTable violin{{285,520,1030,2650},{100,170,210,650},{.15f,.90f,.50f,3.5f},.12f,4.0f,1000};

// Output: linear up to the threshold, then gain riding toward the ceiling.
constexpr float limThreshold=.70f, limCeiling=.97f;
// Per-voice level. One mezzo-forte note sits near -20 dBFS RMS at gain 0.65.
constexpr float voiceLevel=.40f;
// Level of the body-filtered friction layers relative to the harmonic scaffold.
constexpr float layerLevel=2.0f;
// The waveguide wave ahead of the body filter, which lifts its upper partials.
constexpr float waveLevel=.25f;
// Ensemble: the outer pair enters first, the inner pair fills the centre.
constexpr float panBase[4]={-.92f,.92f,.35f,-.35f};
// Position of each partial in the series, 0..1, for the bow's uneven grip on the top.
constexpr auto smallestFactor=[]{
    std::array<int,maxPartials+1> t{};
    for(int k=2;k<=maxPartials;++k) {t[std::size_t(k)]=k;for(int f=2;f*f<=k;++f) if(k%f==0){t[std::size_t(k)]=f;break;}}
    return t;
}();
constexpr auto partialOrder=[]{
    std::array<float,maxPartials> t{};
    for(int i=0;i<maxPartials;++i) t[std::size_t(i)]=i<40 ? float(i)/39.f : 1.f;
    return t;
}();
// log2 of the partial number, for the body-response lookup.
const auto partialLog2=[]{
    std::array<float,maxPartials> t{};
    for(int i=0;i<maxPartials;++i) t[std::size_t(i)]=std::log2(float(i+1));
    return t;
}();
// Smoothed magnitude of the modal body at log2(Hz), cello scale.
float bodyLevel(float log2Hz) noexcept {
    const float x=std::clamp((log2Hz-5.643856f)*3.f,0.f,float(celloBands-1)-.001f);
    const int i=int(x);
    return mix(celloBand[i],celloBand[i+1],x-float(i));
}
// Friction layers ahead of the modal body, relative to the formant filter path.
constexpr float rawLayerLevel=1.0f;
// Bow hiss that reaches the microphone past the body, above about 1.5 kHz.
constexpr float airLevel=3.0f;
} // namespace

// Linear interpolation between the taps i and i+1 samples back; 1 <= i <= delaySize-2.
float Engine::Delay::tap(unsigned i,float frac) const noexcept {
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
    quadrature.fill(0);quadDelta.fill(0);rotate=shiftingPhase=false;
    for(auto& state:bodyState) state={};
    phase=.5f+.5f*random();bowPhase=.5f+.35f*random();vibPhase=.5f+.5f*random();
    drift=driftTarget=0;contact=contactTarget=0;slip=slipTarget=0;ros=rosTarget=0;
    waveBridge=waveNut=waveDC=noiseLow=noiseHigh=lastSlip=slipPulse=0;
    slide=releasePulse=scrape=turnMemory=lag=0;
    oscSin.fill(0);oscCos.fill(0);stepSin.fill(0);stepCos.fill(1);
    reversal=reversalTarget=1;pause=pauseTarget=0;slipDecay=0;idle=adapt=0;
    sticking=released=false;fresh=true;
    detune=cents;pan=p;f0=f0Step=0;refresh=0;control=0;activePartials=0;lastCount=0;
    vibRate=4.8f+.9f*random();
}

// Two round-trip branches, joined at the bow. At the rigid ends velocity reflects
// with opposite sign. Simplified velocity-dependent friction, in normalized units.
// This branch contributes contact texture; the pitch scaffold remains independent.
float Engine::Player::contactModel(const Shared& sh,float pitch,float beta,float force,float bowSpeed,float rough) noexcept {
    // Two substeps at twice the host rate; short minimum delays preserve causality.
    const float os=2*sh.sr;
    // A small correction for the phase of the loss filters.
    const float period=std::min(float(delaySize-4),std::max(5.f,os/pitch-1.0f));
    const float db=std::clamp(beta*period,1.05f,float(delaySize-2));
    const float dn=std::clamp((1-beta)*period,1.05f,float(delaySize-2));
    // The player's hand: a contact that has stopped slipping for several periods
    // is eased (stuck) or pressed (skating) until the string speaks again.
    // Without it, heavy slow bows fall silent in the top octaves.
    const float hand=adapt>0 ? 1-.9f*adapt : 1-1.5f*adapt;
    const float grasp=force*hand;
    released=false;
    float bridgeSignal=0, sliding=0;
    // Both substeps share the delay taps and the friction scale.
    const auto bi=static_cast<unsigned>(db),ni=static_cast<unsigned>(dn);
    const float bf=db-float(bi),nf=dn-float(ni);
    const float scale=1.f/(0.042f+.47f*grasp*(1+.12f*ros));
    const float hold=.80f+.19f*grasp;
    for(int sub=0;sub<2;++sub) {
        const float towardBridge=bridge.tap(bi,bf);
        const float towardNut=nut.tap(ni,nf);
        // Passive one-pole termination losses. More loss in the bridge than in the nut.
        waveBridge=smooth(waveBridge,towardBridge,.63f);
        waveNut=smooth(waveNut,towardNut,.76f);
        const float fromBridge=-.965f*waveBridge;
        const float fromNut=-.987f*waveNut;
        const float freeVelocity=fromBridge+fromNut;
        const float rel=bowSpeed-freeVelocity;
        // Steep, continuously decreasing bow table; low relative speed sticks.
        const float z=std::abs(rel)*scale;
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
        const float coupling=std::min(grip*hold,.995f);
        const float impulse=std::clamp(.5f*rel*coupling,-.6f,.6f);
        const float micro=rough*.0035f*random()*(.15f+.85f*(1-grip));
        bridge.push(std::clamp(fromNut+impulse+micro,-2.f,2.f));
        nut.push(std::clamp(fromBridge+impulse+micro,-2.f,2.f));
        bridgeSignal+=towardBridge;
    }
    if(released) idle=0;
    else idle+=1;
    if(idle*pitch>3*sh.sr) adapt=std::clamp(adapt+(sticking?1.f:-1.f)/(.05f*sh.sr),-1.f,1.f);
    else adapt-=adapt/(1.5f*sh.sr);
    slide=.5f*sliding;
    bridgeSignal*=.5f;
    waveDC=smooth(waveDC,bridgeSignal,sh.cWaveDC);
    return bridgeSignal-waveDC;
}

// Pitch-locked harmonic bridge-force scaffold. Harmonic-dependent bow-position
// comb with softened notches, rounded stick/slip edge, and morphing body resonances.
void Engine::Player::updateWeights(const Shared& sh,float pitch,float beta,float pressure,float velocity,const Parameters& p) noexcept {
    const float sr=sh.sr;
    static_assert(partials==maxPartials&&modalCount==celloModes,"table sizes");
    const float res=p.resonance;
    const bool modal=res>1.e-6f;
    const int count=std::clamp(int(.43f*sr/pitch),1,int(mix(12.f,float(modal?partials:legacyPartials),p.quality)));
    // Source slope as amplitude k^-exponent. Calibrated against the older Iowa
    // sessions with tools/measure_engine.py: at mezzo forte the cello sits near
    // a sawtooth, and from pp to ff the slope moves about 2.6 dB/oct (cello)
    // and 5 dB/oct (violin). Ponticello and pressure sharpen, tasto rounds.
    const float exponent=std::max(.45f,mix(1.08f,1.60f,p.body)
        -mix(.51f,.85f,p.body)*(velocity-.6f)
        +.72f*(.45f-p.position)
        +mix(.30f,.50f,p.body)*(.46f-pressure));
    // With the modal body the string force is the one separated from the
    // recordings: steeper on the low strings (C about k^-1.46, A about
    // k^-0.54 at ff), and about 0.3 flatter from pp to ff on every string.
    const float log2Pitch=modal ? std::log2(pitch)-sh.bodyShift : 0.f;
    const float measured=modal ? std::max(.45f,std::clamp(1.46f-.51f*(log2Pitch-6.3227f),.50f,1.50f)
        +.39f*(1-velocity)+.72f*(.45f-p.position)+.30f*(.46f-pressure)) : 0.f;
    // A soft stroke radiates less treble on the bass strings. Fade by
    // sounding pitch, so a bend does not abruptly change the register.
    const float depth=p.depth*(1-p.body);
    const float low=depth*unit((290.f-pitch)/160.f);
    const float slope=(modal?mix(exponent,measured,res):exponent)+depth*.31f+low*(.36f-.41f*velocity);
    // Let the middle strings retain some upper harmonics as the
    // fundamental crosses a strong body peak. Ease into the high register.
    const float presence=depth*(.93f*peak(pitch,196.f,61.f)-.44f*unit((pitch-236.f)/60.f))
                          *unit((pitch-115.f)/55.f);
    const float rollHz=mix(5500.f,9500.f,p.position)/(1+3*p.mute+2*p.pizzicato);

    // k^-exponent is multiplicative: twelve pow calls for the primes, products for the rest.
    std::array<float,partials+1> power{};
    power[1]=1;
    for(int k=2;k<=count;++k) {
        const int f=smallestFactor[std::size_t(k)];
        power[std::size_t(k)]=f==k ? std::pow(float(k),-slope) : power[std::size_t(f)]*power[std::size_t(k/f)];
    }
    // sin(k*pi*beta) for the bow-position comb, by rotation.
    const float combSin=std::sin(pi*beta),combCos=std::cos(pi*beta);
    float cs=combSin,cc=combCos;
    float total=0;
    std::array<float,partials> next{}, quad{};
    const float vowel=unit(.5f+.33f*std::sin(tau*bowPhase)+.55f*(pressure-.5f)+.22f*(p.speed-.5f));
    const float angle=tau*sh.driftPhase+pan*2.7f;
    const float side=std::sin(angle), front=std::cos(angle);
    const bool phaseActive=depth>1.e-6f;
    const bool updatePhase=phaseActive||rotate;
    for(int i=0;i<count;++i) {
        const float k=float(i+1),f=k*pitch;
        const float comb=.28f+.72f*std::abs(cs);
        const float turned=cs*combCos+cc*combSin;
        cc=cc*combCos-cs*combSin;cs=turned;
        float source=power[std::size_t(i+1)]*comb;
        if (i > 0) {
            const bool octave=i==1 || i==3 || i==7 || i==15;
            source*=mix(1.f,octave ? 1.f+.85f*k : .18f,p.glass);
            if (p.throat>0) {
                const float mouth=peak(f,320+520*vowel,88)+1.4f*peak(f,2280-1090*vowel,145);
                source*=mix(1.f,.17f+7.f*mouth,p.throat);
            }
            if (i<16 && p.shimmer>0)
                source*=1.f+p.shimmer*(*sh.common)[i]*(3.2f+.25f*k)*(1.f+.52f*side);
            const float sectors[]={side,front,-side,-front};
            source*=std::sqrt(1.f+.98f*p.scatter*sectors[i%4]);
            source*=mix(1.f,.17f+sh.bloom*std::min(5.f,.65f*k),p.floatiness);
        }
        // Narrow peaks vary with pitch/vibrato as harmonics move across them.
        float radiation=sh.base+sh.tilt*f*f/(f*f+sh.tiltHz*sh.tiltHz);
        for(int b=0;b<4;++b) radiation+=sh.gain[b]*peak(f,sh.center[b],sh.width[b]);
        if(low>0) {
            // Fixed frequencies, not harmonic numbers. Normalize with the
            // remaining partials before adding a short, shared body tail.
            const float bottom=peak(f,131.f,22.f);
            const float chest=peak(f,197.f,24.f);
            const float support=peak(f,390.f,54.f)+.7f*peak(f,578.f,70.f);
            radiation+=low*(mix(3.9f,.12f,p.focus)*bottom
                         +mix(.15f,6.1f,p.focus)*chest+1.6f*support);
        }
        // Broad radiated envelopes fitted to the Iowa arco octave bands.
        if(p.bass>0) radiation=mix(radiation,(.68f+2.6f*peak(f,117,51)+
            .75f*peak(f,445,130))/(1+.0008f*f),p.bass);
        if(p.viola>0) radiation=mix(radiation,(.46f+1.6f*peak(f,255,90)+
            2.3f*peak(f,462,135)+1.2f*peak(f,1780,470))/(1+.00015f*f),p.viola);
        radiation*=1+presence*unit((f-540.f)/385.f);
        const float r=f/rollHz;
        const float roll=1.f/(1.f+r*r);
        const float fade=unit((.46f*sr-f)/(.035f*sr));
        next[std::size_t(i)]=source*radiation*roll*fade;
        if(modal) {
            // The body follows the voices: leave the partial flat here and
            // normalize by what the smoothed body response will let through.
            const float flat=source*fade;
            const float heard=mix(next[std::size_t(i)],flat*bodyLevel(log2Pitch+partialLog2[std::size_t(i)]),res);
            next[std::size_t(i)]=mix(next[std::size_t(i)],flat,res);
            total+=heard*heard;
        } else
        total+=next[std::size_t(i)]*next[std::size_t(i)];
        if(phaseActive) {
            // Unit-length complex rotation. Partial phases turn by different
            // amounts across body modes, instead of lining up at each slip.
            // Interpolate both components, including when a partial retires.
            const float r1=(f-155.f)/64.f,r2=(f-410.f)/94.f,r3=(f-950.f)/230.f;
            const float t=depth*(2.5f*r1/(1+r1*r1)-2.9f*r2/(1+r2*r2)+2.1f*r3/(1+r3*r3));
            const float u=next[i]/(1+t*t);
            next[i]=u*(1-t*t);
            quad[i]=u*2*t;
        }
    }
    const float scale=.72f/std::sqrt(std::max(total,.001f));
    // Preserve fading-out partials while crossing Nyquist limit, sample-by-sample.
    for(int i=0;i<partials;++i) delta[i]=(next[i]*scale-weights[i])/weightInterval;
    if(updatePhase) {
        for(int i=0;i<partials;++i) quadDelta[i]=(quad[i]*scale-quadrature[i])/weightInterval;
    }
    shiftingPhase=rotate&&!phaseActive;
    rotate=phaseActive;
    // Partials above both the old and the new count are silent and stay untouched.
    const int needed=std::max(count,lastCount);
    activePartials=std::min(partials,(needed+lanes-1)/lanes*lanes);
    lastCount=count;
}

// sin and cos of theta, 2*theta, ... for all partials. The first lane is a
// serial rotation; the rest step by lanes*theta, which keeps the chain short.
void Engine::Player::harmonicSeries(float sn,float cs,float* s,float* c) noexcept {
    s[0]=sn;c[0]=cs;
    for(int j=1;j<lanes;++j){s[j]=s[j-1]*cs+c[j-1]*sn;c[j]=c[j-1]*cs-s[j-1]*sn;}
    const float ss=s[lanes-1],sc=c[lanes-1];
    for(int first=lanes;first<partials;first+=lanes)
        for(int j=0;j<lanes;++j) {
            const float a=s[first-lanes+j],b=c[first-lanes+j];
            s[first+j]=a*sc+b*ss;
            c[first+j]=b*sc-a*ss;
        }
}

// The friction layers pass the same body as the harmonics. Parallel resonators
// plus a high-passed path for the rising tilt; transposed direct form II.
float Engine::Player::bodyFilter(const Shared& sh,float x) noexcept {
    x+=1e-20f; // keeps the recursion out of denormals when the layer is silent
    float y=sh.base*x;
    for(int i=0;i<bodyBands;++i) {
        const auto& q=sh.body[i];
        auto& s=bodyState[i];
        const float out=q.b0*x+s[0];
        s[0]=q.b1*x-q.a1*out+s[1];
        s[1]=q.b2*x-q.a2*out;
        y+=q.gain*out;
    }
    return y;
}

float Engine::Player::tick(const Shared& sh,float pitch,float env,float velocity,const Parameters& p) noexcept {
    const float sr=sh.sr;
    const float life=p.life;
    if(control<=0) {
        control=controlInterval;
        const float n=float(controlInterval);
        // A finite conceptual bow repeatedly changes direction. Timing is distinct
        // per player and moves slowly with speed; reversal has a short pressure dip.
        const float freedom=p.swarm*sh.freeBow;
        const float clock=n*clockScale*(1-p.freeze)*(1-.18f*fatigueLoad);
        const float phaseError=leaderPhase-bowPhase;
        if(follow>0) bowPhase=wrap(1+bowPhase+follow*(1-p.freeze)*std::remainder(phaseError,1.f)*n*14/sr);
        const float previousBow=bowPhase;
        bowPhase=wrap(bowPhase+clock*(.085f+.16f*p.speed)*(1+.08f*drift+.56f*freedom*pan)/sr);
        const float motion=std::abs(std::cos(tau*bowPhase));
        reversalTarget=std::pow(motion,.35f);
        // Model speed magnitude. A narrow slowdown precedes a slower pressure
        // recovery. The difference between current and remembered load gives
        // a one-sided regrip, distinct from the incoming stroke.
        const float width=.035f+.032f*p.speed;
        pauseTarget=width*width/(width*width+motion*motion);
        vibPhase=wrap(vibPhase+clock*vibRate*(1+.08f*drift+.28f*freedom*pan)/sr);
        const float vibratoDepth=p.vibrato*(5.f+19.f*p.vibrato)*std::min(1.f,env*2.f);
        float wowCents=0;
        if(p.patina>0) {
            wow=wrap(wow+clock*(.28f+.24f*wear+.045f*contact)/sr);
            wowCents=p.patina*p.patina*(17.f*std::sin(tau*wow+.68f*drift)
                +7.f*std::sin(tau*bowPhase)+3.f*std::sin(tau*(vibPhase+wow)));
        }
        // Keep the principal on the written note while the section loses its place.
        if(chair && (p.cacophony>0 || wrongNote!=0)) {
            const float amount=p.cacophony;
            wander=wrap(wander+n*(.11f+.045f*chair+.07f*wear)*(1-p.freeze)/sr);
            const float sway=std::sin(tau*wander+.55f*contact);
            const float steps=std::round(sway*(1.f+chair*.58f));
            const float goal=amount*22.f*sway+unit((amount-.43f)/.57f)*100.f*steps;
            wrongNote=smooth(wrongNote,goal,n/(.065f*sr));
            if(amount==0 && std::abs(wrongNote)<1.e-5f) wrongNote=0;
        }
        const float caught=p.contagion*infection;
        const float panic=p.hysteria*unrest;
        const float contagionShift=caught*(.45f*neighborPitch+18*neighborVib);
        const float cents=contagionShift+panic*(86.f*std::sin(tau*wow+8*bowPhase)+40.f*contact)+detune*p.ensemble*(1+.9f*p.independence)*(1-.8f*p.intonation)+vibratoDepth*std::sin(tau*vibPhase)
            +8.f*life*drift+4.f*p.wildness*slip
            +freedom*(15.f*std::sin(tau*bowPhase)+11.f*contact)+wowCents
            +wrongNote+tuning+fatigueLoad*(12*drift-5)+p.independence*13*contact;
        offsetCents=cents;
        const float target=pitch*sh.bend*std::exp2(cents/1200.f);
        if(fresh) {f0=target;reversal=reversalTarget;pause=pauseTarget;fresh=false;}
        f0Step=(target-f0)/n;
        slipDecay=std::exp(-target/(sr*.095f));
        // Timing jitter of the slip. Its noise grows with the harmonic number, so the
        // amounts are about half of 0.2.0, where the upper partials were far weaker.
        const float jitter=.0095f*life*slip+.029f*p.wildness*slip;
        // The oscillator stands at phase+lag turns. Re-seat every phasor there
        // (no drift), then aim at where the master phase will be after this
        // block, plus the new jitter. Sum of the n coming increments below.
        const float advance=(n*f0+.5f*n*(n+1)*f0Step)/sr+(jitter-lag);
        const float here=tau*wrap(phase+lag),step=tau*advance/n;
        harmonicSeries(std::sin(here),std::cos(here),oscSin.data(),oscCos.data());
        harmonicSeries(std::sin(step),std::cos(step),stepSin.data(),stepCos.data());
        if(p.gravity>1.e-5f) {
            // Five phase speeds. Past partial 21, the bend depth is constant.
            // Rotate the existing harmonic series rather than rebuilding each phasor.
            float sine[5],cosine[5],delta[5],phaseBend[5];
            for(int j=0;j<5;++j) {
                const float speed=tau*(j+1);
                const float before=std::sin(previousBow*speed);
                delta[j]=p.gravity*(std::sin(bowPhase*speed)-before)/n;
                phaseBend[j]=p.gravity*before;
                const float angle=5*phaseBend[j];
                sine[j]=std::sin(angle);
                cosine[j]=std::cos(angle);
            }
            for(int i=1;i<activePartials;++i) {
                const int j=i%5;
                const float depth=std::min(5.f,.24f*i);
                const float angle=depth*phaseBend[j];
                const float sn=i<21 ? std::sin(angle) : sine[j];
                const float cs=i<21 ? std::cos(angle) : cosine[j];
                const float old=oscSin[i];
                oscSin[i]=old*cs+oscCos[i]*sn;
                oscCos[i]=oscCos[i]*cs-old*sn;
                const float d=delta[j]*depth;
                const float c=1-.5f*d*d;
                const float stepOld=stepSin[i];
                stepSin[i]=stepOld*c+stepCos[i]*d;
                stepCos[i]=stepCos[i]*c-stepOld*d;
            }
        }
        lag=jitter;
    }
    --control;
    f0+=f0Step;
    reversal=smooth(reversal,reversalTarget,sh.cMotion);
    pause=smooth(pause,pauseTarget,sh.cMotion);
    turnMemory=smooth(turnMemory,pause,sh.cTurn);
    const float returnStroke=p.bowChange*std::max(0.f,turnMemory-pause);
    const float unload=p.bowChange*pause;
    const float turnDip=(1.f-.26f*life*(1-reversal))*(1-.18f*unload);
    if(refresh<=0) {
        driftTarget=smooth(driftTarget,random(),.035f+.12f*life);
        contactTarget=smooth(contactTarget,random(),.15f+.18f*p.wildness);
        rosTarget=smooth(rosTarget,random(),.23f);
        refresh=weightInterval;
    }
    drift=smooth(drift,driftTarget,sh.cDrift*(1-p.freeze));
    contact=smooth(contact,contactTarget,sh.cContact*(1-p.freeze));
    ros=smooth(ros,rosTarget,sh.cRos*(1-p.freeze));
    slip=smooth(slip,slipTarget,sh.cSlip*(1-p.freeze));
    // Velocity acts on the contact here and on the spectrum in updateWeights.
    const float hand=p.pressure*(1-.18f*fatigueLoad)+life*.12f*contact+p.swarm*sh.freeBow*.32f*(2*reversal-1);
    const float shape=turnDip*(1-.40f*unload);
    const float pressure=unit(unit(hand+.32f*(velocity-.5f))*shape+.18f*returnStroke);
    const float tonePressure=unit(unit(hand)*shape+.18f*returnStroke);
    // Loading the string close to the bridge takes more force, especially
    // at high speed. Keep this adjustment out of the pitch oscillator.
    const float bite=p.bite;
    const float load=unit(pressure*(1+bite*(.21f-.38f*p.position-.22f*p.speed)));
    bowLoad=load;
    const float beta=mix(.22f,.055f,p.position)+.012f*life*drift;
    if(refresh==weightInterval) updateWeights(sh,f0,beta,tonePressure,velocity,p);
    --refresh;
    const float oldPhase=phase;
    phase=wrap(phase+f0/sr);
    if(phase<oldPhase) {
        slipTarget=random(); // new microscopic distribution at each slip event
        lastSlip=unit(.5f+.5f*random());
        slipPulse=1;
    }
    slipPulse*=slipDecay;
    // One phasor per partial, turned by its own fixed step until the next
    // control tick. Independent across partials, so the loop vectorizes.
    float product[partials];
    for(int i=0;i<activePartials;++i) {
        const float turned=oscSin[i]*stepCos[i]+oscCos[i]*stepSin[i];
        oscCos[i]=oscCos[i]*stepCos[i]-oscSin[i]*stepSin[i];
        oscSin[i]=turned;
        const float w=weights[i]+delta[i];
        weights[i]=w;
        product[i]=w*turned;
    }
    if(rotate||shiftingPhase) {
        for(int i=0;i<activePartials;++i) {
            quadrature[i]+=quadDelta[i];
            product[i]+=quadrature[i]*oscCos[i];
        }
    }
    // Four running sums each: a fixed order of additions on every compiler.
    float e0=0,e1=0,e2=0,e3=0,u0=0,u1=0,u2=0,u3=0;
    for(int i=0;i<activePartials;i+=4) {
        e0+=product[i];e1+=product[i+1];e2+=product[i+2];e3+=product[i+3];
        u0+=product[i]*partialOrder[i];u1+=product[i+1]*partialOrder[i+1];
        u2+=product[i+2]*partialOrder[i+2];u3+=product[i+3]*partialOrder[i+3];
    }
    const float even=(e0+e1)+(e2+e3),upper=(u0+u1)+(u2+u3);
    // Individual high partials are not all modulated equally by the bow.
    const float tonal=even+upper*(.13f*life*ros+.29f*p.wildness*contact);
    const float bowVelocity=(.12f+.55f*p.speed)*turnDip*(.30f+.70f*env)
        *(1+.09f*life*drift);
    const float travel=bowVelocity*(1-.98f*unload);
    const float physical=contactModel(sh,f0,beta,load,travel,p.grain);
    // Friction is not a stationary noise bed: slip velocity/context controls bursts.
    // The band opens upward toward the bridge; the body filter colours it after.
    const float white=random();
    noiseLow=smooth(noiseLow,white,sh.cNoiseLow);
    noiseHigh=smooth(noiseHigh,white,sh.cNoiseHigh);
    const float noise=noiseHigh-noiseLow;
    const float burst=.11f+.89f*slipPulse*(.35f+.65f*lastSlip);
    // A friction release excites a short, filtered scrape. The weak
    // continuous component covers strokes that stay in sliding contact.
    if(released) releasePulse=.52f+.48f*load;
    else if(releasePulse>1e-10f) releasePulse*=1-1.f/(sr*(.00036f+.00054f*load));
    else releasePulse=0;
    scrape=smooth(scrape,releasePulse,sh.cScrape);
    if(scrape<1e-12f) scrape=0;
    const float articulation=(.45f+.55f*p.speed)*(.70f+.60f*p.position);
    const float friction=(.06f+.115f*slide+1.1f*scrape)*articulation;
    const float drive=mix(burst,friction,bite)*(1-.78f*unload)+.95f*returnStroke;
    // A harder stroke also raises the rosin noise, not only the harmonics.
    const float dynamics=.55f+.75f*velocity;
    if(p.hairs>0) {
        const float probability=(40+420*load)*(.2f+.8f*lastSlip)/sr;
        hairPulse*=1-std::min(1.f,2900.f/sr);
        if(white>1-2*probability) hairPulse=.35f+.65f*std::abs(contact);
    } else hairPulse=0;
    const float texture=p.hairs*.14f*hairPulse*noise+p.grain*(.045f+.14f*p.grain)*drive*noise*dynamics
        *(1+.7f*p.wildness*std::abs(contact));
    const float physicalMix=p.grain*(.07f+.22f*p.wildness);
    const float raw=texture+waveLevel*physicalMix*soft(physical*5);
    air=texture*turnDip;
    float layers=bodyFilter(sh,raw);
    if(p.resonance>1.e-6f) layers=mix(layers,rawLayerLevel*raw,p.resonance);
    // The cello body passes less of the noise band; even out the knob across the morph.
    const float erosion=p.decayNoise*unit(.25f+env*.75f);
    const float frayed=erosion>0 ? mix(tonal,tonal*(.22f+2.6f*noise)+.16f*noise,erosion) : tonal;
    const float tone=frayed*(1-.10f*p.grain)+layerLevel*mix(1.9f,1.f,p.body)*layers;
    if(p.patina>0) {
        tapeLow=smooth(tapeLow,tone,tapeCoeff);
        tapeAir=smooth(tapeAir,air,tapeCoeff);
        air=mix(air,tapeAir,p.patina);
        const float worn=mix(tone,tapeLow,p.patina);
        const float driveAmount=p.patina*(.45f+.55f*p.patina);
        const float saturated=worn*(1+.35f*driveAmount)/(1+driveAmount*std::abs(worn));
        return saturated*turnDip*(.75f+.25f*p.speed);
    }
    return tone*turnDip*(.75f+.25f*p.speed);
}

// Parallel bandpass modes keep a short phase-dependent memory between
// fingers. Coefficients stay fixed during automation. Only the mix changes.
void Engine::Modal::design(float sr,float scale,float side) noexcept {
    for(int i=0;i<modalCount;++i) {
        const float f=celloModeHz[i]*scale;
        if(f>.45f*sr) {b0[i]=a1[i]=a2[i]=gl[i]=gr[i]=0;continue;}
        const float w=tau*f/sr,alpha=std::sin(w)/(2*celloModeQ[i]);
        b0[i]=alpha/(1+alpha);a1[i]=-2*std::cos(w)/(1+alpha);a2[i]=(1-alpha)/(1+alpha);
        gl[i]=celloModeLeft[i];
        gr[i]=mix(celloModeLeft[i],celloModeRight[i],side);
    }
}
void Engine::Modal::clear() noexcept {z1l.fill(0);z2l.fill(0);z1r.fill(0);z2r.fill(0);}
// Band-pass resonators with unit peak gain, summed with signed gains.
Stereo Engine::Modal::tick(Stereo x) noexcept {
    const float l=x.left+1e-20f,r=x.right+1e-20f; // keeps the recursions out of denormals
    float sl=0,sr=0;
    for(int i=0;i<modalCount;++i) {
        const float ul=l*b0[i],yl=ul+z1l[i];
        z1l[i]=z2l[i]-a1[i]*yl;z2l[i]=-ul-a2[i]*yl;sl+=gl[i]*yl;
        const float ur=r*b0[i],yr=ur+z1r[i];
        z1r[i]=z2r[i]-a1[i]*yr;z2r[i]=-ur-a2[i]*yr;sr+=gr[i]*yr;
    }
    return {sl,sr};
}
Stereo Engine::Mode::tick(Stereo x) noexcept {
    const auto channel=[&](float in,float& first,float& second) {
        const float u=in*b0, y=u+first;
        first=second-a1*y;
        second=-u-a2*y;
        if(std::abs(first)+std::abs(second)<1.e-23f) first=second=0;
        return y;
    };
    return {channel(x.left,z1.left,z2.left),channel(x.right,z1.right,z2.right)};
}

void Engine::prepare(double rate,std::uint32_t seed) noexcept {
    sr_=std::isfinite(rate)?std::clamp(float(rate),32000.f,96000.f):48000.f;
    seed_=seed?seed:1;paramCoeff_=coeff(sr_,.035f);
    velocityCoeff_=coeff(sr_,.060f);
    constexpr float centers[]={131.f,197.f,390.f};
    constexpr float widths[]={12.f,16.f,30.f};
    for(std::size_t i=0;i<modes_.size();++i) {
        const float w=tau*centers[i]/sr_;
        const float alpha=std::sin(w)*widths[i]/(2*centers[i]);
        modes_[i]={-2*std::cos(w)/(1+alpha),(1-alpha)/(1+alpha),alpha/(1+alpha)};
    }
    stealDecay_=1-coeff(sr_,.0018f);
    airCoeff_=1.f-std::exp(-tau*1500.f/sr_);
    dcCoeff_=coeff(sr_,.045f);
    limRelease_=coeff(sr_,.150f);limHoldSamples_=int(.050f*sr_);
    auto& s=shared_;
    s.sr=sr_;
    s.cMotion=coeff(sr_,.0007f);s.cTurn=coeff(sr_,.043f);s.cDrift=coeff(sr_,.13f);
    s.cContact=coeff(sr_,.022f);s.cRos=coeff(sr_,.007f);s.cSlip=coeff(sr_,.0035f);
    s.cNoiseLow=coeff(sr_,.0017f);s.cScrape=coeff(sr_,.000085f);s.cWaveDC=coeff(sr_,.012f);
    reset();
}
void Engine::reset() noexcept {

    room_.fill({});
    micLow_={};
    roomIndex_=roomTail_=0;
    sceneTime_=lastPitch_=0;gestureTimer_=0;
    loss_=1-std::exp(-1.f/(.65f*sr_));
    for (int i=0;i<16;++i) {
        const float angle=tau*hz(openKeys[i])/sr_;
        strings_[i]={std::sin(angle),std::cos(angle),0,0,0,true};
    }
    for(auto& v:voices_) {v.note=-1;v.held=v.sustained=false;v.env=0;v.age=0;}
    for(auto& m:modes_) m.z1=m.z2={};
    modal_.clear();modalBody_=modalSide_=-1;modalIdle_=true;airLow_={};
    harmonyDirty_=true;shared_.driftPhase=0;
    stolen_={};releases_=0;
    current_=targets_;counter_=0;dcL_=dcR_=0;
    bend_=bendTarget_;limEnv_=0;limGain_=1;limHold_=0;
    control_=0;bodyNow_=-1;
    updateShared();
}
void Engine::setParameters(Parameters p) noexcept {
    p.body=unit(p.body);p.pressure=unit(p.pressure);p.speed=unit(p.speed);p.position=unit(p.position);
    p.grain=unit(p.grain);p.wildness=unit(p.wildness);p.life=unit(p.life);p.vibrato=unit(p.vibrato);
    p.ensemble=unit(p.ensemble);p.width=unit(p.width);p.gain=unit(p.gain);
    p.attack=safeRange(p.attack,.015f,12.f,.65f);p.release=safeRange(p.release,.03f,18.f,1.4f);
    p.bite=unit(p.bite,0.f);p.bowChange=unit(p.bowChange,0.f);
    p.depth=unit(p.depth,0.f);p.focus=unit(p.focus);p.resonance=unit(p.resonance,0.f);
    p.glass=unit(p.glass,0); p.throat=unit(p.throat,0);
    p.shimmer=unit(p.shimmer,0); p.scatter=unit(p.scatter,0);
    p.floatiness=unit(p.floatiness,0); p.swarm=unit(p.swarm,0); p.patina=unit(p.patina,0);
    p.cacophony=unit(p.cacophony,0);
    p.intonation=unit(p.intonation,0);
    p.leader=unit(p.leader,0);
    p.fatigue=unit(p.fatigue,0);
    p.independence=unit(p.independence,0);
    p.gravity=unit(p.gravity,0);
    p.memory=unit(p.memory,0);
    p.timeSlip=unit(p.timeSlip,0);
    p.sympathy=unit(p.sympathy,0);
    p.decayNoise=unit(p.decayNoise,0);
    p.freeze=unit(p.freeze,0);
    p.orchestra=unit(p.orchestra,0);
    p.pizzicato=unit(p.pizzicato,0);
    p.tremolo=unit(p.tremolo,0);
    p.spiccato=unit(p.spiccato,0);
    p.mute=unit(p.mute,0);
    p.hairs=unit(p.hairs,0);
    p.slide=unit(p.slide,0);
    p.distance=unit(p.distance,0);
    p.bass=unit(p.bass,0);
    p.viola=unit(p.viola,0);
    p.sleepwalk=unit(p.sleepwalk,0);
    p.contagion=unit(p.contagion,0);
    p.ghosts=unit(p.ghosts,0);
    p.aging=unit(p.aging,0);
    p.horror=unit(p.horror,0);
    p.hysteria=unit(p.hysteria,0);
    p.mic=unit(p.mic,.5f);
    p.quality=unit(p.quality,1);
    for(auto& seat:p.seats) seat=safeRange(seat,-1,1,0);
    targets_=p;
}
void Engine::setPitchBend(float semitones) noexcept {bendTarget_=safeRange(semitones,-24.f,24.f,0.f);}
void Engine::setSustain(bool down) noexcept {
    harmonyDirty_=true;
    sustain_=down;
    if(!down) for(auto& v:voices_) if(v.sustained){v.sustained=false;v.held=false;}
}

// Control-rate work shared by all players: nothing here depends on a voice.
void Engine::updateShared() noexcept {
    auto& s=shared_;
    const auto& p=current_;
    bend_=smooth(bend_,bendTarget_,.12f);
    s.bend=std::exp2(bend_/12.f);
    releaseCoeff_=coeff(sr_,(p.release+2.6f*p.glass+3.4f*p.floatiness)*.19f);
    // Rosin hiss reaches higher near the bridge.
    s.cNoiseHigh=1.f-std::exp(-tau*mix(2600.f,9000.f,p.position)/sr_);
    // The modal body scales as a whole towards the violin (about a twelfth).
    s.bodyShift=p.body*1.459432f;
    const float side=.25f+.75f*p.width;
    if(p.resonance>1.e-6f&&(std::abs(p.body-modalBody_)>1e-5f||std::abs(side-modalSide_)>1e-4f)) {
        modal_.design(sr_,std::exp2(s.bodyShift),side);
        modalBody_=p.body;modalSide_=side;
    }
    if(std::abs(p.body-bodyNow_)<1e-5f) return;
    bodyNow_=p.body;
    // Resonances slide between the instruments, so the middle is a viola-like
    // body of its own instead of a crossfade of two spectra.
    s.base=mix(cello.base,violin.base,p.body);
    s.tilt=mix(cello.tilt,violin.tilt,p.body);
    s.tiltHz=geo(cello.tiltHz,violin.tiltHz,p.body);
    for(int i=0;i<4;++i) {
        s.center[i]=geo(cello.center[i],violin.center[i],p.body);
        s.width[i]=geo(cello.width[i],violin.width[i],p.body);
        s.gain[i]=mix(cello.gain[i],violin.gain[i],p.body);
        // Band-pass with unit peak gain. peak() falls to 0.707 at 0.64 widths.
        const float w=tau*std::min(s.center[i],.45f*sr_)/sr_;
        const float q=s.center[i]/(1.29f*s.width[i]);
        const float alpha=std::sin(w)/(2*q),a0=1+alpha;
        s.body[i]={alpha/a0,0,-alpha/a0,-2*std::cos(w)/a0,(1-alpha)/a0,s.gain[i]};
    }
    const float w=tau*s.tiltHz/sr_,cw=std::cos(w),alpha=std::sin(w)/(2*.7071f),a0=1+alpha;
    s.body[4]={(1+cw)/(2*a0),-(1+cw)/a0,(1+cw)/(2*a0),-2*cw/a0,(1-alpha)/a0,s.tilt};
}

void Engine::setStage(int desk, int desks) noexcept {
    desks_ = std::clamp(desks, 0, 4);
    desk_ = std::clamp(desk, 0, std::max(0, desks_-1));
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
    for (auto& old:voices_) if (!old.held) old.damped=true;
    v->remembered=lastPitch_;
    v->stumble=0;
    lastPitch_=hz(midi);
    v->correction=v->correctionGoal=0;
    v->seat=v->seatGoal=unit((midi-36)/36.f);
    v->time=v->releaseTime=0;
    v->accent=unit(velocity);
    v->damped=false;
    harmonyDirty_=true;
    v->last={};
    v->note=midi;v->pitch=hz(midi);v->velocity=unit(velocity);v->env=0;v->held=true;v->sustained=false;v->age=++counter_;
    v->targetPitch=v->pitch;v->targetVelocity=v->velocity;v->shiftLeft=0;
    const auto s=scrambled(seed_^std::uint32_t(v->age)^std::uint32_t(midi*173));
    // Four desks: detune in cents at full ensemble, and a seat in the panorama.
    const float a=float((s>>8)&255)/255.f,b=float((s>>16)&255)/255.f,c=float(s>>24)/255.f;
    v->players[0].init(scrambled(s),-2.0f-a*2.f,panBase[0]+.10f*(a-.5f));
    v->players[1].init(scrambled(s^0x9e3779b9u),2.8f+4.f*a,panBase[1]+.10f*(b-.5f));
    v->players[2].init(scrambled(s^0x85ebca6bu),-6.5f-3.f*b,panBase[2]+.16f*(c-.5f));
    v->players[3].init(scrambled(s^0xc2b2ae35u),8.0f+3.5f*c,panBase[3]+.16f*(a-.5f));
    // Each key recalls the same tape, independent of voice allocation.
    for(int i=0;i<playersPerVoice;++i) {
        auto& player=v->players[i];
        const auto key=scrambled(unsigned(midi)*257u+unsigned(i)+1u);
        player.hairPulse=player.infection=player.unrest=player.neighborVib=player.neighborPitch=0;
        player.chair=i;
        player.wrongNote=0;
        player.wander=float((key>>8)&255u)/256.f;
        player.wear=float(key&255u)/255.f;
        player.onset=.65f+float((key>>8)&255u)/340.f;
        player.wow=float(key>>16)/65536.f;
        player.tapeLow=player.tapeAir=0;
        player.tapeCoeff=1-std::exp(-tau*(950.f+2300.f*player.wear)/sr_);
    }
    if (desks_) {
        // Each desk occupies a contiguous arc. Interleave voice slots within each
        // player's region so the first four simultaneous notes span that region.
        constexpr int order[] = {4,10,1,7,5,11,0,6,3,9,2,8};
        static_assert(std::size(order) == polyphony);
        const int row = order[v-voices_.data()];
        for (int i=0; i<playersPerVoice; ++i) {
            const int slot = (desk_*playersPerVoice+i)*int(polyphony)+row;
            const float x = 2.f*(slot+.5f)/(desks_*playersPerVoice*polyphony)-1.f;
            v->players[i].pan = std::sin(1.53f*x);
        }
    }
}
bool Engine::legato(int from,int to,float velocity) noexcept {
    if(from<minNote||from>maxNote||to<minNote||to>maxNote
       ||!std::isfinite(velocity)||velocity<=0) return false;
    Voice* v=nullptr;
    for(auto& a:voices_) {
        if(a.note==from && a.held && !a.sustained && (!v||a.age>v->age)) v=&a;
    }
    if(!v) return false;
    // Keep bow, waveguide, vibrato and envelope running. Larger intervals
    // suggest crossing a string, so avoid an extended pitch sweep.
    if (from!=to) {
        harmonyDirty_=true;
        v->time=0;
        v->accent=unit(velocity);
    }
    v->note=to;
    v->age=++counter_;
    v->targetVelocity=unit(velocity);
    v->targetPitch=hz(to);
    v->shiftLeft=int(sr_*((std::abs(to-from)<=4 ? .018f : .005f)+
                     (from==to ? 0.f : current_.slide*.24f)));
    v->pitchStep=(v->targetPitch-v->pitch)/float(v->shiftLeft);
    return true;
}
void Engine::noteOff(int midi) noexcept {
    harmonyDirty_=true;
    for(auto& v:voices_) if(v.note==midi&&v.held) {
        if(sustain_) v.sustained=true;
        else v.held=false;
    }
}
void Engine::allNotesOff() noexcept {harmonyDirty_=true;for(auto& v:voices_){v.held=false;v.sustained=false;}}
std::size_t Engine::activeVoices() const noexcept {
    return std::count_if(voices_.begin(),voices_.end(),[](const auto& v){return v.note>=0;});
}
// Compare nominal harmonic frequencies only at key changes. A shared bend
// preserves ratios and the players' vibratos cannot retrigger the match.
void Engine::updateHarmony() noexcept {
    int bass=maxNote, count=0;
    for (const auto& v:voices_) if (v.held) {
        bass=std::min(bass,v.note);
        ++count;
    }
    // Cents from equal temperament, anchored to the lowest held key.
    constexpr float just[]={0,0,3.91f,15.64f,-13.69f,-1.96f,0,1.96f,13.69f,-15.64f,0,-11.73f};
    for (auto& voice:voices_) {
        if (voice.held) {
            int rank=0;
            for (const auto& v:voices_) if (v.held && v.note<voice.note) ++rank;
            voice.seatGoal=count>1 ? std::round(3.f*rank/(count-1))/3.f : unit((voice.note-36)/36.f);
            voice.correctionGoal=just[(voice.note-bass)%12];
        }
        voice.common.fill(0);
        voice.recall=0;
        if (voice.note<0) continue;
        for (const auto& other:voices_) {
            if (!other.held || other.note==voice.note) continue;
            const float ratio=voice.targetPitch/other.targetPitch;
            for (int k=2; k<=16; ++k) {
                const float harmonic=k*ratio;
                const float nearest=std::round(harmonic);
                if (nearest<1 || nearest>16) continue;
                const float match=unit(1.f-std::abs(harmonic-nearest)/(.018f*nearest));
                if(!voice.held && k<=6) voice.recall=std::max(voice.recall,match);
                if(!voice.held) continue;
                voice.common[k-1]=std::max(voice.common[k-1],match);
            }
        }
    }

    for (int i=0;i<16;++i) {
        strings_[i].open=true;
        for (const auto& v:voices_) if(v.held && v.note==openKeys[i]) strings_[i].open=false;
    }
    harmonyDirty_=false;
}

void Engine::spreadGestures() noexcept {
    // Neighbourhoods follow the four stereo sectors, not allocation order.
    float vibrato[4]{}, pitch[4]{}, weight[4]{}, tension[4]{};
    auto sector=[&](const Voice& v, const Player& p) {
        const float row=3*v.seat;
        const int i=std::clamp(int(row),0,2);
        const float seat=mix(current_.seats[i],current_.seats[i+1],row-i);
        return std::clamp(int(2+2*mix(p.pan,seat+.22f*p.pan,current_.orchestra)),0,3);
    };
    for(auto& v:voices_) if(v.held) for(auto& p:v.players) {
        if(p.fresh) continue;
        const int k=sector(v,p);
        vibrato[k]+=std::sin(tau*p.vibPhase);
        pitch[k]+=p.offsetCents;
        tension[k]=std::max(tension[k],p.unrest);
        weight[k]+=1;
    }
    const float t=std::fmod(sceneTime_,10.f);
    for(auto& v:voices_) if(v.held) for(auto& p:v.players) {
        const int k=sector(v,p);
        int near=k;
        for(int j=k-1;j>=0;--j) if(weight[j]>0) {near=j;break;}
        const float divisor=std::max(1.f,weight[near]);
        p.neighborPitch=std::clamp(pitch[near]/divisor,-45.f,45.f);
        p.neighborVib=vibrato[near]/divisor;
        const float seed=t<2.8f && near==k ? 1.f : 0.f;
        const float trigger=near<k && tension[near]>.42f ? 1.f : seed;
        p.unrest=smooth(p.unrest,trigger,128.f/(sr_*.65f));
        p.infection=smooth(p.infection,unit(t-1.1f*k),128.f/(sr_*.36f));
    }
}

Stereo Engine::tick() noexcept {
#define JOUSI_SMOOTH(f) current_.f=smooth(current_.f,targets_.f,paramCoeff_)
    JOUSI_SMOOTH(body);JOUSI_SMOOTH(pressure);JOUSI_SMOOTH(speed);JOUSI_SMOOTH(position);
    JOUSI_SMOOTH(grain);JOUSI_SMOOTH(wildness);JOUSI_SMOOTH(life);JOUSI_SMOOTH(vibrato);
    JOUSI_SMOOTH(ensemble);JOUSI_SMOOTH(width);JOUSI_SMOOTH(attack);JOUSI_SMOOTH(release);JOUSI_SMOOTH(gain);
    JOUSI_SMOOTH(bite);JOUSI_SMOOTH(bowChange);
    JOUSI_SMOOTH(glass);JOUSI_SMOOTH(throat);JOUSI_SMOOTH(shimmer);
    JOUSI_SMOOTH(scatter);JOUSI_SMOOTH(floatiness);JOUSI_SMOOTH(swarm);JOUSI_SMOOTH(patina);
    JOUSI_SMOOTH(depth);JOUSI_SMOOTH(focus);JOUSI_SMOOTH(resonance);
    JOUSI_SMOOTH(cacophony);
    JOUSI_SMOOTH(intonation);
    JOUSI_SMOOTH(leader);
    JOUSI_SMOOTH(fatigue);
    JOUSI_SMOOTH(independence);
    JOUSI_SMOOTH(gravity);
    JOUSI_SMOOTH(memory);
    JOUSI_SMOOTH(timeSlip);
    JOUSI_SMOOTH(sympathy);
    JOUSI_SMOOTH(decayNoise);
    JOUSI_SMOOTH(freeze);
    JOUSI_SMOOTH(orchestra);
    JOUSI_SMOOTH(pizzicato);
    JOUSI_SMOOTH(tremolo);
    JOUSI_SMOOTH(spiccato);
    JOUSI_SMOOTH(mute);
    JOUSI_SMOOTH(hairs);
    JOUSI_SMOOTH(slide);
    JOUSI_SMOOTH(mic);
    JOUSI_SMOOTH(distance);
    JOUSI_SMOOTH(bass);
    JOUSI_SMOOTH(viola);
    JOUSI_SMOOTH(sleepwalk);
    JOUSI_SMOOTH(contagion);
    JOUSI_SMOOTH(ghosts);
    JOUSI_SMOOTH(aging);
    JOUSI_SMOOTH(horror);
    JOUSI_SMOOTH(hysteria);
    JOUSI_SMOOTH(quality);
    for(int i=0;i<4;++i) JOUSI_SMOOTH(seats[i]);
#undef JOUSI_SMOOTH
    if(current_.contagion>0 || current_.hysteria>0) {
        sceneTime_=std::fmod(sceneTime_+1.f/sr_,10.f);
        if(gestureTimer_--<=0) { spreadGestures(); gestureTimer_=127; }
    }
    if(control_<=0){control_=controlInterval;updateShared();}
    --control_;
    if (harmonyDirty_) updateHarmony();
    shared_.driftPhase=wrap(shared_.driftPhase+.19f/sr_);
    Stereo out=stolen_,air{};
    const bool modal=current_.resonance>1.e-6f;
    stolen_.left=std::abs(stolen_.left)>1e-10f ? stolen_.left*stealDecay_ : 0;
    stolen_.right=std::abs(stolen_.right)>1e-10f ? stolen_.right*stealDecay_ : 0;
    // Ensemble brings the players in one after another: 0 is a soloist in the
    // centre, 0.5 a duo at the sides, 1 four desks across the panorama.
    const float e=current_.ensemble;
    const float share[playersPerVoice]={1.f,std::min(1.f,2*e),std::clamp(2*e-.5f,0.f,1.f),std::clamp(2*e-1,0.f,1.f)};
    float power=0;
    for(float g:share) power+=g*g;
    const float norm=1/std::sqrt(power);
    float gl[playersPerVoice],gr[playersPerVoice];
    const float attackStep=1/(sr_*current_.attack);
    for(auto& v:voices_) {
        if(v.note<0)continue;
        v.time+=1.f/sr_;
        v.seat=smooth(v.seat,v.seatGoal,18.f/sr_);
        v.correction=smooth(v.correction,v.correctionGoal,12.f/sr_);
        if (!v.held) v.releaseTime+=1.f/sr_;
        shared_.common=&v.common;
        shared_.freeBow=1.f-v.accent*unit(1.f-2.5f*v.time);
        shared_.bloom=.52f*unit(v.time*.48f)+.48f*unit(v.releaseTime*3.f);
        if(v.shiftLeft>0) {
            v.pitch+=v.pitchStep;
            if(--v.shiftLeft==0) v.pitch=v.targetPitch;
        }
        if(v.velocity!=v.targetVelocity) {
            v.velocity=smooth(v.velocity,v.targetVelocity,velocityCoeff_);
            if(std::abs(v.targetVelocity-v.velocity)<.00025f) v.velocity=v.targetVelocity;
        }
        if(v.held)v.env=std::min(1.f,v.env+attackStep);
        else {
            v.env*=1-releaseCoeff_/(1+3*current_.memory);
            if(v.recall>0 && current_.memory>0) {
                const float resonance=.32f*current_.memory*v.recall*std::exp(-v.releaseTime/3.f);
                v.env+=std::max(0.f,resonance-v.env)*8.f/sr_;
            }
            if (v.damped) v.env*=1-(current_.glass+current_.floatiness)*6.f/sr_;
            if(v.env<.00008f){v.note=-1;v.env=0;continue;}
        }
        const float env=v.env*v.env*(3-2*v.env); // click-free, S-shaped swell
        float envelope=env;
        if(current_.pizzicato>0) {
            const float length=mix(.50f,.12f,unit((v.pitch-80)/160));
            const float pluck=unit(v.time*550)*std::exp(-2.302585f*v.time/length);
            envelope=mix(env,pluck,current_.pizzicato);
        }
        if(current_.tremolo>0 || current_.spiccato>0) {
            const float pulse=.5f+.5f*std::cos(tau*v.time*(6+5*current_.speed));
            envelope*=mix(1.f,.26f+.74f*pulse,current_.tremolo);
            envelope*=mix(1.f,pulse*pulse*pulse,current_.spiccato);
        }
        const float gain=envelope*(.16f+.84f*v.velocity)*voiceLevel*current_.gain*norm;
        Parameters local=current_;
        const float age=unit(v.time/14.f);
        local.patina=unit(local.patina+local.aging*age);
        local.mute=unit(local.mute+.6f*local.aging*age);
        local.position=mix(local.position,1.f,local.horror);
        local.vibrato=mix(local.vibrato,1.f,local.horror);
        local.cacophony=unit(local.cacophony+local.horror*.75f);
        local.ghosts=current_.ghosts;
        if(local.sleepwalk>0 && v.remembered>0) {
            const float beat=std::sin(tau*(v.time*.31f+.137f*v.note));
            v.stumble=smooth(v.stumble,unit((beat-.72f)*4),12.f/sr_);
        }
        const float section=local.orchestra;
        if(section>0) {
            local.bass=std::max(local.bass,section*unit(1-3*v.seat));
            local.viola=std::max(local.viola,section*unit(1-std::abs(3*v.seat-2)));
            local.body=mix(local.body,v.seat,section);
            local.speed=mix(local.speed,.28f+.47f*v.seat,section);
            local.position=mix(local.position,.22f+.4f*v.seat,section);
            local.depth=mix(local.depth,1-v.seat,section);
        }
        if(local.slide>0 && v.shiftLeft>0) local.grain=unit(local.grain+.45f*local.slide);
        const float index=3*v.seat;
        const int row=std::clamp(int(index),0,2);
        const float place=mix(local.seats[row],local.seats[row+1],index-row);
        v.last={};
        for(int i=0;i<playersPerVoice;++i) {
            if(share[i]<1e-4f) continue;
            auto& player=v.players[i];
            // The first player moves out of the centre as the second arrives.
            const float seat=mix(player.pan*(i==0?share[1]:1.f),place+.22f*player.pan,section);
            const float pan=std::clamp((seat+.7f*(.5f-current_.mic))*current_.width,-1.f,1.f);
            gl[i]=share[i]*std::sqrt(.5f*(1-pan));
            gr[i]=share[i]*std::sqrt(.5f*(1+pan));
            if(player.control<=0) {
                player.tuning=v.correction*local.intonation;
                player.fatigueLoad=local.fatigue*unit(v.time/24.f);
                player.clockScale=std::max(.08f,1+(.35f*local.independence+.68f*local.timeSlip
                    +(i ? .52f*local.cacophony : 0.f))*player.pan);
                player.follow=i==0 ? 0 : local.leader*(1-local.independence)*(1-local.cacophony);
                player.leaderPhase=v.players[0].bowPhase-.004f*i;
            }
            const float delay=i*(.009f*local.leader+.033f*local.independence+.045f*local.cacophony);
            const float arrival=delay>0 ? unit((v.time-delay)*100) : 1;
            const float a=player.tick(shared_,mix(v.pitch,v.remembered,v.stumble*local.sleepwalk),env,v.velocity,local)*gain*arrival;
            const float start=mix(1.f,player.onset,current_.patina*unit(1-v.time*4.f));
            v.last.left+=a*start*gl[i];v.last.right+=a*start*gr[i];
            if(modal){const float h=player.air*gain*start*arrival;air.left+=h*gl[i];air.right+=h*gr[i];}
        }
        out.left+=v.last.left;out.right+=v.last.right;
        releases_+=v.players[0].released;
    }
    const float depth=current_.depth*(1-current_.body);
    if(depth>1.e-6f) {
        const float f=current_.focus;
        const float gains[]={.14f*(1-f),.14f*f,.08f};
        Stereo tail{};
        for(std::size_t i=0;i<modes_.size();++i) {
            const auto m=modes_[i].tick(out);
            tail.left+=m.left*gains[i];tail.right+=m.right*gains[i];
        }
        out.left+=depth*(tail.left-.05f*out.left);
        out.right+=depth*(tail.right-.05f*out.right);
    } else {
        for(auto& m:modes_) m.z1=m.z2={};
    }
    if(current_.resonance>1.e-6f) {
        const Stereo wet=modal_.tick(out);
        out.left=mix(out.left,wet.left,current_.resonance);
        out.right=mix(out.right,wet.right,current_.resonance);
        // The hiss of the hair is heard directly as well, not only through the body.
        airLow_.left=smooth(airLow_.left,air.left,airCoeff_);airLow_.right=smooth(airLow_.right,air.right,airCoeff_);
        out.left+=airLevel*current_.resonance*(air.left-airLow_.left);
        out.right+=airLevel*current_.resonance*(air.right-airLow_.right);
        modalIdle_=false;
    } else if(!modalIdle_) {modal_.clear();airLow_={};modalIdle_=true;}
    if(current_.sympathy>1.e-6f) {
        stringsActive_=true;
        const float excitation=(out.left+out.right)*.5f;
        Stereo echo{};
        for (int i=0;i<16;++i) {
            auto& m=strings_[i];
            m.coupling=smooth(m.coupling,m.open ? 1.f : 0.f,60.f/sr_);
            const float rotated=m.cosine*m.real-m.sine*m.imag;
            m.imag=(1-loss_)*(m.sine*m.real+m.cosine*m.imag);
            m.real=(1-loss_)*rotated+loss_*excitation*m.coupling;
            const float pan=i/15.f;
            echo.left+=pan*m.real;
            echo.right+=(1-pan)*m.real;
        }
        out.left+=current_.sympathy*2.8f*echo.left;
        out.right+=current_.sympathy*2.8f*echo.right;
    }
    if(stringsActive_ && current_.sympathy<=1.e-6f) {
        for(auto& m:strings_) m.real=m.imag=0;
        stringsActive_=false;
    }
    if(current_.distance>0 || current_.ghosts>0 || roomTail_>0) {
        if(current_.distance>0 || current_.ghosts>0) roomTail_=32768;
        else --roomTail_;
        const auto tap=[&](float seconds){return room_[(roomIndex_-unsigned(seconds*sr_))&32767];};
        const auto early=tap(.031f), late=tap(.057f), ghost=tap(.323f);
        const float d=current_.distance;
        micLow_.left=smooth(micLow_.left,out.left,1-.87f*d);
        micLow_.right=smooth(micLow_.right,out.right,1-.87f*d);
        room_[roomIndex_]=roomTail_==32768 ?
            Stereo{out.left+.61f*ghost.right,out.right+.61f*ghost.left} : Stereo{};
        roomIndex_=(roomIndex_+1)&32767;
        out.left=(1-.48f*d)*micLow_.left+d*(.22f*early.right+.14f*late.left)+current_.ghosts*.4f*ghost.right;
        out.right=(1-.48f*d)*micLow_.right+d*(.22f*late.left+.14f*early.right)+current_.ghosts*.4f*ghost.left;
    }
    dcL_=smooth(dcL_,out.left,dcCoeff_);dcR_=smooth(dcR_,out.right,dcCoeff_);
    out.left-=dcL_;out.right-=dcR_;
    if(!std::isfinite(out.left)||!std::isfinite(out.right)){reset();return {};}
    // Stereo-linked limiter without lookahead or latency. Below the threshold
    // the output is exactly linear; above it the gain follows the peak at once,
    // holds for 50 ms and recovers slowly, so a dense chord is turned down
    // instead of distorted.
    const float level=std::max(std::abs(out.left),std::abs(out.right));
    if(level>=limEnv_) {limEnv_=level;limHold_=limHoldSamples_;}
    else if(limHold_>0) --limHold_; // peak hold: no gain ripple between the periods of a held chord
    else limEnv_=smooth(limEnv_,level,limRelease_);
    if(limEnv_>limThreshold) {
        const float range=limCeiling-limThreshold;
        limGain_=(limThreshold+range*std::tanh((limEnv_-limThreshold)/range))/limEnv_;
        out.left*=limGain_;out.right*=limGain_;
    } else limGain_=1;
    return out;
}
void Engine::process(float* l,float* r,std::size_t n) noexcept {
    for(std::size_t i=0;i<n;++i){const auto s=tick();if(l)l[i]=s.left;if(r)r[i]=s.right;}
}
} // namespace jousi
