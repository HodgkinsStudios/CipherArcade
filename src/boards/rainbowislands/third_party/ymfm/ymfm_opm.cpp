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

#include "ymfm_opm.h"
#include "ymfm_fm.ipp"

namespace ymfm {

opm_registers::opm_registers():m_lfo_counter(0),m_noise_lfsr(1),m_noise_counter(0),m_noise_state(0),m_noise_lfo(0),m_lfo_am(0){
    for(uint32_t i=0;i<WAVEFORM_LENGTH;i++)m_waveform[0][i]=abs_sin_attenuation(i)|(bitfield(i,9)<<15);
    for(uint32_t i=0;i<LFO_WAVEFORM_LENGTH;i++){
        uint8_t am=i^0xff,pm=i;m_lfo_waveform[0][i]=am|(pm<<8);
        am=bitfield(i,7)?0:0xff;pm=am^0x80;m_lfo_waveform[1][i]=am|(pm<<8);
        am=bitfield(i,7)?uint8_t(i<<1):uint8_t((i^0xff)<<1);pm=bitfield(i,6)?am:uint8_t(~am);m_lfo_waveform[2][i]=am|(pm<<8);
        m_lfo_waveform[3][i]=0;
    }
}
void opm_registers::reset(){std::fill_n(&m_regdata[0],REGISTERS,0);for(int i=0;i<8;i++)m_regdata[0x20+i]=0xc0;m_lfo_counter=0;m_noise_lfsr=1;m_noise_counter=m_noise_state=m_noise_lfo=m_lfo_am=0;}
void opm_registers::save_restore(ymfm_saved_state&s){s.save_restore(m_lfo_counter);s.save_restore(m_lfo_am);s.save_restore(m_noise_lfsr);s.save_restore(m_noise_counter);s.save_restore(m_noise_state);s.save_restore(m_noise_lfo);s.save_restore(m_regdata);}
void opm_registers::operator_map(operator_mapping&d)const{static const operator_mapping m={{operator_list(0,16,8,24),operator_list(1,17,9,25),operator_list(2,18,10,26),operator_list(3,19,11,27),operator_list(4,20,12,28),operator_list(5,21,13,29),operator_list(6,22,14,30),operator_list(7,23,15,31)}};d=m;}
bool opm_registers::write(uint16_t index,uint8_t data,uint32_t&channel,uint32_t&opmask){assert(index<REGISTERS);if(index==0x19)m_regdata[index+bitfield(data,7)]=data;else if(index!=0x1a)m_regdata[index]=data;if(index==0x08){channel=bitfield(data,0,3);opmask=bitfield(data,3,4);return true;}return false;}
int32_t opm_registers::clock_noise_and_lfo(){uint32_t freq=noise_frequency();for(int rep=0;rep<2;rep++){m_noise_lfsr<<=1;m_noise_lfsr|=bitfield(m_noise_lfsr,17)^bitfield(m_noise_lfsr,14)^1;if(m_noise_counter++>=freq){m_noise_counter=0;m_noise_state=bitfield(m_noise_lfsr,17);}}uint32_t rate=lfo_rate();m_lfo_counter+=(0x10|bitfield(rate,0,4))<<bitfield(rate,4,4);if(lfo_reset())m_lfo_counter=0;uint32_t lfo=bitfield(m_lfo_counter,22,8);uint32_t n=bitfield(m_noise_lfsr,17,8);m_lfo_waveform[3][(lfo+1)&0xff]=n|(n<<8);int32_t ap=m_lfo_waveform[lfo_waveform()][lfo];m_lfo_am=((ap&0xff)*lfo_am_depth())>>7;return ((ap>>8)*int32_t(lfo_pm_depth()))>>7;}
uint32_t opm_registers::lfo_am_offset(uint32_t c)const{uint32_t s=ch_lfo_am_sens(c);return s?m_lfo_am<<(s-1):0;}
void opm_registers::cache_operator_data(uint32_t c,uint32_t o,opdata_cache&cache){cache.waveform=&m_waveform[0][0];uint32_t bf=cache.block_freq=ch_block_freq(c);uint32_t key=bitfield(bf,8,5);cache.detune=detune_adjustment(op_detune(o),key);cache.multiple=op_multiple(o)*2;if(!cache.multiple)cache.multiple=1;cache.phase_step=(lfo_pm_depth()==0||ch_lfo_pm_sens(c)==0)?compute_phase_step(c,o,cache,0):opdata_cache::PHASE_STEP_DYNAMIC;cache.total_level=op_total_level(o)<<3;cache.eg_sustain=op_sustain_level(o);cache.eg_sustain|=(cache.eg_sustain+1)&0x10;cache.eg_sustain<<=5;uint32_t ksr=key>>(op_ksr(o)^3);cache.eg_rate[EG_ATTACK]=effective_rate(op_attack_rate(o)*2,ksr);cache.eg_rate[EG_DECAY]=effective_rate(op_decay_rate(o)*2,ksr);cache.eg_rate[EG_SUSTAIN]=effective_rate(op_sustain_rate(o)*2,ksr);cache.eg_rate[EG_RELEASE]=effective_rate(op_release_rate(o)*4+2,ksr);}
uint32_t opm_registers::compute_phase_step(uint32_t c,uint32_t o,opdata_cache const&cache,int32_t pm){static const int16_t dt2[4]={0,(600*64+50)/100,(781*64+50)/100,(950*64+50)/100};int32_t delta=dt2[op_detune2(o)];uint32_t pms=ch_lfo_pm_sens(c);if(pms){if(pms<6)delta+=pm>>(6-pms);else delta+=int32_t(uint32_t(pm)<<(pms-5));}uint32_t step=opm_key_code_to_phase_step(cache.block_freq,delta);step+=cache.detune;return(step*cache.multiple)>>1;}
std::string opm_registers::log_keyon(uint32_t,uint32_t){return std::string();}

ym2151::ym2151(ymfm_interface&intf,opm_variant v):m_variant(v),m_address(0),m_fm(intf){}
void ym2151::reset(){m_fm.reset();}
void ym2151::save_restore(ymfm_saved_state&s){m_fm.save_restore(s);s.save_restore(m_address);}
uint8_t ym2151::read_status(){uint8_t r=m_fm.status();if(m_fm.intf().ymfm_is_busy())r|=fm_engine::STATUS_BUSY;return r;}
uint8_t ym2151::read(uint32_t off){if((off&1)==0)return 0xff;return read_status();}
void ym2151::write_address(uint8_t d){m_address=d;}
void ym2151::write_data(uint8_t d){m_fm.write(m_address,d);if(m_address==0x1b)m_fm.intf().ymfm_external_write(ACCESS_IO,0,d>>6);m_fm.intf().ymfm_set_busy_end(32*m_fm.clock_prescale());}
void ym2151::write(uint32_t o,uint8_t d){if((o&1)==0)write_address(d);else write_data(d);}
void ym2151::generate(output_data*out,uint32_t n){for(uint32_t i=0;i<n;i++,out++){m_fm.clock(fm_engine::ALL_CHANNELS);m_fm.output(out->clear(),0,32767,fm_engine::ALL_CHANNELS);out->roundtrip_fp();}}

} // namespace ymfm
