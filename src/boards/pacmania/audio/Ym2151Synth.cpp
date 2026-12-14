#include "Ym2151Synth.h"
#include <algorithm>
#include <cmath>

namespace board_pacmania {
namespace {
static const int kOpRegOrder[4] = {0,2,1,3};
static const int kDetune2[4] = {0,384,500,608};
// Verified YM2151/OPM phase-step table for the 12 semitones x 64 key fractions
// within one octave. Values are the chip's native 10.10 phase increments;
// the 32-bit accumulator used here is the same phase space shifted left 12 bits.
static const u32 kOpmPhaseStep[12*64] = {
    41568,41600,41632,41664,41696,41728,41760,41792,41856,41888,41920,41952,42016,42048,42080,42112,
    42176,42208,42240,42272,42304,42336,42368,42400,42464,42496,42528,42560,42624,42656,42688,42720,
    42784,42816,42848,42880,42912,42944,42976,43008,43072,43104,43136,43168,43232,43264,43296,43328,
    43392,43424,43456,43488,43552,43584,43616,43648,43712,43744,43776,43808,43872,43904,43936,43968,
    44032,44064,44096,44128,44192,44224,44256,44288,44352,44384,44416,44448,44512,44544,44576,44608,
    44672,44704,44736,44768,44832,44864,44896,44928,44992,45024,45056,45088,45152,45184,45216,45248,
    45312,45344,45376,45408,45472,45504,45536,45568,45632,45664,45728,45760,45792,45824,45888,45920,
    45984,46016,46048,46080,46144,46176,46208,46240,46304,46336,46368,46400,46464,46496,46528,46560,
    46656,46688,46720,46752,46816,46848,46880,46912,46976,47008,47072,47104,47136,47168,47232,47264,
    47328,47360,47392,47424,47488,47520,47552,47584,47648,47680,47744,47776,47808,47840,47904,47936,
    48032,48064,48096,48128,48192,48224,48288,48320,48384,48416,48448,48480,48544,48576,48640,48672,
    48736,48768,48800,48832,48896,48928,48992,49024,49088,49120,49152,49184,49248,49280,49344,49376,
    49440,49472,49504,49536,49600,49632,49696,49728,49792,49824,49856,49888,49952,49984,50048,50080,
    50144,50176,50208,50240,50304,50336,50400,50432,50496,50528,50560,50592,50656,50688,50752,50784,
    50880,50912,50944,50976,51040,51072,51136,51168,51232,51264,51328,51360,51424,51456,51488,51520,
    51616,51648,51680,51712,51776,51808,51872,51904,51968,52000,52064,52096,52160,52192,52224,52256,
    52384,52416,52448,52480,52544,52576,52640,52672,52736,52768,52832,52864,52928,52960,52992,53024,
    53120,53152,53216,53248,53312,53344,53408,53440,53504,53536,53600,53632,53696,53728,53792,53824,
    53920,53952,54016,54048,54112,54144,54208,54240,54304,54336,54400,54432,54496,54528,54592,54624,
    54688,54720,54784,54816,54880,54912,54976,55008,55072,55104,55168,55200,55264,55296,55360,55392,
    55488,55520,55584,55616,55680,55712,55776,55808,55872,55936,55968,56032,56064,56128,56160,56224,
    56288,56320,56384,56416,56480,56512,56576,56608,56672,56736,56768,56832,56864,56928,56960,57024,
    57120,57152,57216,57248,57312,57376,57408,57472,57536,57568,57632,57664,57728,57792,57824,57888,
    57952,57984,58048,58080,58144,58208,58240,58304,58368,58400,58464,58496,58560,58624,58656,58720,
    58784,58816,58880,58912,58976,59040,59072,59136,59200,59232,59296,59328,59392,59456,59488,59552,
    59648,59680,59744,59776,59840,59904,59936,60000,60064,60128,60160,60224,60288,60320,60384,60416,
    60512,60544,60608,60640,60704,60768,60800,60864,60928,60992,61024,61088,61152,61184,61248,61280,
    61376,61408,61472,61536,61600,61632,61696,61760,61824,61856,61920,61984,62048,62080,62144,62208,
    62272,62304,62368,62432,62496,62528,62592,62656,62720,62752,62816,62880,62944,62976,63040,63104,
    63200,63232,63296,63360,63424,63456,63520,63584,63648,63680,63744,63808,63872,63904,63968,64032,
    64096,64128,64192,64256,64320,64352,64416,64480,64544,64608,64672,64704,64768,64832,64896,64928,
    65024,65056,65120,65184,65248,65312,65376,65408,65504,65536,65600,65664,65728,65792,65856,65888,
    65984,66016,66080,66144,66208,66272,66336,66368,66464,66496,66560,66624,66688,66752,66816,66848,
    66944,66976,67040,67104,67168,67232,67296,67328,67424,67456,67520,67584,67648,67712,67776,67808,
    67904,67936,68000,68064,68128,68192,68256,68288,68384,68448,68512,68544,68640,68672,68736,68800,
    68896,68928,68992,69056,69120,69184,69248,69280,69376,69440,69504,69536,69632,69664,69728,69792,
    69920,69952,70016,70080,70144,70208,70272,70304,70400,70464,70528,70560,70656,70688,70752,70816,
    70912,70976,71040,71104,71136,71232,71264,71360,71424,71488,71552,71616,71648,71744,71776,71872,
    71968,72032,72096,72160,72192,72288,72320,72416,72480,72544,72608,72672,72704,72800,72832,72928,
    72992,73056,73120,73184,73216,73312,73344,73440,73504,73568,73632,73696,73728,73824,73856,73952,
    74080,74144,74208,74272,74304,74400,74432,74528,74592,74656,74720,74784,74816,74912,74944,75040,
    75136,75200,75264,75328,75360,75456,75488,75584,75648,75712,75776,75840,75872,75968,76000,76096,
    76224,76288,76352,76416,76448,76544,76576,76672,76736,76800,76864,76928,77024,77120,77152,77248,
    77344,77408,77472,77536,77568,77664,77696,77792,77856,77920,77984,78048,78144,78240,78272,78368,
    78464,78528,78592,78656,78688,78784,78816,78912,78976,79040,79104,79168,79264,79360,79392,79488,
    79616,79680,79744,79808,79840,79936,79968,80064,80128,80192,80256,80320,80416,80512,80544,80640,
    80768,80832,80896,80960,80992,81088,81120,81216,81280,81344,81408,81472,81568,81664,81696,81792,
    81952,82016,82080,82144,82176,82272,82304,82400,82464,82528,82592,82656,82752,82848,82880,82976,
};

static u32 opmPhaseStep(u32 blockFreq,int delta){
    unsigned block=(blockFreq>>10)&7u;
    const unsigned keycode=(blockFreq>>6)&15u;
    const unsigned adjusted=keycode-((keycode>>2)&3u);
    int eff=static_cast<int>((adjusted<<6)|(blockFreq&63u))+delta;
    if(static_cast<unsigned>(eff)>=768u){
        if(eff<0){
            eff+=768;
            if(block--==0u)return kOpmPhaseStep[0]>>7;
        }else{
            eff-=768;
            if(eff>=768){++block;eff-=768;}
            if(block++>=7u)return kOpmPhaseStep[767];
        }
    }
    return kOpmPhaseStep[eff]>>(block^7u);
}
// Verified OPM detune table, indexed by keycode*4 + DT1 magnitude.
static const int kDetune1[128] = {
 0,0,1,2, 0,0,1,2, 0,0,1,2, 0,0,1,2,
 0,1,2,2, 0,1,2,3, 0,1,2,3, 0,1,2,3,
 0,1,2,4, 0,1,3,4, 0,1,3,4, 0,1,3,5,
 0,2,4,5, 0,2,4,6, 0,2,4,6, 0,2,5,7,
 0,2,5,8, 0,3,6,8, 0,3,6,9, 0,3,7,10,
 0,4,8,11,0,4,8,12,0,4,9,13,0,5,10,14,
 0,5,11,16,0,6,12,17,0,6,13,19,0,7,14,20,
 0,8,16,22,0,8,16,22,0,8,16,22,0,8,16,22
};
// YMFM/OPM envelope increment patterns. One nibble is selected from each row
// by the envelope counter. Rates 0/1 are effectively stopped.
static const u32 kEnvelopeIncrement[64] = {
 0x00000000,0x00000000,0x10101010,0x10101010,
 0x10101010,0x10101010,0x11101110,0x11101110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x10101010,0x10111010,0x11101110,0x11111110,
 0x11111111,0x21112111,0x21212121,0x22212221,
 0x22222222,0x42224222,0x42424242,0x44424442,
 0x44444444,0x84448444,0x84848484,0x88848884,
 0x88888888,0x88888888,0x88888888,0x88888888
};

static inline int clamp16(int v){return v>32767?32767:(v<-32768?-32768:v);}

// YM2151 uses the external YM3012 DAC's 10.3 floating-point transfer.
// Preserve the bits that survive that conversion, matching ymfm's roundtrip_fp.
static inline int ym3012Roundtrip(int value){
    value=clamp16(value);
    const int scan=value^(value>>31);
    const unsigned shifted=static_cast<unsigned>(scan)<<17;
    const int leading=shifted?__builtin_clz(shifted):32;
    int exponent=7-leading;
    if(exponent<1)exponent=1;
    --exponent;
    const int mask=(1<<exponent)-1;
    return value&~mask;
}
}

Ym2151Synth::Ym2151Synth():env_counter_(0),lfo_counter_(0),noise_lfsr_(1),noise_counter_(0),noise_state_(false),lfo_am_raw_(0),lfo_pm_raw_(0),amd_(0),pmd_(0),csm_release_count_(0),samples_generated_(0){
    buildTables();
    reset();
}

void Ym2151Synth::buildTables(){
    const double pi=3.1415926535897932384626433832795;
    for(int i=0;i<1024;i++) sine_[i]=static_cast<int>(std::lround(std::sin((2.0*pi*i)/1024.0)*8191.0));
    // OPM attenuation uses 1/8 dB-ish internal units; 64 steps ~= 6 dB.
    for(int i=0;i<1024;i++) amp_[i]=static_cast<int>(std::lround(8192.0*std::pow(2.0,-static_cast<double>(i)/64.0)));
}

void Ym2151Synth::reset(){
    regs_.fill(0);
    // On reset the physical chip defaults channel output enables high.
    for(int i=0;i<8;i++) regs_[0x20+i]=0xc0;
    for(int c=0;c<8;c++) ch_[c]=Channel();
    env_counter_=0;lfo_counter_=0;noise_lfsr_=1;noise_counter_=0;noise_state_=false;
    lfo_am_raw_=0;lfo_pm_raw_=0;amd_=pmd_=0;csm_release_count_=0;samples_generated_=0;
    for(int c=0;c<8;c++) updateChannel(c);
}

int Ym2151Synth::regOffsetToOperator(int reg) const {
    return kOpRegOrder[(reg>>3)&3];
}

void Ym2151Synth::write(u8 reg,u8 data){
    if(reg==0x19){
        if(data&0x80){pmd_=data&0x7f;regs_[0x1a]=pmd_;}
        else {amd_=data&0x7f;regs_[0x19]=amd_;}
        return;
    }
    if(reg==0x1a) return;
    regs_[reg]=data;
    if(reg==0x08){keyWrite(data);return;}
    if((reg>=0x20&&reg<=0x3f)){updateChannel(reg&7);return;}
    if(reg>=0x40){updateOperator(reg&7,regOffsetToOperator(reg));return;}
}

void Ym2151Synth::keyWrite(u8 data){
    const int c=data&7;
    for(int op=0;op<4;op++) setKey(c,op,(data&(0x08<<op))!=0);
}

void Ym2151Synth::setKey(int c,int op,bool on,bool csm){
    Operator& o=ch_[c].op[op];
    if(on){
        if(!o.key || csm){
            o.phase=0;
            o.state=Attack;
            const int ar=envRate(c,op,Attack);
            if(ar>=62)o.env=0;
        }
        if(!csm)o.key=true;
    }else if(o.key){
        o.key=false;
        if(o.state!=Release)o.state=Release;
    }
}

void Ym2151Synth::csmTrigger(){
    for(int c=0;c<8;c++)for(int op=0;op<4;op++)setKey(c,op,true,true);
    csm_release_count_=1;
}

void Ym2151Synth::updateChannel(int c){
    for(int op=0;op<4;op++)updateOperator(c,op);
}

void Ym2151Synth::updateOperator(int c,int op){
    ch_[c].op[op].step=phaseStep(c,op,0);
}

int Ym2151Synth::envRate(int c,int op,EnvState st) const {
    static const int opToGroup[4]={0,2,1,3};
    const int ro=opToGroup[op]*8+c;
    int raw=0;
    switch(st){
        case Attack: raw=(regs_[0x80+ro]&0x1f)*2;break;
        case Decay: raw=(regs_[0xa0+ro]&0x1f)*2;break;
        case Sustain: raw=(regs_[0xc0+ro]&0x1f)*2;break;
        case Release: raw=(regs_[0xe0+ro]&0x0f)*4+2;break;
    }
    if(raw==0)return 0;
    const int kc=(regs_[0x28+c]>>2)&0x1f;
    const int ksr=(regs_[0x80+ro]>>6)&3;
    const int adj=kc>>(ksr^3);
    return std::min(63,raw+adj);
}

void Ym2151Synth::clockEnvelope(Operator& o,int c,int op){
    if(o.state==Attack && o.env==0)o.state=Decay;
    static const int opToGroup[4]={0,2,1,3};
    const int ro=opToGroup[op]*8+c;
    int sl=(regs_[0xe0+ro]>>4)&15;
    sl|=(sl+1)&0x10;
    const int sustain=sl<<5;
    if(o.state==Decay && o.env>=sustain)o.state=Sustain;

    const int rate=envRate(c,op,static_cast<EnvState>(o.state));
    if(rate<2)return;
    const int shift=rate>>2;
    const u64 counter=static_cast<u64>(env_counter_)<<shift;
    if((counter&0x7ffu)!=0)return;
    const int bitshift=(shift<=11)?11:shift;
    const int slot=static_cast<int>((counter>>bitshift)&7u);
    const int inc=(kEnvelopeIncrement[rate]>>(slot*4))&15;
    if(inc==0)return;
    if(o.state==Attack){
        if(rate>=62)o.env=0;
        else {
            int e=static_cast<int>(o.env)+((~static_cast<int>(o.env))*inc>>4);
            o.env=static_cast<u16>(std::max(0,e));
        }
    }else{
        o.env=static_cast<u16>(std::min(1023,static_cast<int>(o.env)+inc));
    }
}

int Ym2151Synth::lfoAm(int c) const {
    const int sens=regs_[0x38+c]&3;
    if(sens==0)return 0;
    return static_cast<int>(lfo_am_raw_)<<(sens-1);
}

int Ym2151Synth::lfoPm() const { return lfo_pm_raw_; }

int Ym2151Synth::totalAttenuation(int c,int op) const {
    static const int opToGroup[4]={0,2,1,3};
    const int ro=opToGroup[op]*8+c;
    int a=static_cast<int>(ch_[c].op[op].env)+((regs_[0x60+ro]&0x7f)<<3);
    if(regs_[0xa0+ro]&0x80)a+=lfoAm(c);
    return std::min(1023,a);
}

u32 Ym2151Synth::phaseStep(int c,int op,int pm) const {
    static const int opToGroup[4]={0,2,1,3};
    const int ro=opToGroup[op]*8+c;
    const u32 kc=regs_[0x28+c]&0x7f;
    const u32 frac=(regs_[0x30+c]>>2)&63;
    const u32 blockFreq=(kc<<6)|frac;

    // OPM DT2 is expressed as an offset in 1/64-semitone units. PMS applies
    // to the signed raw LFO PM value in the same units, matching the chip path.
    int delta=kDetune2[(regs_[0xc0+ro]>>6)&3];
    const int pms=(regs_[0x38+c]>>4)&7;
    if(pms){
        if(pms<6)delta+=pm>>(6-pms);
        else delta+=pm<<(pms-5);
    }

    s64 nativeStep=static_cast<s64>(opmPhaseStep(blockFreq,delta));

    // DT1 is added in native OPM phase-increment units before multiplication.
    const int dt=(regs_[0x40+ro]>>4)&7;
    const int keycode5=(kc>>2)&31;
    int detune=kDetune1[keycode5*4+(dt&3)];
    if(dt&4)detune=-detune;
    nativeStep+=detune;
    if(nativeStep<0)nativeStep=0;

    // The chip encodes MULT as x.1: zero means x0.5, otherwise x1..x15.
    const int mult=regs_[0x40+ro]&15;
    nativeStep=(nativeStep*(mult?mult*2:1))>>1;

    // ymfm's verified OPM table clocks a 20-bit phase accumulator. Our phase
    // accumulator is 32-bit with the same 10-bit waveform index, hence <<12.
    const u64 step32=static_cast<u64>(nativeStep)<<12;
    return static_cast<u32>(std::min<u64>(step32,0xffffffffULL));
}

void Ym2151Synth::clockLfoNoise(){
    const int nf=(regs_[0x0f]&31)^31;
    for(int rep=0;rep<2;rep++){
        noise_lfsr_<<=1;
        noise_lfsr_|=((noise_lfsr_>>17)^(noise_lfsr_>>14)^1u)&1u;
        if(noise_counter_++>=nf){noise_counter_=0;noise_state_=((noise_lfsr_>>17)&1)!=0;}
    }
    const u8 rate=regs_[0x18];
    lfo_counter_+=(static_cast<u32>(0x10|(rate&15)))<<((rate>>4)&15);
    if(regs_[0x01]&0x02)lfo_counter_=0;
    const u8 x=static_cast<u8>(lfo_counter_>>22);
    int am=0,pm=0;
    switch(regs_[0x1b]&3){
        case 0: am=255-x;pm=static_cast<int>(static_cast<signed char>(x));break;
        case 1: am=(x&0x80)?0:255;pm=(x&0x80)?-128:127;break;
        case 2: {
            // OPM triangle: AM byte is the doubled saw/anti-saw value; PM is
            // the same byte or its complement selected by phase bit 6.
            const u8 amByte=(x&0x80)?static_cast<u8>(x<<1):static_cast<u8>((x^0xffu)<<1);
            const u8 pmByte=(x&0x40)?amByte:static_cast<u8>(~amByte);
            am=amByte;pm=static_cast<int>(static_cast<signed char>(pmByte));break;
        }
        default: {
            const u8 n=static_cast<u8>((noise_lfsr_>>17)&0xff);am=n;pm=static_cast<int>(static_cast<signed char>(n));break;
        }
    }
    lfo_am_raw_=static_cast<u8>((am*amd_)>>7);
    lfo_pm_raw_=(pm*static_cast<int>(pmd_))>>7;
}

int Ym2151Synth::operatorSample(int c,int op,int modulation,bool useNoise){
    Operator& o=ch_[c].op[op];
    const int att=totalAttenuation(c,op);
    int sample=0;
    if(att<1023){
        if(useNoise){
            sample=noise_state_?-amp_[att]:amp_[att];
        }else{
            const int idx=static_cast<int>((o.phase>>22)&1023u);
            const int midx=(idx+(modulation>>4))&1023;
            sample=(sine_[midx]*amp_[att])>>13;
        }
    }
    if(pmd_!=0 && ((regs_[0x38+c]>>4)&7)!=0) o.step=phaseStep(c,op,lfoPm());
    o.phase+=o.step;
    o.out=sample;
    return sample;
}

void Ym2151Synth::generate(int& leftOut,int& rightOut){
    clockLfoNoise();
    // OPM EG clock skips counter states where the two low bits are 3.
    if(((++env_counter_)&3u)==3u)++env_counter_;
    int left=0,right=0;
    for(int c=0;c<8;c++){
        for(int op=0;op<4;op++)clockEnvelope(ch_[c].op[op],c,op);
        const int alg=regs_[0x20+c]&7;
        const int fb=(regs_[0x20+c]>>3)&7;
        int fbmod=0;
        if(fb)fbmod=(ch_[c].fb0+ch_[c].fb1)>>(10-fb);
        const int o1=operatorSample(c,0,fbmod,false);
        ch_[c].fb1=ch_[c].fb0;ch_[c].fb0=o1;
        int o2=0,o3=0,o4=0,out=0;
        const bool n4=(c==7)&&(regs_[0x0f]&0x80);
        switch(alg){
            case 0:o2=operatorSample(c,1,o1,false);o3=operatorSample(c,2,o2,false);o4=operatorSample(c,3,o3,n4);out=o4;break;
            case 1:o2=operatorSample(c,1,0,false);o3=operatorSample(c,2,o1+o2,false);o4=operatorSample(c,3,o3,n4);out=o4;break;
            case 2:o2=operatorSample(c,1,0,false);o3=operatorSample(c,2,o2,false);o4=operatorSample(c,3,o1+o3,n4);out=o4;break;
            case 3:o2=operatorSample(c,1,o1,false);o3=operatorSample(c,2,0,false);o4=operatorSample(c,3,o2+o3,n4);out=o4;break;
            case 4:o2=operatorSample(c,1,o1,false);o3=operatorSample(c,2,0,false);o4=operatorSample(c,3,o3,n4);out=o2+o4;break;
            case 5:o2=operatorSample(c,1,o1,false);o3=operatorSample(c,2,o1,false);o4=operatorSample(c,3,o1,n4);out=o2+o3+o4;break;
            case 6:o2=operatorSample(c,1,o1,false);o3=operatorSample(c,2,0,false);o4=operatorSample(c,3,0,n4);out=o2+o3+o4;break;
            default:o2=operatorSample(c,1,0,false);o3=operatorSample(c,2,0,false);o4=operatorSample(c,3,0,n4);out=o1+o2+o3+o4;break;
        }
        if(regs_[0x20+c]&0x40)left+=out;
        if(regs_[0x20+c]&0x80)right+=out;
    }
    if(csm_release_count_>0){
        if(--csm_release_count_==0){
            for(int c=0;c<8;c++)for(int op=0;op<4;op++)if(!ch_[c].op[op].key)ch_[c].op[op].state=Release;
        }
    }
    ++samples_generated_;
    leftOut=ym3012Roundtrip(left/4);
    rightOut=ym3012Roundtrip(right/4);
}

} // namespace board_pacmania
