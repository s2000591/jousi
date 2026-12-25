#include <juce_audio_utils/juce_audio_utils.h>
#include "jousi/Performance.hpp"
#include "jousi/Presets.hpp"

namespace {
using namespace juce;
using namespace jousi;
using P = Performance;
struct Field { const char* name; float Parameters::*member; };
constexpr Field fields[]={
#define FIELD(k) {#k,&Parameters::k},
#include "Fields.inc"
#undef FIELD
};
constexpr int count=int(std::size(fields)), seatStart=count, routes=count+4, total=routes+54;
const char* sources[]={"Vibrato","Suunta","Riitasointu","Synkronia","Kaaos","CC1","CC11","Paine","Vire"};
const char* targets[]={"X","Y","Res","Drive","Mix","Hz"};
const char* strings[]={"Basso","Sello","Altto","Viulu"};
String label(int i) {
    if(i<count) return fields[i].name;
    if(i<routes) return strings[i-count];
    return String(sources[(i-routes)/6])+" "+targets[(i-routes)%6];
}
String displayName(int i) {
    static const char* names[]={
        "Runko",
        "Paine",
        "Nopeus",
        "Kosketuskohta",
        "Hartsi",
        "Villeys",
        "Elävyys",
        "Vibrato",
        "Soittajat",
        "Leveys",
        "Nousu (s)",
        "Häntä (s)",
        "Taso",
        "Purevuus",
        "Jousenvaihto",
        "Lasittuminen",
        "Kurkkulaulu",
        "Kimmellys",
        "Hajaantuminen",
        "Painottomuus",
        "Parvi",
        "Takarivit",
        "Patina",
        "Kakofonia",
        "Pizzicato",
        "Tremolo",
        "Spiccato",
        "Sordiino",
        "Jouhet",
        "Liuku",
        "Mikin sijainti",
        "Etäisyys",
        "Kontrabasso",
        "Alttoviulu",
        "Unissakävely",
        "Tartunta",
        "Haamuorkesteri",
        "Rapautuminen",
        "Kauhu",
        "Massahysteria",
        "Tarkkuus",
        "Intonaatio",
        "Johtaja",
        "Väsymys",
        "Itsenäisyys",
        "Painovoima",
        "Muisti",
        "Aikavirhe",
        "Sympatia",
        "Hajoaminen",
        "Jäätyminen",
        "Stemmajako",
        "Paine X",
        "Vire Y",
        "X",
        "Y",
        "Sekoitus",
        "Resonanssi",
        "Saturaatio",
        "Siirto (Hz)",
        "Syvyys",
        "Painotus",
        "Koppamalli"
    };
    static_assert(std::size(names)==count);
    return i<count ? String::fromUTF8(names[i]) : label(i);
}
void change(RangedAudioParameter& p,float value) {
    p.beginChangeGesture();
    p.setValueNotifyingHost(p.convertTo0to1(value));
    p.endChangeGesture();
}

class Instrument final : public AudioProcessor {
public:
    P play;
    MidiKeyboardState keys;
    AudioParameterFloat* knobs[total]{};
    AudioParameterChoice* filter;
    AudioParameterBool* performer;
    std::atomic<float> cpu{0};
    std::atomic<int> learn{-1};
    std::array<std::atomic<int>,total> cc{};
    std::array<std::atomic<bool>,total> locked{};
    Instrument():AudioProcessor(BusesProperties().withOutput("Stereo",AudioChannelSet::stereo(),true)) {
        Parameters initial=presets[4].parameters;
        initial.orchestra=1;
        for(int i=0;i<total;++i) {
            String name=label(i);
            float lo=i>=count || name=="zPressure" || name=="zSpread" ? -1.f : 0.f;
            float hi=1;
            if(name=="attack"){lo=.015f;hi=12;}
            if(name=="release"){lo=.03f;hi=18;}
            if(name=="zHz"){lo=20;hi=20000;}
            NormalisableRange<float> range(lo,hi);
            if(hi>1) range.setSkewForCentre(name=="zHz"?1000.f:1.f);
            const float value=i<count ? initial.*fields[i].member : i<routes ? initial.seats[i-count] : 0;
            knobs[i]=new AudioParameterFloat(ParameterID{name.replaceCharacter(' ','_'),1},name,range,value);
            addParameter(knobs[i]);
            cc[i]=-1;
            locked[i]=name=="gain" || name=="quality";
        }
        StringArray names{"Ohitus"};
        for(int i=0;i<P::modelCount();++i) names.add(String::fromUTF8(P::modelName(i)));
        addParameter(filter=new AudioParameterChoice(ParameterID{"model",1},"Z-plane",names,0));
        addParameter(performer=new AudioParameterBool(ParameterID{"performer",1},"Soittaja",false));
    }
    Parameters settings() const {
        Parameters p;
        for(int i=0;i<count;++i) p.*fields[i].member=knobs[i]->get();
        for(int i=0;i<4;++i) p.seats[i]=knobs[count+i]->get();
        if(filter->getIndex()==0) p.zMix=0;
        return p;
    }
    void prepareToPlay(double rate,int) override {
        play.prepare(rate,123,settings(),0,1,performer->get(),true,0,std::max(0,filter->getIndex()-1));
        setLatencySamples(play.latency());
        keys.reset();
        previous.fill(2);
    }
    void releaseResources() override { play.allNotesOff(); }
    void midi(const MidiMessage& m) {
        if(m.isNoteOn()) play.noteOn(m.getNoteNumber(),m.getFloatVelocity());
        else if(m.isNoteOff()) play.noteOff(m.getNoteNumber());
        else if(m.isPitchWheel()) play.setBend((m.getPitchWheelValue()-8192)/4096.f);
        else if(m.isAllNotesOff() || m.isAllSoundOff()) {play.setSustain(false);play.allNotesOff();}
        else if(m.isController()) {
            const int c=m.getControllerNumber(), v=m.getControllerValue();
            if(c==64) play.setSustain(v>=64);
            play.midiCC(c,v);
            const int index=learn.exchange(-1);
            if(index>=0) cc[index]=c;
            for(int i=0;i<total;++i) if(cc[i]==c) knobs[i]->setValueNotifyingHost(v/127.f);
        }
    }
    void processBlock(AudioBuffer<float>& audio,MidiBuffer& messages) override {
        ScopedNoDenormals noDenormals;
        const double start=Time::getMillisecondCounterHiRes();
        const int n=audio.getNumSamples();
        if(!n || audio.getNumChannels()<2) {audio.clear(); return;}
        keys.processNextMidiBuffer(messages,0,n,true);
        const int id=filter->getIndex();
        play.selectFilter(std::max(0,id-1));
        play.setPerformer(performer->get());
        play.setParameters(settings());
        for(int i=0;i<54;++i) {
            const float value=id ? knobs[routes+i]->get() : 0;
            if(value!=previous[i]) play.route(P::Source(i/6),P::Destination(i%6),value);
            previous[i]=value;
        }
        int pos=0;
        auto fill=[&](int end) {
            if(end>pos) play.process(audio.getWritePointer(0,pos),audio.getWritePointer(1,pos),end-pos);
            pos=end;
        };
        for(auto event:messages) {
            fill(jlimit(pos,n,event.samplePosition));
            midi(event.getMessage());
        }
        fill(n);
        messages.clear();
        const float usage=float((Time::getMillisecondCounterHiRes()-start)*getSampleRate()/(10*n));
        cpu=.94f*cpu.load()+.06f*usage;
    }
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        return l.getMainOutputChannelSet()==AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled();
    }
    void getStateInformation(MemoryBlock& b) override {
        XmlElement root("Jousi");
        for(int i=0;i<total;++i) {
            auto* item=root.createNewChildElement("param");
            item->setAttribute("id",knobs[i]->paramID);
            item->setAttribute("value",double(knobs[i]->get()));
            item->setAttribute("cc",cc[i].load());
            item->setAttribute("lock",locked[i].load());
        }
        root.setAttribute("model",filter->getIndex());
        root.setAttribute("performer",performer->get());
        copyXmlToBinary(root,b);
    }
    void setStateInformation(const void* data,int bytes) override {
        auto root=getXmlFromBinary(data,bytes);
        if(!root || !root->hasTagName("Jousi")) return;
        for(auto* item:root->getChildIterator()) for(int i=0;i<total;++i)
            if(item->getStringAttribute("id")==knobs[i]->paramID) {
                const float val=float(item->getDoubleAttribute("value"));
                if(std::isfinite(val)) change(*knobs[i],val);
                cc[i]=jlimit(-1,127,item->getIntAttribute("cc",-1));
                locked[i]=item->getBoolAttribute("lock");
                break;
            }
        change(*filter,float(root->getIntAttribute("model")));
        change(*performer,root->getBoolAttribute("performer")?1.f:0.f);
    }
    const String getName() const override {return "Jousi";}
    bool acceptsMidi() const override {return true;}
    bool producesMidi() const override {return false;}
    bool isMidiEffect() const override {return false;}
    double getTailLengthSeconds() const override {return 60;}
    int getNumPrograms() override {return 1;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override {return {};}
    void changeProgramName(int,const String&) override {}
    bool hasEditor() const override {return true;}
    AudioProcessorEditor* createEditor() override;
private:
    std::array<float,54> previous{};
};

const Colour ink(0xff132425), paper(0xfff0e9d8), copper(0xfff4ac70), reed(0xff99cbbc);

class Surface final : public Component {
    Instrument& instrument;
    int drag=-1;
    int xIndex=0,yIndex=0;
public:
    explicit Surface(Instrument& p):instrument(p) {
        for(int i=0;i<count;++i) {
            if(label(i)=="zX") xIndex=i;
            if(label(i)=="zY") yIndex=i;
        }
    }
    void paint(Graphics& g) override {
        g.setColour(Colour(0xff203636));
        g.fillRoundedRectangle(getLocalBounds().toFloat(),12);
        g.setColour(reed);
        g.drawText("LAVA    /    L - R",14,8,210,22,Justification::left);
        for(int i=0;i<4;++i) {
            int y=50+33*i;
            g.setColour(reed.withAlpha(.25f));
            g.drawHorizontalLine(y,89,259);
            g.setColour(paper);
            g.drawText(strings[i],14,y-11,74,22,Justification::left);
            g.setColour(copper);
            g.fillEllipse(83+85*(1+instrument.knobs[count+i]->get()),float(y-6),12,12);
        }
        g.setColour(reed);
        g.drawText("Z-PLANE    /    X × Y",14,180,200,24,Justification::left);
        for(int i=0;i<=4;++i) {
            g.setColour(reed.withAlpha(.24f));
            g.drawHorizontalLine(216+i*44,18,258);
            g.drawVerticalLine(18+i*60,216,392);
        }
        g.setColour(copper);
        g.fillEllipse(11+240*instrument.knobs[xIndex]->get(),385-176*instrument.knobs[yIndex]->get(),14,14);
    }
    void mouseDown(const MouseEvent& e) override {
        if(e.y>=33 && e.y<166) drag=jlimit(0,3,(e.y-33)/33);
        else if(e.y>=205) drag=4;
        if(drag<0) return;
        if(drag<4) for(int i=0;i<count;++i)
            if(label(i)=="orchestra" && instrument.knobs[i]->get()<.001f) change(*instrument.knobs[i],1);
        for(int i:active()) if(i>=0) instrument.knobs[i]->beginChangeGesture();
        mouseDrag(e);
    }
    std::array<int,2> active() const {
        return drag==4 ? std::array<int,2>{xIndex,yIndex} : std::array<int,2>{count+drag,-1};
    }
    void mouseDrag(const MouseEvent& e) override {
        if(drag<0) return;
        auto set=[&](int i,float v){instrument.knobs[i]->setValueNotifyingHost(jlimit(0.f,1.f,v));};
        if(drag==4) {
            set(xIndex,(e.x-18)/240.f);
            set(yIndex,(392-e.y)/176.f);
        } else set(count+drag,(e.x-89)/170.f);
        repaint();
    }
    void mouseUp(const MouseEvent&) override {
        if(drag>=0) for(int i:active()) if(i>=0) instrument.knobs[i]->endChangeGesture();
        drag=-1;
    }
};

class Panel final : public AudioProcessorEditor, private Timer {
    Instrument& inst;
    Surface stage;
    MidiKeyboardComponent piano;
    ComboBox preset,model,page;
    TextButton randomise{"Arvo sivu"},solo{"Soittaja"};
    Label meter;
    struct Row {
        Label name;
        Slider slider;
        TextButton lock{"Lukko"}, learn{"MIDI"};
        std::unique_ptr<SliderParameterAttachment> link;
        int index=-1;
    };
    Row lines[12];
    std::unique_ptr<ComboBoxParameterAttachment> filterLink;
    std::unique_ptr<ButtonParameterAttachment> performerLink;
    static constexpr int starts[]={0,12,24,36,48,60,routes,routes+12,routes+24,routes+36,routes+48,total};
    void timerCallback() override {
        meter.setText("CPU  "+String(inst.cpu.load(),1)+" %",dontSendNotification);
        for(auto& row:lines) if(row.index>=0) {
            const int i=row.index, c=inst.cc[i];
            row.lock.setToggleState(inst.locked[i],dontSendNotification);
            row.learn.setButtonText(inst.learn==i ? "..." : c<0 ? "MIDI" : "CC"+String(c));
        }
        stage.repaint();
    }
    void refresh() {
        const int group=page.getSelectedItemIndex();
        if(group<0) return;
        int i=starts[group];
        for(auto& row:lines) {
            row.link.reset();
            row.index=i<starts[group+1]?i:-1;
            for(Component* c:std::array<Component*,4>{&row.name,&row.slider,&row.lock,&row.learn}) c->setVisible(row.index>=0);
            if(row.index<0) continue;
            row.name.setText(displayName(i),dontSendNotification);
            row.link=std::make_unique<SliderParameterAttachment>(*inst.knobs[i],row.slider);
            row.slider.textFromValueFunction=[i](double x){return String(x,label(i)=="zHz"?0:3);};
            row.slider.updateText();
            ++i;
        }
        timerCallback();
    }
public:
    explicit Panel(Instrument& p):AudioProcessorEditor(p),inst(p),stage(p),
        piano(p.keys,MidiKeyboardComponent::horizontalKeyboard) {
        setSize(982,630);
        addAndMakeVisible(stage);
        stage.setBounds(20,99,278,414);
        addAndMakeVisible(piano);
        piano.setBounds(20,537,942,73);
        piano.setAvailableRange(28,96);
        piano.setKeyWidth(23);
        piano.setLowestVisibleKey(28);
        for(auto* c:std::array<Component*,6>{&preset,&model,&page,&randomise,&solo,&meter}) addAndMakeVisible(c);
        meter.setBounds(840,20,130,30);
        preset.setBounds(178,20,216,31);
        preset.setTextWhenNothingSelected("Valitse preset");
        for(const auto& item:presets) preset.addItem(String::fromUTF8(item.name.data(),int(item.name.size())),preset.getNumItems()+1);
        preset.onChange=[this]{
            const int k=preset.getSelectedItemIndex();
            if(k<0) return;
            const auto& params=presets[size_t(k)].parameters;
            for(int i=0;i<total;++i) change(*inst.knobs[i],i<count?params.*fields[i].member:i<routes?params.seats[i-count]:0);
            change(*inst.filter,0);
        };
        model.setBounds(405,20,230,31);
        model.addItemList(inst.filter->choices,1);
        filterLink=std::make_unique<ComboBoxParameterAttachment>(*inst.filter,model);
        solo.setBounds(650,20,120,31);
        solo.setClickingTogglesState(true);
        performerLink=std::make_unique<ButtonParameterAttachment>(*inst.performer,solo);
        page.setBounds(320,73,407,29);
        page.addItemList({"Jousi ja vaippa","Sointivärit","Artikulaatio ja tila","Orkesteri ja ilmiöt","Kielet ja Z-plane","Koppa ja lava","Matriisi / Vibrato ja suunta","Matriisi / Sointu ja synkronia","Matriisi / Kaaos ja CC1","Matriisi / CC11 ja paine","Matriisi / Vire"},1);
        page.setSelectedId(1,dontSendNotification);
        page.onChange=[this]{refresh();};
        randomise.setBounds(738,73,218,29);
        randomise.onClick=[this]{
            for(auto& row:lines) if(row.index>=0 && !inst.locked[row.index]) {
                auto& knob=*inst.knobs[row.index];
                change(knob,knob.convertFrom0to1(Random::getSystemRandom().nextFloat()));
            }
        };
        int y=110;
        for(auto& row:lines) {
            for(Component* c:std::array<Component*,4>{&row.name,&row.slider,&row.lock,&row.learn}) addAndMakeVisible(c);
            row.name.setBounds(316,y,133,30);
            row.name.setColour(Label::textColourId,paper);
            row.slider.setBounds(449,y,373,30);
            row.slider.setSliderStyle(Slider::LinearHorizontal);
            row.slider.setTextBoxStyle(Slider::TextBoxRight,false,72,23);
            row.slider.setColour(Slider::thumbColourId,copper);
            row.slider.setColour(Slider::trackColourId,reed);
            row.lock.setBounds(832,y+2,58,25);
            row.lock.onClick=[this,&row]{inst.locked[row.index]=!inst.locked[row.index];timerCallback();};
            row.learn.setBounds(897,y+2,59,25);
            row.learn.onClick=[this,&row]{
                if(inst.learn==row.index || inst.cc[row.index]>=0) {
                    inst.learn=-1;
                    inst.cc[row.index]=-1;
                } else inst.learn=row.index;
                timerCallback();
            };
            y+=34;
        }
        refresh();
        startTimerHz(12);
    }
    ~Panel() override {inst.learn=-1;}
    void paint(Graphics& g) override {
        g.fillAll(ink);
        g.setColour(paper);
        g.setFont(32.f);
        g.drawText("JOUSI",22,13,136,42,Justification::left);
        g.setColour(reed);
        g.setFont(14.f);
        g.drawText("Orkesteri  /  0.13",24,65,215,23,Justification::left);
    }
};
AudioProcessorEditor* Instrument::createEditor(){return new Panel(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Instrument();}
