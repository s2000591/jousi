#pragma once
#include "BackRows.hpp"
#include "ZPlane.hpp"
#include <algorithm>
#include <cmath>
#include <memory>

namespace jousi {
// Allocate desks only in prepare. A single desk with expression off is the stock Engine.
class Performance {
public:
    enum Source { Vibrato, Direction, Dissonance, Synchrony, Chaos, Wheel, Expression, Pressure, Spread, Sources };
    enum Destination { X, Y, Resonance, Drive, Mix, Shift, Destinations };
    void route(Source source, Destination dest, float amount) noexcept {
        if (unsigned(source)>=Sources || unsigned(dest)>=Destinations) return;
        matrix_[source][dest]=std::isfinite(amount) ? std::clamp(amount,-1.f,1.f) : 0;
        routed_=false;
        for (const auto& row:matrix_) for (float value:row) routed_|=value!=0;
    }
    void midiCC(int number, int value) noexcept {
        if (number==1 || number==11)
            sources_[number==1 ? Wheel : Expression]=std::clamp(value,0,127)/127.f;
    }
    void prepare(double rate, std::uint32_t seed, Parameters p, float bend,
                 int desks = 1, bool performer = false,
                 bool stage = false, float surge = 0.f, int model = -1, float sweepSeconds = 0.f) {
        sources_.fill(0);
        offsets_.fill(0);
        chaos_=.371;
        nextChaos_=0;
        count_ = std::clamp(desks, 1, 4);
        engines_ = std::make_unique<Engine[]>(count_);
        rate_ = std::isfinite(rate) ? std::clamp(float(rate), 32000.f, 96000.f) : 48000.f;
        model_ = model >= 0 && model < modelCount() ? model : -1;
        sweep_ = std::isfinite(sweepSeconds) && sweepSeconds > 0 ? rate_*sweepSeconds : 0;
        dry_.fill({});
        fadeIn_=1;
        setFilterTargets(p);
        controls_ = target_;
        pressureMod_ = spreadMod_ = 0;
        if (model_ >= 0) {
            for (auto& filter : filters_) {
                filter.prepare(rate_);
                filter.setMode(model_);
            }
        }
        base_ = p;
        rows_.prepare(rate_,p.rear);
        performer_ = performer;
        stage_ = stage;
        surge_ = std::isfinite(surge) ? std::clamp(surge, 0.f, 1.f) : 0.f;
        bend_ = std::isfinite(bend) ? bend : 0.f;
        clock_ = 0;
        note_ = -1;
        age_ = 0;
        for (int i = 0; i < count_; ++i) {
            engines_[i].setParameters(parameters(i));
            engines_[i].setStage(i, stage_ ? count_ : 0);
            engines_[i].setPitchBend(tuning(i));
            engines_[i].prepare(rate_, seed + 0x9e3779b9u*i);
        }
    }

    static constexpr int modelCount() { return detail::ZPlane::numCubes(); }
    static const char* modelName(int i) { return detail::ZPlane::cube(i).name; }
    int latency() const noexcept { return model_ < 0 ? 0 : detail::ZPlane::latency(); }

    void setBend(float value) noexcept {
        bend_=std::isfinite(value) ? value : 0;
        for(int i=0;i<count_;++i) engines_[i].setPitchBend(tuning(i));
    }
    void setPerformer(bool enabled) noexcept {
        if(enabled!=performer_) { allNotesOff(); performer_=enabled; }
    }
    // A prepared stereo insert keeps its latency when the model changes.
    void selectFilter(int index) noexcept {
        if(model_<0 || index<0 || index>=modelCount() || index==model_) return;
        model_=index;
        for(auto& f:filters_) { f.reset(); f.setMode(index); }
        fadeIn_=0;
    }
    void setParameters(Parameters p) noexcept {
        setFilterTargets(p);
        base_=p;
        rows_.setAmount(p.rear);
        for (int i=0; i<count_; ++i) engines_[i].setParameters(parameters(i));
    }
    void setSustain(bool down) noexcept {
        for (int i=0; i<count_; ++i) engines_[i].setSustain(down);
    }

    // In performer mode overlapping keys form a single last-note-priority line.
    void noteOn(int key, float velocity) noexcept {
        if (!valid(key, velocity)) return;
        if (velocity <= 0) { noteOff(key); return; }
        if (performer_ && note_ >= 0) {
            legato(note_, key, velocity);
            return;
        }
        for (int i = 0; i < count_; ++i) engines_[i].noteOn(key, velocity);
        if (performer_) gesture(key, velocity, true);
    }

    bool legato(int from, int to, float velocity) noexcept {
        if (!valid(from, velocity) || !valid(to, velocity) || velocity <= 0 || (performer_ && from != note_)) return false;
        const bool stroke = performer_ && (to == from || std::abs(to-from) >= 7 ||
                                           velocity > velocity_ + .22f);
        if (stroke) {
            noteOff(from);
            noteOn(to, velocity);
            return true;
        }
        for (int i = 0; i < count_; ++i)
            if (!engines_[i].legato(from, to, velocity)) return false;
        if (performer_) gesture(to, velocity, false);
        return true;
    }

    void dynamics(int key, float velocity) noexcept {
        if (!valid(key, velocity) || velocity <= 0) return;
        for (int i = 0; i < count_; ++i) engines_[i].legato(key, key, velocity);
        if (performer_ && key == note_) velocity_ = std::min(velocity, 1.f);
    }

    // Optional score hint, refreshed by the host. Live input needs no lookahead.
    void anticipate(float seconds, int next) noexcept {
        if (!performer_) return;
        const float lead = next < 0 ? .32f : .14f;
        const float amount = std::clamp(1.f-seconds/lead, 0.f, 1.f);
        lift_ = amount * (next < 0 ? 1.f : next == note_ || std::abs(next-note_) >= 7 ? .65f : .15f);
    }

    void noteOff(int key) noexcept {
        for (int i = 0; i < count_; ++i) engines_[i].noteOff(key);
        if (key == note_) note_ = -1;
    }
    void allNotesOff() noexcept {
        for (int i = 0; i < count_; ++i) engines_[i].allNotesOff();
        note_ = -1;
    }

    Stereo tick() noexcept {
        Stereo mix{};
        const bool update = performer_ && note_ >= 0 && age_ % 128 == 0;
        for (int i = 0; i < count_; ++i) {
            if (update || (surge_ > 0 && clock_%128 == 0)) {
                engines_[i].setParameters(parameters(i));
                if (surge_ > 0) engines_[i].setPitchBend(tuning(i));
            }
            const Stereo s = engines_[i].tick();
            const float pan = stage_ ? 0.f : .25f*seat(i);
            mix.left += s.left*(1-pan);
            mix.right += s.right*(1+pan);
        }
        ++age_;
        ++clock_;
        const Stereo input = rows_.tick({mix.left/count_, mix.right/count_});
        if (model_ < 0) return input;
        const auto frame = clock_-1;
        if (frame % 16 == 0) updateFilter(frame);
        auto& delayed = dry_[frame % dry_.size()];
        const Stereo dry = delayed;
        delayed = input;
        fadeIn_=std::min(1.f,fadeIn_+100.f/rate_);
        const float wet = fadeIn_*std::clamp(controls_.mix+offsets_[Mix],0.f,1.f);
        auto channel = [wet](detail::ZPlane& filter, float sample, float clean) {
            const float colored = filter.process(sample);
            return clean*(1-wet) + wet*std::clamp(colored,-1.f,1.f);
        };
        return {channel(filters_[0],input.left,dry.left),
                channel(filters_[1],input.right,dry.right)};
    }
    void process(float* left, float* right, std::size_t frames) noexcept {
        for (std::size_t i = 0; i < frames; ++i) {
            const Stereo s = tick();
            if (left) left[i] = s.left;
            if (right) right[i] = s.right;
        }
    }

private:
    std::array<std::array<float,Destinations>,Sources> matrix_{};
    std::array<float,Sources> sources_{};
    std::array<float,Destinations> offsets_{};
    bool routed_{};
    double chaos_{};
    std::uint64_t nextChaos_{};

    void updateMatrix(std::uint64_t frame) noexcept {
        if(frame>=nextChaos_) {
            chaos_=3.89*chaos_*(1-chaos_);
            nextChaos_=frame+std::uint64_t(rate_*.23f);
        }
        sources_[Chaos]+=float(2*chaos_-1-sources_[Chaos])*16.f/(rate_*.1f);
        sources_[Pressure]=pressureMod_;
        sources_[Spread]=spreadMod_;
        constexpr float roughness[]={0,1,.65f,.22f,.18f,.12f,.95f,.07f,.27f,.24f,.6f,.87f};
        float rough=0;
        const auto& voices=engines_[0].voices_;
        for(const auto& a:voices) if(a.held)
            for(const auto& b:voices) if(b.held && a.note>b.note)
                rough=std::max(rough,roughness[(a.note-b.note)%12]);
        sources_[Dissonance]=rough;
    }
    void smoothRoutes() noexcept {
        for(int d=0;d<Destinations;++d) {
            float sum=0;
            if(routed_) for(int s=0;s<Sources;++s) sum+=matrix_[s][d]*sources_[s];
            offsets_[d]+=(sum-offsets_[d])*16.f/(rate_*.018f);
            if(std::abs(offsets_[d])<1.e-7f) offsets_[d]=0;
        }
    }

    float pressureMod_{}, spreadMod_{};

    // Measure departures from each nominal note, so chord intervals cancel.
    void followPlayers() noexcept {
        float sine=0, cosine=0, vibrato=0;
        float weight=0, pressure=0, mean=0, variance=0;
        for (int desk=0; desk<count_; ++desk) {
            const auto& engine=engines_[desk];
            const float ensemble=engine.current_.ensemble;
            for (const auto& voice : engine.voices_) {
                if (voice.note<0) continue;
                const float amplitude=voice.env*voice.velocity*engine.current_.gain;
                for (int i=0; i<Engine::playersPerVoice; ++i) {
                    const float share=i==0 ? 1.f : std::clamp(2*ensemble-.5f*(i-1),0.f,1.f);
                    const float w=amplitude*amplitude*share*share;
                    if (w<1.e-10f) continue;
                    const auto& player=voice.players[i];
                    const float cents=player.offsetCents+100*engine.bend_;
                    weight+=w;
                    pressure+=w*player.bowLoad;
                    if(routed_) {
                        sine+=w*std::sin(6.2831853f*player.bowPhase);
                        cosine+=w*std::cos(6.2831853f*player.bowPhase);
                        vibrato+=w*std::sin(6.2831853f*player.vibPhase)*engine.current_.vibrato;
                    }
                    const float delta=cents-mean;
                    mean+=delta*(w/weight);
                    variance+=w*delta*(cents-mean);
                }
            }
        }
        sources_[Vibrato]=weight>0 ? vibrato/weight : 0;
        sources_[Direction]=weight>0 ? cosine/weight : 0;
        sources_[Synchrony]=weight>0 ? std::hypot(sine,cosine)/weight : 0;
        const float force=weight>0 ? pressure/weight : 0;
        const float spread=weight>0 ? std::sqrt(std::max(0.f,variance/weight)) : 0;
        pressureMod_+=(force-pressureMod_)*16.f/(rate_*.025f);
        spreadMod_+=(std::min(1.f,spread/15.f)-spreadMod_)*16.f/(rate_*.08f);
    }

    struct Controls { float x, y, mix, resonance, drive, hz, pressure, spread; };
    Controls controls_{}, target_{};
    detail::ZPlane filters_[2];
    std::array<Stereo,detail::ZPlane::latency()> dry_{};
    int model_{-1};
    float fadeIn_{1};
    double sweep_{};

    void setFilterTargets(const Parameters& p) noexcept {
        auto unit = [](float x) { return std::isfinite(x) ? std::clamp(x,0.f,1.f) : 0.f; };
        auto depth=[](float x) { return std::isfinite(x) ? std::clamp(x,-1.f,1.f) : 0.f; };
        target_ = {unit(p.zX),unit(p.zY),unit(p.zMix),unit(p.zRes),unit(p.zDrive),
                   std::isfinite(p.zHz) ? std::clamp(p.zHz,20.f,20000.f) : 1000.f,
                   depth(p.zPressure),depth(p.zSpread)};
    }
    void updateFilter(std::uint64_t frame) noexcept {
        const float step = 16.f/(.016f*rate_);
        auto approach = [step](float& x, float goal) { x += step*(goal-x); };
        approach(controls_.x,target_.x);
        approach(controls_.y,target_.y);
        approach(controls_.mix,target_.mix);
        approach(controls_.resonance,target_.resonance);
        approach(controls_.drive,target_.drive);
        approach(controls_.hz,target_.hz);
        approach(controls_.pressure,target_.pressure);
        approach(controls_.spread,target_.spread);
        double x = controls_.x, y = controls_.y;
        if (sweep_ > 0) {
            const double phase = detail::kPi*std::min(1.,frame/sweep_);
            x = .5-.5*std::cos(2*phase);
            y = .5-.5*std::cos(phase);
        }
        if (routed_ || std::abs(controls_.pressure)>1.e-6f || std::abs(controls_.spread)>1.e-6f) {
            followPlayers();
            x+=controls_.pressure*pressureMod_;
            y+=controls_.spread*spreadMod_;
        } else {
            pressureMod_=spreadMod_=0;
        }
        if(routed_) updateMatrix(frame);
        smoothRoutes();
        for (auto& filter : filters_) {
            filter.setMorph(x+offsets_[X]);
            filter.setY(y+offsets_[Y]);
            filter.setCutoff(controls_.hz*std::exp2(std::clamp(2*offsets_[Shift],-4.f,4.f)));
            filter.setDrive(controls_.drive+offsets_[Drive]);
            filter.setResonance(controls_.resonance+offsets_[Resonance]);
        }
    }

    static bool valid(int key, float velocity) noexcept {
        return key >= Engine::minNote && key <= Engine::maxNote && std::isfinite(velocity);
    }
    float seat(int i) const noexcept {
        return count_ == 1 ? 0.f : 2.f*i/(count_-1)-1.f;
    }
    float tuning(int i) const noexcept {
        const float steady = bend_ + seat(i)*.047f;
        if (surge_ == 0) return steady;
        const double seconds = double(clock_)/rate_;
        return steady + surge_*float(.135*std::sin(seconds*(.52+i*.073)+i*1.72));
    }
    void gesture(int key, float velocity, bool stroke) noexcept {
        const float interval = note_ < 0 ? 0.f : float(key-note_);
        direction_ = std::clamp(interval/4.f, -1.f, 1.f);
        quick_ = note_ >= 0 && float(age_)/rate_ < .55f;
        note_ = key;
        velocity_ = std::min(velocity, 1.f);
        stroke_ = stroke;
        age_ = 0;
        lift_ = 0;
    }
    Parameters parameters(int i) const noexcept {
        Parameters p = base_;
        if (count_ > 1) {
            const float x = seat(i);
            p.ensemble = 1;
            p.body += .09f*x;
            p.speed += .075f*x;
            p.position -= .055f*x;
            p.attack *= 1.f+.26f*x;
            p.release *= 1.f-.16f*x;
            p.vibrato *= 1.f+.19f*x;
        }
        if (surge_ > 0) {
            // Moving bow energy across stationary seats, with a slower common swell.
            const double seconds = double(clock_)/rate_;
            const float crest = float(.5 + .5*std::sin(.76*seconds - 1.32*i));
            const float tide = float(.5 - .5*std::cos(.42*seconds));
            const float wave = .68f*crest + .32f*tide;
            p.gain *= 1.f + surge_*(1.63f*wave-.91f);
            p.position += surge_*(.68f*wave-.08f);
            p.pressure += surge_*(.54f*wave-.16f);
            p.speed += surge_*(.50f*wave-.25f);
            p.vibrato += surge_*.39f*crest;
            p.grain += surge_*.24f*tide;
        }
        if (performer_ && note_ >= 0) {
            const float time = float(age_)/rate_;
            const float accent = (stroke_ ? .24f : .08f)*velocity_*std::exp(-time/.12f);
            const float bloom = 1.f-std::exp(-time/.42f);
            const float arc = direction_ * std::exp(-time/.55f);
            p.vibrato *= (.06f + 1.24f*bloom)*(1.f-.65f*lift_)*(quick_ ? .6f : 1.f);
            p.position += .13f*arc - .10f*lift_;
            p.pressure += accent + .13f*(velocity_-.5f) - .18f*lift_;
            p.speed += .14f*arc + .12f*bloom + accent - .26f*lift_;
            p.gain *= (.65f + .47f*bloom + accent + .18f*arc)*(1.f-.68f*lift_);
        }
        return p;
    }
    std::unique_ptr<Engine[]> engines_;
    Parameters base_{};
    BackRows rows_;
    int count_{}, note_{-1};
    std::uint64_t age_{};
    float rate_{48000}, velocity_{}, lift_{};
    std::uint64_t clock_{};
    float surge_{}, bend_{};
    bool stage_{};
    float direction_{};
    bool quick_{};
    bool performer_{}, stroke_{};
};
} // namespace jousi
