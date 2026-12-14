// BSD 3-Clause License
//
// Copyright (c) 2021, Aaron Giles
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this
//    list of conditions and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice,
//    this list of conditions and the following disclaimer in the documentation
//    and/or other materials provided with the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its
//    contributors may be used to endorse or promote products derived from
//    this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
// FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
// DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
// CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
// OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

// OPM-only vendored/adapted subset of YMFM for Rainbow Islands.
// Upstream project: Aaron Giles ymfm.

namespace ymfm {

inline uint32_t abs_sin_attenuation(uint32_t input)
{
    static uint16_t const s_sin_table[256] = {
        0x859,0x6c3,0x607,0x58b,0x52e,0x4e4,0x4a6,0x471,0x443,0x41a,0x3f5,0x3d3,0x3b5,0x398,0x37e,0x365,
        0x34e,0x339,0x324,0x311,0x2ff,0x2ed,0x2dc,0x2cd,0x2bd,0x2af,0x2a0,0x293,0x286,0x279,0x26d,0x261,
        0x256,0x24b,0x240,0x236,0x22c,0x222,0x218,0x20f,0x206,0x1fd,0x1f5,0x1ec,0x1e4,0x1dc,0x1d4,0x1cd,
        0x1c5,0x1be,0x1b7,0x1b0,0x1a9,0x1a2,0x19b,0x195,0x18f,0x188,0x182,0x17c,0x177,0x171,0x16b,0x166,
        0x160,0x15b,0x155,0x150,0x14b,0x146,0x141,0x13c,0x137,0x133,0x12e,0x129,0x125,0x121,0x11c,0x118,
        0x114,0x10f,0x10b,0x107,0x103,0x0ff,0x0fb,0x0f8,0x0f4,0x0f0,0x0ec,0x0e9,0x0e5,0x0e2,0x0de,0x0db,
        0x0d7,0x0d4,0x0d1,0x0cd,0x0ca,0x0c7,0x0c4,0x0c1,0x0be,0x0bb,0x0b8,0x0b5,0x0b2,0x0af,0x0ac,0x0a9,
        0x0a7,0x0a4,0x0a1,0x09f,0x09c,0x099,0x097,0x094,0x092,0x08f,0x08d,0x08a,0x088,0x086,0x083,0x081,
        0x07f,0x07d,0x07a,0x078,0x076,0x074,0x072,0x070,0x06e,0x06c,0x06a,0x068,0x066,0x064,0x062,0x060,
        0x05e,0x05c,0x05b,0x059,0x057,0x055,0x053,0x052,0x050,0x04e,0x04d,0x04b,0x04a,0x048,0x046,0x045,
        0x043,0x042,0x040,0x03f,0x03e,0x03c,0x03b,0x039,0x038,0x037,0x035,0x034,0x033,0x031,0x030,0x02f,
        0x02e,0x02d,0x02b,0x02a,0x029,0x028,0x027,0x026,0x025,0x024,0x023,0x022,0x021,0x020,0x01f,0x01e,
        0x01d,0x01c,0x01b,0x01a,0x019,0x018,0x017,0x017,0x016,0x015,0x014,0x014,0x013,0x012,0x011,0x011,
        0x010,0x00f,0x00f,0x00e,0x00d,0x00d,0x00c,0x00c,0x00b,0x00a,0x00a,0x009,0x009,0x008,0x008,0x007,
        0x007,0x007,0x006,0x006,0x005,0x005,0x005,0x004,0x004,0x004,0x003,0x003,0x003,0x002,0x002,0x002,
        0x002,0x001,0x001,0x001,0x001,0x001,0x001,0x001,0x000,0x000,0x000,0x000,0x000,0x000,0x000,0x000
    };
    if (bitfield(input, 8)) input = ~input;
    return s_sin_table[input & 0xff];
}

inline uint32_t attenuation_to_volume(uint32_t input)
{
#define X(a) (((a) | 0x400) << 2)
    static uint16_t const s_power_table[256] = {
        X(0x3fa),X(0x3f5),X(0x3ef),X(0x3ea),X(0x3e4),X(0x3df),X(0x3da),X(0x3d4),X(0x3cf),X(0x3c9),X(0x3c4),X(0x3bf),X(0x3b9),X(0x3b4),X(0x3ae),X(0x3a9),
        X(0x3a4),X(0x39f),X(0x399),X(0x394),X(0x38f),X(0x38a),X(0x384),X(0x37f),X(0x37a),X(0x375),X(0x370),X(0x36a),X(0x365),X(0x360),X(0x35b),X(0x356),
        X(0x351),X(0x34c),X(0x347),X(0x342),X(0x33d),X(0x338),X(0x333),X(0x32e),X(0x329),X(0x324),X(0x31f),X(0x31a),X(0x315),X(0x310),X(0x30b),X(0x306),
        X(0x302),X(0x2fd),X(0x2f8),X(0x2f3),X(0x2ee),X(0x2e9),X(0x2e5),X(0x2e0),X(0x2db),X(0x2d6),X(0x2d2),X(0x2cd),X(0x2c8),X(0x2c4),X(0x2bf),X(0x2ba),
        X(0x2b5),X(0x2b1),X(0x2ac),X(0x2a8),X(0x2a3),X(0x29e),X(0x29a),X(0x295),X(0x291),X(0x28c),X(0x288),X(0x283),X(0x27f),X(0x27a),X(0x276),X(0x271),
        X(0x26d),X(0x268),X(0x264),X(0x25f),X(0x25b),X(0x257),X(0x252),X(0x24e),X(0x249),X(0x245),X(0x241),X(0x23c),X(0x238),X(0x234),X(0x230),X(0x22b),
        X(0x227),X(0x223),X(0x21e),X(0x21a),X(0x216),X(0x212),X(0x20e),X(0x209),X(0x205),X(0x201),X(0x1fd),X(0x1f9),X(0x1f5),X(0x1f0),X(0x1ec),X(0x1e8),
        X(0x1e4),X(0x1e0),X(0x1dc),X(0x1d8),X(0x1d4),X(0x1d0),X(0x1cc),X(0x1c8),X(0x1c4),X(0x1c0),X(0x1bc),X(0x1b8),X(0x1b4),X(0x1b0),X(0x1ac),X(0x1a8),
        X(0x1a4),X(0x1a0),X(0x19c),X(0x199),X(0x195),X(0x191),X(0x18d),X(0x189),X(0x185),X(0x181),X(0x17e),X(0x17a),X(0x176),X(0x172),X(0x16f),X(0x16b),
        X(0x167),X(0x163),X(0x160),X(0x15c),X(0x158),X(0x154),X(0x151),X(0x14d),X(0x149),X(0x146),X(0x142),X(0x13e),X(0x13b),X(0x137),X(0x134),X(0x130),
        X(0x12c),X(0x129),X(0x125),X(0x122),X(0x11e),X(0x11b),X(0x117),X(0x114),X(0x110),X(0x10c),X(0x109),X(0x106),X(0x102),X(0x0ff),X(0x0fb),X(0x0f8),
        X(0x0f4),X(0x0f1),X(0x0ed),X(0x0ea),X(0x0e7),X(0x0e3),X(0x0e0),X(0x0dc),X(0x0d9),X(0x0d6),X(0x0d2),X(0x0cf),X(0x0cc),X(0x0c8),X(0x0c5),X(0x0c2),
        X(0x0be),X(0x0bb),X(0x0b8),X(0x0b5),X(0x0b1),X(0x0ae),X(0x0ab),X(0x0a8),X(0x0a4),X(0x0a1),X(0x09e),X(0x09b),X(0x098),X(0x094),X(0x091),X(0x08e),
        X(0x08b),X(0x088),X(0x085),X(0x082),X(0x07e),X(0x07b),X(0x078),X(0x075),X(0x072),X(0x06f),X(0x06c),X(0x069),X(0x066),X(0x063),X(0x060),X(0x05d),
        X(0x05a),X(0x057),X(0x054),X(0x051),X(0x04e),X(0x04b),X(0x048),X(0x045),X(0x042),X(0x03f),X(0x03c),X(0x039),X(0x036),X(0x033),X(0x030),X(0x02d),
        X(0x02a),X(0x028),X(0x025),X(0x022),X(0x01f),X(0x01c),X(0x019),X(0x016),X(0x014),X(0x011),X(0x00e),X(0x00b),X(0x008),X(0x006),X(0x003),X(0x000)
    };
#undef X
    return s_power_table[input & 0xff] >> (input >> 8);
}

inline uint32_t attenuation_increment(uint32_t rate,uint32_t index)
{
    static uint32_t const t[64] = {
        0x00000000,0x00000000,0x10101010,0x10101010,0x10101010,0x10101010,0x11101110,0x11101110,
        0x10101010,0x10111010,0x11101110,0x11111110,0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,0x10101010,0x10111010,0x11101110,0x11111110,
        0x10101010,0x10111010,0x11101110,0x11111110,0x10101010,0x10111010,0x11101110,0x11111110,
        0x11111111,0x21112111,0x21212121,0x22212221,0x22222222,0x42224222,0x42424242,0x44424442,
        0x44444444,0x84448444,0x84848484,0x88848884,0x88888888,0x88888888,0x88888888,0x88888888
    };
    return bitfield(t[rate],4*index,4);
}

inline int32_t detune_adjustment(uint32_t detune,uint32_t keycode)
{
    static uint8_t const t[32][4] = {
        {0,0,1,2},{0,0,1,2},{0,0,1,2},{0,0,1,2},{0,1,2,2},{0,1,2,3},{0,1,2,3},{0,1,2,3},
        {0,1,2,4},{0,1,3,4},{0,1,3,4},{0,1,3,5},{0,2,4,5},{0,2,4,6},{0,2,4,6},{0,2,5,7},
        {0,2,5,8},{0,3,6,8},{0,3,6,9},{0,3,7,10},{0,4,8,11},{0,4,8,12},{0,4,9,13},{0,5,10,14},
        {0,5,11,16},{0,6,12,17},{0,6,13,19},{0,7,14,20},{0,8,16,22},{0,8,16,22},{0,8,16,22},{0,8,16,22}
    };
    int32_t result=t[keycode][detune&3];
    return bitfield(detune,2)?-result:result;
}

// This table is generated from the same nominal-clock equation documented by YMFM.
// Aaron Giles' upstream core carries a hardware-corrected 768-entry table; this
// OPM-only adaptation uses the equation and caches all 12*64 entries once.
inline uint32_t opm_key_code_to_phase_step(uint32_t block_freq,int32_t delta)
{
    // Hardware-verified OPM phase table from YMFM (David Viens analysis).
    static const uint32_t t[12*64]={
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
81952,82016,82080,82144,82176,82272,82304,82400,82464,82528,82592,82656,82752,82848,82880,82976};
    uint32_t block=bitfield(block_freq,10,3);
    uint32_t adjusted=bitfield(block_freq,6,4)-bitfield(block_freq,8,2);
    int32_t eff=int32_t((adjusted<<6)|bitfield(block_freq,0,6))+delta;
    if(uint32_t(eff)>=768){
        if(eff<0){eff+=768;if(block--==0)return t[0]>>7;}
        else{eff-=768;if(eff>=768){block++;eff-=768;}if(block++>=7)return t[767];}
    }
    return t[eff]>>(block^7);
}

template<class R> fm_operator<R>::fm_operator(fm_engine_base<R>&owner,uint32_t opoffs):m_choffs(0),m_opoffs(opoffs),m_phase(0),m_env_attenuation(0x3ff),m_env_state(EG_RELEASE),m_ssg_inverted(false),m_key_state(0),m_keyon_live(0),m_regs(owner.regs()),m_owner(owner){}
template<class R> void fm_operator<R>::reset(){m_phase=0;m_env_attenuation=0x3ff;m_env_state=EG_RELEASE;m_ssg_inverted=0;m_key_state=0;m_keyon_live=0;}
template<class R> void fm_operator<R>::save_restore(ymfm_saved_state&s){s.save_restore(m_phase);s.save_restore(m_env_attenuation);s.save_restore(m_env_state);s.save_restore(m_ssg_inverted);s.save_restore(m_key_state);s.save_restore(m_keyon_live);}
template<class R> bool fm_operator<R>::prepare(){m_regs.cache_operator_data(m_choffs,m_opoffs,m_cache);clock_keystate(uint32_t(m_keyon_live!=0));m_keyon_live&=~(1<<KEYON_CSM);return m_env_state!=(R::EG_HAS_REVERB?EG_REVERB:EG_RELEASE)||m_env_attenuation<EG_QUIET;}
template<class R> void fm_operator<R>::clock(uint32_t env_counter,int32_t lfo_raw_pm){if(m_regs.op_ssg_eg_enable(m_opoffs))clock_ssg_eg_state();else m_ssg_inverted=false;if(bitfield(env_counter,0,2)==0)clock_envelope(env_counter>>2);clock_phase(lfo_raw_pm);}
template<class R> int32_t fm_operator<R>::compute_volume(uint32_t phase,uint32_t am_offset)const{if(m_env_attenuation>EG_QUIET)return 0;uint32_t s=m_cache.waveform[phase&(R::WAVEFORM_LENGTH-1)];uint32_t e=envelope_attenuation(am_offset)<<2;int32_t result=attenuation_to_volume((s&0x7fff)+e);return bitfield(s,15)?-result:result;}
template<class R> int32_t fm_operator<R>::compute_noise_volume(uint32_t am_offset)const{int32_t result=(envelope_attenuation(am_offset)^0x3ff)<<1;return bitfield(m_regs.noise_state(),0)?-result:result;}
template<class R> void fm_operator<R>::keyonoff(uint32_t on,keyon_type type){m_keyon_live=(m_keyon_live&~(1<<int(type)))|(bitfield(on,0)<<int(type));}
template<class R> void fm_operator<R>::start_attack(bool restart){if(m_env_state==EG_ATTACK)return;m_env_state=EG_ATTACK;if(R::EG_HAS_SSG&&!restart)m_ssg_inverted=m_regs.op_ssg_eg_enable(m_opoffs)&bitfield(m_regs.op_ssg_eg_mode(m_opoffs),2);if(!restart)m_phase=0;if(m_cache.eg_rate[EG_ATTACK]>=62)m_env_attenuation=0;}
template<class R> void fm_operator<R>::start_release(){if(m_env_state>=EG_RELEASE)return;m_env_state=EG_RELEASE;if(R::EG_HAS_SSG&&m_ssg_inverted){m_env_attenuation=(0x200-m_env_attenuation)&0x3ff;m_ssg_inverted=false;}}
template<class R> void fm_operator<R>::clock_keystate(uint32_t key){if((key^m_key_state)!=0){m_key_state=key;if(key){if(R::EG_HAS_DEPRESS&&m_env_attenuation<0x200)m_env_state=EG_DEPRESS;else start_attack();}else start_release();}}
template<class R> void fm_operator<R>::clock_ssg_eg_state(){if(!bitfield(m_env_attenuation,9))return;uint32_t mode=m_regs.op_ssg_eg_mode(m_opoffs);if(bitfield(mode,0)){m_ssg_inverted=bitfield(mode,2)^bitfield(mode,1);if(m_env_state!=EG_ATTACK)m_env_attenuation=m_ssg_inverted?0x200:0x3ff;}else{m_ssg_inverted^=bitfield(mode,1);if(m_env_state==EG_DECAY||m_env_state==EG_SUSTAIN)start_attack(true);if(bitfield(mode,1)==0)m_phase=0;}if(m_env_state==EG_RELEASE)m_env_attenuation=0x3ff;}
template<class R> void fm_operator<R>::clock_envelope(uint32_t ec){if(m_env_state==EG_ATTACK&&m_env_attenuation==0)m_env_state=EG_DECAY;if(m_env_state==EG_DECAY&&m_env_attenuation>=m_cache.eg_sustain)m_env_state=EG_SUSTAIN;uint32_t rate=m_cache.eg_rate[m_env_state],shift=rate>>2;ec<<=shift;if(bitfield(ec,0,11)!=0)return;uint32_t bits=bitfield(ec,(shift<=11)?11:shift,3),inc=attenuation_increment(rate,bits);if(m_env_state==EG_ATTACK){if(rate<62)m_env_attenuation+=(~m_env_attenuation*inc)>>4;}else{if(!m_regs.op_ssg_eg_enable(m_opoffs))m_env_attenuation+=inc;else if(m_env_attenuation<0x200)m_env_attenuation+=4*inc;if(m_env_attenuation>=0x400)m_env_attenuation=0x3ff;if(R::EG_HAS_DEPRESS&&m_env_state==EG_DEPRESS&&m_env_attenuation>=0x200)start_attack();if(R::EG_HAS_REVERB&&m_env_state==EG_RELEASE&&m_env_attenuation>=0xc0)m_env_state=EG_REVERB;}}
template<class R> void fm_operator<R>::clock_phase(int32_t pm){uint32_t step=m_cache.phase_step;if(step==opdata_cache::PHASE_STEP_DYNAMIC)step=m_regs.compute_phase_step(m_choffs,m_opoffs,m_cache,pm);m_phase+=step;}
template<class R> uint32_t fm_operator<R>::envelope_attenuation(uint32_t am)const{uint32_t r=m_env_attenuation>>m_cache.eg_shift;if(R::EG_HAS_SSG&&m_ssg_inverted)r=(0x200-r)&0x3ff;if(m_regs.op_lfo_am_enable(m_opoffs))r+=am;r+=m_cache.total_level;return std::min<uint32_t>(r,0x3ff);}

template<class R> fm_channel<R>::fm_channel(fm_engine_base<R>&owner,uint32_t choffs):m_choffs(choffs),m_feedback{0,0},m_feedback_in(0),m_op{{nullptr,nullptr,nullptr,nullptr}},m_regs(owner.regs()),m_owner(owner){}
template<class R> void fm_channel<R>::reset(){m_feedback[0]=m_feedback[1]=0;m_feedback_in=0;}
template<class R> void fm_channel<R>::save_restore(ymfm_saved_state&s){s.save_restore(m_feedback[0]);s.save_restore(m_feedback[1]);s.save_restore(m_feedback_in);}
template<class R> void fm_channel<R>::keyonoff(uint32_t states,keyon_type type,uint32_t ch){for(uint32_t i=0;i<m_op.size();i++)if(m_op[i])m_op[i]->keyonoff(bitfield(states,i),type);if(debug::LOG_KEYON_EVENTS&&((debug::GLOBAL_FM_CHANNEL_MASK>>ch)&1))for(uint32_t i=0;i<m_op.size();i++)if(m_op[i])debug::log_keyon("%c%s\n",bitfield(states,i)?'+':'-',m_regs.log_keyon(m_choffs,m_op[i]->opoffs()).c_str());}
template<class R> bool fm_channel<R>::prepare(){uint32_t active=0;for(uint32_t i=0;i<m_op.size();i++)if(m_op[i]&&m_op[i]->prepare())active|=1<<i;return active!=0;}
template<class R> void fm_channel<R>::clock(uint32_t ec,int32_t pm){m_feedback[0]=m_feedback[1];m_feedback[1]=m_feedback_in;for(auto*op:m_op)if(op)op->clock(ec,pm);}

template<class R> void fm_channel<R>::output_4op(output_data&out,uint32_t rshift,int32_t clipmax)const{
    uint32_t am=m_regs.lfo_am_offset(m_choffs);int32_t opmod=0;uint32_t fb=m_regs.ch_feedback(m_choffs);if(fb)opmod=(m_feedback[0]+m_feedback[1])>>(10-fb);int32_t o1=m_feedback_in=m_op[0]->compute_volume(m_op[0]->phase()+opmod,am);if(!m_regs.ch_output_any(m_choffs))return;
#define ALG(a,b,c,d,e,f) ((a)|((b)<<1)|((c)<<4)|((d)<<7)|((e)<<8)|((f)<<9))
    static uint16_t const alg[8]={ALG(1,2,3,0,0,0),ALG(0,5,3,0,0,0),ALG(0,2,6,0,0,0),ALG(1,0,7,0,0,0),ALG(1,0,3,0,1,0),ALG(1,1,1,0,1,1),ALG(1,0,0,0,1,1),ALG(0,0,0,1,1,1)};
#undef ALG
    uint32_t a=alg[m_regs.ch_algorithm(m_choffs)];int16_t o[8];o[0]=0;o[1]=o1;opmod=o[bitfield(a,0,1)]>>1;o[2]=m_op[1]->compute_volume(m_op[1]->phase()+opmod,am);o[5]=o[1]+o[2];opmod=o[bitfield(a,1,3)]>>1;o[3]=m_op[2]->compute_volume(m_op[2]->phase()+opmod,am);o[6]=o[1]+o[3];o[7]=o[2]+o[3];int32_t result;if(m_regs.noise_enable()&&m_choffs==7)result=m_op[3]->compute_noise_volume(am);else{opmod=o[bitfield(a,4,3)]>>1;result=m_op[3]->compute_volume(m_op[3]->phase()+opmod,am);}result>>=rshift;int32_t mn=-clipmax-1;if(bitfield(a,7))result=clamp(result+(o[1]>>rshift),mn,clipmax);if(bitfield(a,8))result=clamp(result+(o[2]>>rshift),mn,clipmax);if(bitfield(a,9))result=clamp(result+(o[3]>>rshift),mn,clipmax);add_to_output(m_choffs,out,result);
}
template<class R> void fm_channel<R>::output_2op(output_data&,uint32_t,int32_t)const{}
template<class R> void fm_channel<R>::output_rhythm_ch6(output_data&,uint32_t,int32_t)const{}
template<class R> void fm_channel<R>::output_rhythm_ch7(uint32_t,output_data&,uint32_t,int32_t)const{}
template<class R> void fm_channel<R>::output_rhythm_ch8(uint32_t,output_data&,uint32_t,int32_t)const{}

template<class R> fm_engine_base<R>::fm_engine_base(ymfm_interface&intf):m_intf(intf),m_env_counter(0),m_status(0),m_clock_prescale(R::DEFAULT_PRESCALE),m_irq_mask(STATUS_TIMERA|STATUS_TIMERB),m_irq_state(0),m_timer_running{0,0},m_total_clocks(0),m_active_channels(ALL_CHANNELS),m_modified_channels(ALL_CHANNELS),m_prepare_count(0){m_intf.m_engine=this;for(uint32_t c=0;c<CHANNELS;c++)m_channel[c]=std::unique_ptr<fm_channel<R>>(new fm_channel<R>(*this,R::channel_offset(c)));for(uint32_t o=0;o<OPERATORS;o++)m_operator[o]=std::unique_ptr<fm_operator<R>>(new fm_operator<R>(*this,R::operator_offset(o)));assign_operators();}
template<class R> void fm_engine_base<R>::reset(){set_reset_status(0,0xff);m_regs.reset();write(R::REG_MODE,0);for(auto&c:m_channel)c->reset();for(auto&o:m_operator)o->reset();m_env_counter=0;m_total_clocks=0;m_prepare_count=0;m_modified_channels=ALL_CHANNELS;m_active_channels=ALL_CHANNELS;}
template<class R> void fm_engine_base<R>::save_restore(ymfm_saved_state&s){s.save_restore(m_env_counter);s.save_restore(m_status);s.save_restore(m_clock_prescale);s.save_restore(m_irq_mask);s.save_restore(m_irq_state);s.save_restore(m_timer_running[0]);s.save_restore(m_timer_running[1]);s.save_restore(m_total_clocks);m_regs.save_restore(s);for(uint32_t c=0;c<CHANNELS;c++)m_channel[c]->save_restore(s);for(uint32_t o=0;o<OPERATORS;o++)m_operator[o]->save_restore(s);invalidate_caches();}
template<class R> uint32_t fm_engine_base<R>::clock(uint32_t mask){m_total_clocks++;if(m_modified_channels||m_prepare_count++>=4096){m_active_channels=0;for(uint32_t c=0;c<CHANNELS;c++)if(bitfield(mask,c)&&m_channel[c]->prepare())m_active_channels|=1<<c;m_modified_channels=m_prepare_count=0;}if(R::EG_CLOCK_DIVIDER==1)m_env_counter+=4;else if(bitfield(++m_env_counter,0,2)==R::EG_CLOCK_DIVIDER)m_env_counter+=4-R::EG_CLOCK_DIVIDER;int32_t pm=m_regs.clock_noise_and_lfo();for(uint32_t c=0;c<CHANNELS;c++)if(bitfield(mask,c))m_channel[c]->clock(m_env_counter,pm);return m_env_counter;}
template<class R> void fm_engine_base<R>::output(output_data&out,uint32_t rs,int32_t cm,uint32_t mask)const{mask&=debug::GLOBAL_FM_CHANNEL_MASK;if(!YMFM_DEBUG_LOG_WAVFILES)mask&=m_active_channels;for(uint32_t c=0;c<CHANNELS;c++)if(bitfield(mask,c))m_channel[c]->output_4op(out,rs,cm);}
template<class R> void fm_engine_base<R>::write(uint16_t reg,uint8_t data){debug::log_fm_write("%03X = %02X\n",reg,data);if(reg==R::REG_MODE){m_intf.ymfm_sync_mode_write(data);return;}m_modified_channels=ALL_CHANNELS;uint32_t ch,mask;if(m_regs.write(reg,data,ch,mask)&&ch<CHANNELS)m_channel[ch]->keyonoff(mask,KEYON_NORMAL,ch);}
template<class R> uint8_t fm_engine_base<R>::status()const{return m_status&~STATUS_BUSY&~m_regs.status_mask();}
template<class R> void fm_engine_base<R>::assign_operators(){typename R::operator_mapping map;m_regs.operator_map(map);for(uint32_t c=0;c<CHANNELS;c++)for(uint32_t i=0;i<4;i++){uint32_t o=bitfield(map.chan[c],8*i,8);m_channel[c]->assign(i,o==0xff?nullptr:m_operator[o].get());}}
template<class R> void fm_engine_base<R>::update_timer(uint32_t t,uint32_t en,int32_t delta){if(en&&!m_timer_running[t]){uint32_t period=t==0?(1024-m_regs.timer_a_value()):16*(256-m_regs.timer_b_value());period+=delta;m_intf.ymfm_set_timer(t,period*OPERATORS*m_clock_prescale);m_timer_running[t]=1;}else if(!en){m_intf.ymfm_set_timer(t,-1);m_timer_running[t]=0;}}
template<class R> void fm_engine_base<R>::engine_timer_expired(uint32_t t){if(t==0&&m_regs.enable_timer_a())set_reset_status(STATUS_TIMERA,0);else if(t==1&&m_regs.enable_timer_b())set_reset_status(STATUS_TIMERB,0);if(t==0&&m_regs.csm())for(uint32_t c=0;c<CHANNELS;c++)if(bitfield(R::CSM_TRIGGER_MASK,c)){m_channel[c]->keyonoff(0xf,KEYON_CSM,c);m_modified_channels|=1<<c;}m_timer_running[t]=false;update_timer(t,1,0);}
template<class R> void fm_engine_base<R>::engine_check_interrupts(){uint8_t old=m_irq_state;m_irq_state=((m_status&m_irq_mask&~m_regs.status_mask())!=0);if(m_irq_state)m_status|=STATUS_IRQ;else m_status&=~STATUS_IRQ;if(old!=m_irq_state)m_intf.ymfm_update_irq(m_irq_state!=0);}
template<class R> void fm_engine_base<R>::engine_mode_write(uint8_t data){m_modified_channels=ALL_CHANNELS;uint32_t a,b;m_regs.write(R::REG_MODE,data,a,b);uint8_t reset=0;if(m_regs.reset_timer_b())reset|=R::STATUS_TIMERB;if(m_regs.reset_timer_a())reset|=R::STATUS_TIMERA;set_reset_status(0,reset);update_timer(1,m_regs.load_timer_b(),-(m_total_clocks&15));update_timer(0,m_regs.load_timer_a(),0);}

} // namespace ymfm
