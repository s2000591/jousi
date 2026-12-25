#pragma once
#include <array>
#include <cstdint>
#include <cstddef>

namespace jousi {
struct Parameters {
    float body = .42f;        // 0 cello, 1 violin; continuous rather than two instruments
    float pressure = .46f;    // contact force / grip
    float speed = .48f;
    float position = .45f;    // 0 sul tasto, 1 sul ponticello
    float grain = .30f;       // dry, slip-correlated friction
    float wildness = .14f;    // irregular secondary slips
    float life = .45f;
    float vibrato = .25f;
    float ensemble = .50f;   // 0 one player, 1 four independent players
    float width = .72f;
    float attack = .65f;     // seconds
    float release = 1.4f;    // seconds
    float gain = .65f;       // linear output level, limiter above the threshold
    // Appended for compatibility with the original aggregate presets.
    float bite = 0.f;        // grip-driven scrape, pressure/speed/position coupling
    float bowChange = 0.f;   // deceleration, unloading and regrip at each turn
    float depth = 0.f;       // additional low body response, fades towards violin
    float focus = .5f;      // balance of the lower and upper body modes
    float resonance = 0.f;  // measured modal cello body after the voices; 0 keeps the formant model
    float glass{}, throat{}, shimmer{}, scatter{}, floatiness{}, swarm{};
    float rear{}; // shared virtual back rows in Performance
    float patina{}; // tape wear, 0 = bypass
    float zX{}, zY{}, zMix{1}, zRes{.48f}, zDrive{}, zHz{1000};
    float intonation{}, leader{}, fatigue{}, independence{};
    float gravity{}, memory{}, timeSlip{}, sympathy{}, decayNoise{}, freeze{}, orchestra{};
    float cacophony{};
    float pizzicato{}, tremolo{}, spiccato{}, mute{}, hairs{}, slide{};
    float mic{.5f}, distance{}, bass{}, viola{};
    float sleepwalk{}, contagion{}, ghosts{}, aging{}, horror{}, hysteria{};
    float quality{1};
    std::array<float,4> seats{.68f,.227f,-.227f,-.68f};
    float zPressure{}, zSpread{}; // signed routing depths
};
struct Stereo { float left{}, right{}; };

// MIDI channels are the host's responsibility. No allocation, locks or I/O after prepare.
// Call from a single audio thread. Parameters are smoothed, not atomically transferred.
class Engine {
public:
    static constexpr std::size_t polyphony = 12;
    static constexpr int playersPerVoice = 4;
    static constexpr int minNote = 28, maxNote = 96;
    void prepare(double sampleRate, std::uint32_t seed = 0x74617275u) noexcept;
    void reset() noexcept;
    // Configure the layout before note-on. Zero desks restores the original panorama.
    void setStage(int desk, int desks) noexcept;
    void setParameters(Parameters p) noexcept;
    void noteOn(int midi, float velocity) noexcept;
    // Transfer the most recent depressed key without restarting its stroke.
    // On failure nothing changes. The caller can fall back to noteOn.
    bool legato(int from, int to, float velocity) noexcept;
    void noteOff(int midi) noexcept;
    void allNotesOff() noexcept;
    // Host controllers. Bend is in semitones (clamped to +-24) and smoothed.
    // While the pedal is down, noteOff is deferred until it is lifted.
    void setPitchBend(float semitones) noexcept;
    void setSustain(bool down) noexcept;
    Stereo tick() noexcept;
    void process(float* left, float* right, std::size_t frames) noexcept;
    std::size_t activeVoices() const noexcept;
    // Lifetime count of stick-to-slip transitions in each voice's first player.
    // Diagnostic for a single audio thread. Cleared on reset / prepare.
    std::uint64_t contactReleases() const noexcept { return releases_; }
    // Output limiter gain for the latest sample. 1 = untouched, linear output.
    float limiterGain() const noexcept { return limGain_; }

private:
    friend class Performance;
    int desk_{}, desks_{};
    static constexpr int partials = 80;        // with the modal body; the formant model keeps 40
    static constexpr int legacyPartials = 40;
    static constexpr int modalCount = 135;
    static constexpr int lanes = 8;            // independent harmonic recurrences
    static constexpr int controlInterval = 16; // samples between slow updates
    static constexpr int weightInterval = 48;  // samples between spectrum updates
    static constexpr int bodyBands = 5;        // four resonances and a high shelf path
    static constexpr int delaySize = 4096;
    struct Biquad { float b0{}, b1{}, b2{}, a1{}, a2{}, gain{}; };
    // Values shared by every player: fixed smoothing coefficients (prepare) and
    // quantities that follow the smoothed parameters at control rate.
    struct Shared {
        float sr{48000};
        const std::array<float,16>* common{};
        float bloom{}, freeBow{}, driftPhase{};
        float cMotion{}, cTurn{}, cDrift{}, cContact{}, cRos{}, cSlip{};
        float cNoiseLow{}, cNoiseHigh{}, cScrape{}, cWaveDC{};
        float bend{1};
        float bodyShift{};   // log2 of the modal body's frequency scale (0 cello)
        // Body: resonance centres, widths and gains, baseline and rising tilt.
        std::array<float,4> center{}, width{}, gain{};
        float base{}, tilt{}, tiltHz{1};
        std::array<Biquad,bodyBands> body{};
    };
    struct Delay {
        std::array<float,delaySize> data{};
        unsigned write{};
        float tap(unsigned i, float frac) const noexcept;
        void push(float x) noexcept;
        void clear() noexcept;
    };
    struct Player {
        float hairPulse{}, infection{}, unrest{}, neighborVib{}, neighborPitch{};
        float wander{}, wrongNote{};
        int chair{};
        float fatigueLoad{}, clockScale{1}, follow{}, tuning{}, leaderPhase{};
        float bowLoad{}, offsetCents{};
        float wear{}, onset{}, wow{}, tapeLow{}, tapeAir{}, tapeCoeff{};
        Delay bridge, nut;
        std::array<float,partials> weights{}, delta{}, quadrature{}, quadDelta{};
        bool rotate{}, shiftingPhase{};
        std::array<float,partials> oscSin{}, oscCos{}, stepSin{}, stepCos{};
        std::array<std::array<float,2>,bodyBands> bodyState{};
        std::uint32_t rng{1};
        float phase{}, bowPhase{}, vibPhase{}, drift{}, driftTarget{}, contact{}, contactTarget{};
        float slip{}, slipTarget{}, ros{}, rosTarget{}, waveBridge{}, waveNut{}, waveDC{}, noiseLow{}, noiseHigh{};
        float lastSlip{}, slipPulse{}, pan{}, detune{}, f0{}, f0Step{}, vibRate{4.6f};
        float slide{}, releasePulse{}, scrape{}, turnMemory{};
        float reversal{1}, reversalTarget{1}, pause{}, pauseTarget{}, slipDecay{};
        float idle{}, adapt{}, lag{};
        float air{};   // friction noise of the latest sample, ahead of any body
        bool sticking{}, released{}, fresh{true};
        int refresh{}, control{}, activePartials{}, lastCount{};
        void init(std::uint32_t seed, float detuneCents, float p) noexcept;
        float random() noexcept;
        float tick(const Shared&, float pitch, float envelope, float velocity, const Parameters&) noexcept;
        float contactModel(const Shared&, float pitch, float beta, float force, float bowSpeed, float rough) noexcept;
        void updateWeights(const Shared&, float pitch, float beta, float pressure, float velocity, const Parameters&) noexcept;
        float bodyFilter(const Shared&, float x) noexcept;
        static void harmonicSeries(float sn, float cs, float* s, float* c) noexcept;
    };
    struct Voice {
        std::array<Player,playersPerVoice> players{};
        int note{-1};
        float velocity{}, env{}, pitch{};
        float targetPitch{}, targetVelocity{}, pitchStep{};
        int shiftLeft{};
        bool held{}, sustained{};
        std::uint64_t age{};
        Stereo last{};
        std::array<float,16> common{};
        float time{}, releaseTime{}, accent{};
        float remembered{}, stumble{}, recall{}, correction{}, correctionGoal{}, seat{}, seatGoal{};
        bool damped{};
    };
    struct Mode {
        float a1{}, a2{}, b0{};
        Stereo z1{}, z2{};
        Stereo tick(Stereo x) noexcept;
    };
    std::array<Mode,3> modes_{};
    // Parallel resonators of the measured body. One input and state per
    // output channel, the same coefficients, different microphone gains.
    struct Modal {
        std::array<float,modalCount> b0{}, a1{}, a2{}, gl{}, gr{};
        std::array<float,modalCount> z1l{}, z2l{}, z1r{}, z2r{};
        void design(float sr, float scale, float side) noexcept;
        void clear() noexcept;
        Stereo tick(Stereo x) noexcept;
    };
    Modal modal_{};
    float modalBody_{-1}, modalSide_{-1};
    bool modalIdle_{true};
    Stereo airLow_{};
    float airCoeff_{};
    float velocityCoeff_{};
    struct StringMode {
        float sine{}, cosine{}, real{}, imag{}, coupling{};
        bool open{};
    };
    std::array<StringMode,16> strings_{};
    float loss_{};
    Stereo micLow_{};
    std::array<Stereo,32768> room_{};
    unsigned roomIndex_{}, roomTail_{};
    int gestureTimer_{};
    float sceneTime_{}, lastPitch_{};
    void spreadGestures() noexcept;
    bool stringsActive_{};
    bool harmonyDirty_{};
    void updateHarmony() noexcept;
    void updateShared() noexcept;
    std::array<Voice,polyphony> voices_{};
    Parameters targets_{}, current_{};
    Shared shared_{};
    float sr_{48000}, paramCoeff_{.001f};
    std::uint32_t seed_{1};
    std::uint64_t counter_{}, releases_{};
    Stereo stolen_{};
    float stealDecay_{};
    float dcL_{},dcR_{},dcCoeff_{};
    float releaseCoeff_{}, bodyNow_{-1};
    float bendTarget_{}, bend_{};
    float limEnv_{}, limGain_{1}, limRelease_{};
    int limHold_{}, limHoldSamples_{};
    int control_{};
    bool sustain_{};
};
} // namespace jousi
