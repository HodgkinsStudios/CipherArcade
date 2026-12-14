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

#ifndef YMFM_H
#define YMFM_H

#pragma once

#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
 #define _CRT_SECURE_NO_WARNINGS
#endif

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <array>
#include <memory>
#include <string>
#include <vector>

namespace ymfm
{

class debug
{
public:
	static constexpr uint32_t GLOBAL_FM_CHANNEL_MASK = 0xffffffff;
	static constexpr uint32_t GLOBAL_ADPCM_A_CHANNEL_MASK = 0xffffffff;
	static constexpr uint32_t GLOBAL_ADPCM_B_CHANNEL_MASK = 0xffffffff;
	static constexpr uint32_t GLOBAL_PCM_CHANNEL_MASK = 0xffffffff;
	static constexpr bool LOG_FM_WRITES = false;
	static constexpr bool LOG_KEYON_EVENTS = false;
	static constexpr bool LOG_UNEXPECTED_READ_WRITES = false;
	template<typename... Params> static void log_fm_write(Params &&... args) { if (LOG_FM_WRITES) log(args...); }
	template<typename... Params> static void log_keyon(Params &&... args) { if (LOG_KEYON_EVENTS) log(args...); }
	template<typename... Params> static void log_unexpected_read_write(Params &&... args) { if  (LOG_UNEXPECTED_READ_WRITES) log(args...); }
	template<typename... Params> static void log(Params &&... args) { printf(args...); }
};

inline uint32_t bitfield(uint32_t value, int start, int length = 1)
{
	return (value >> start) & ((1 << length) - 1);
}

inline int32_t clamp(int32_t value, int32_t minval, int32_t maxval)
{
	if (value < minval) return minval;
	if (value > maxval) return maxval;
	return value;
}

#if defined(__GNUC__)
inline uint8_t count_leading_zeros(uint32_t value)
{
	if (value == 0) return 32;
	return __builtin_clz(value);
}
#elif defined(_MSC_VER)
inline uint8_t count_leading_zeros(uint32_t value)
{
	unsigned long index;
	return _BitScanReverse(&index, value) ? uint8_t(31U - index) : 32U;
}
#else
inline uint8_t count_leading_zeros(uint32_t value)
{
	if (value == 0) return 32;
	uint8_t count;
	for (count = 0; int32_t(value) >= 0; count++) value <<= 1;
	return count;
}
#endif

inline int16_t encode_fp(int32_t value)
{
	if (value < -32768) return (7 << 10) | 0x000;
	if (value > 32767) return (7 << 10) | 0x3ff;
	int32_t scanvalue = value ^ (int32_t(value) >> 31);
	int exponent = 7 - count_leading_zeros(scanvalue << 17);
	exponent = std::max(exponent, 1);
	int32_t mantissa = value >> (exponent - 1);
	return ((exponent << 10) | (mantissa & 0x3ff)) ^ 0x200;
}

inline int16_t decode_fp(int16_t value)
{
	value ^= 0x1e00;
	return int16_t(value << 6) >> bitfield(value, 10, 3);
}

inline int16_t roundtrip_fp(int32_t value)
{
	if (value < -32768) return -32768;
	if (value > 32767) return 32767;
	int32_t scanvalue = value ^ (int32_t(value) >> 31);
	int exponent = 7 - count_leading_zeros(scanvalue << 17);
	exponent = std::max(exponent, 1);
	exponent -= 1;
	int32_t mask = (1 << exponent) - 1;
	return value & ~mask;
}

enum envelope_state : uint32_t
{
	EG_DEPRESS = 0,
	EG_ATTACK = 1,
	EG_DECAY = 2,
	EG_SUSTAIN = 3,
	EG_RELEASE = 4,
	EG_REVERB = 5,
	EG_STATES = 6
};

enum access_class : uint32_t
{
	ACCESS_IO = 0,
	ACCESS_ADPCM_A,
	ACCESS_ADPCM_B,
	ACCESS_PCM,
	ACCESS_CLASSES
};

template<int NumOutputs>
struct ymfm_output
{
	ymfm_output &clear() { for (uint32_t index = 0; index < NumOutputs; index++) data[index] = 0; return *this; }
	ymfm_output &clamp16() { for (uint32_t index = 0; index < NumOutputs; index++) data[index] = clamp(data[index], -32768, 32767); return *this; }
	ymfm_output &roundtrip_fp() { for (uint32_t index = 0; index < NumOutputs; index++) data[index] = ymfm::roundtrip_fp(data[index]); return *this; }
	int32_t data[NumOutputs];
};

template<int Channels>
class ymfm_wavfile
{
public:
	ymfm_wavfile(uint32_t samplerate = 44100) : m_samplerate(samplerate) { }
	ymfm_wavfile &set_index(uint32_t index) { m_index = index; return *this; }
	ymfm_wavfile &set_samplerate(uint32_t samplerate) { m_samplerate = samplerate; return *this; }
	~ymfm_wavfile()
	{
		if (!m_buffer.empty())
		{
			char name[20]; snprintf(&name[0], sizeof(name), "wavlog-%02d.wav", m_index);
			FILE *out = fopen(name, "wb");
			uint8_t header[44];
			memcpy(&header[0], "RIFF", 4); *(uint32_t *)&header[4] = m_buffer.size() * 2 + 44 - 8;
			memcpy(&header[8], "WAVE", 4); memcpy(&header[12], "fmt ", 4); *(uint32_t *)&header[16] = 16;
			*(uint16_t *)&header[20] = 1; *(uint16_t *)&header[22] = Channels; *(uint32_t *)&header[24] = m_samplerate;
			*(uint32_t *)&header[28] = m_samplerate * 2 * Channels; *(uint16_t *)&header[32] = 2 * Channels;
			*(uint16_t *)&header[34] = 16; memcpy(&header[36], "data", 4); *(uint32_t *)&header[40] = m_buffer.size() * 2;
			fwrite(&header[0], 1, sizeof(header), out); fwrite(&m_buffer[0], 2, m_buffer.size(), out); fclose(out);
		}
	}
	template<int Outputs> void add(ymfm_output<Outputs> output)
	{
		int16_t sum[Channels] = { 0 };
		for (int index = 0; index < Outputs; index++) sum[index % Channels] += output.data[index];
		for (int index = 0; index < Channels; index++) m_buffer.push_back(sum[index]);
	}
	template<int Outputs> void add(ymfm_output<Outputs> output, ymfm_output<Outputs> const &ref)
	{
		int16_t sum[Channels] = { 0 };
		for (int index = 0; index < Outputs; index++) sum[index % Channels] += output.data[index] - ref.data[index];
		for (int index = 0; index < Channels; index++) m_buffer.push_back(sum[index]);
	}
private:
	uint32_t m_index;
	uint32_t m_samplerate;
	std::vector<int16_t> m_buffer;
};

class ymfm_saved_state
{
public:
	ymfm_saved_state(std::vector<uint8_t> &buffer, bool saving) : m_buffer(buffer), m_offset(saving ? -1 : 0) { if (saving) buffer.resize(0); }
	bool saving() const { return (m_offset < 0); }
	template<typename DataType> void save_restore(DataType &data) { if (saving()) save(data); else restore(data); }
	void save(bool &data) { write(data ? 1 : 0); }
	void save(int8_t &data) { write(data); } void save(uint8_t &data) { write(data); }
	void save(int16_t &data) { write(uint8_t(data)).write(data >> 8); } void save(uint16_t &data) { write(uint8_t(data)).write(data >> 8); }
	void save(int32_t &data) { write(data).write(data >> 8).write(data >> 16).write(data >> 24); }
	void save(uint32_t &data) { write(data).write(data >> 8).write(data >> 16).write(data >> 24); }
	void save(envelope_state &data) { write(uint8_t(data)); }
	template<typename DataType, int Count> void save(DataType (&data)[Count]) { for (uint32_t index = 0; index < Count; index++) save(data[index]); }
	void restore(bool &data) { data = read() ? true : false; } void restore(int8_t &data) { data = read(); } void restore(uint8_t &data) { data = read(); }
	void restore(int16_t &data) { data = read(); data |= read() << 8; } void restore(uint16_t &data) { data = read(); data |= read() << 8; }
	void restore(int32_t &data) { data = read(); data |= read() << 8; data |= read() << 16; data |= read() << 24; }
	void restore(uint32_t &data) { data = read(); data |= read() << 8; data |= read() << 16; data |= read() << 24; }
	void restore(envelope_state &data) { data = envelope_state(read()); }
	template<typename DataType, int Count> void restore(DataType (&data)[Count]) { for (uint32_t index = 0; index < Count; index++) restore(data[index]); }
	ymfm_saved_state &write(uint8_t data) { m_buffer.push_back(data); return *this; }
	uint8_t read() { return (m_offset < int32_t(m_buffer.size())) ? m_buffer[m_offset++] : 0; }
private:
	std::vector<uint8_t> &m_buffer;
	int32_t m_offset;
};

class ymfm_engine_callbacks
{
public:
	virtual ~ymfm_engine_callbacks() = default;
	virtual void engine_timer_expired(uint32_t tnum) = 0;
	virtual void engine_check_interrupts() = 0;
	virtual void engine_mode_write(uint8_t data) = 0;
};

class ymfm_interface
{
	template<typename RegisterType> friend class fm_engine_base;
public:
	virtual ~ymfm_interface() = default;
	virtual void ymfm_sync_mode_write(uint8_t data) { m_engine->engine_mode_write(data); }
	virtual void ymfm_sync_check_interrupts() { m_engine->engine_check_interrupts(); }
	virtual void ymfm_set_timer(uint32_t, int32_t) { }
	virtual void ymfm_set_busy_end(uint32_t) { }
	virtual bool ymfm_is_busy() { return false; }
	virtual void ymfm_update_irq(bool) { }
	virtual uint8_t ymfm_external_read(access_class, uint32_t) { return 0; }
	virtual void ymfm_external_write(access_class, uint32_t, uint8_t) { }
protected:
	ymfm_engine_callbacks *m_engine;
};

}

#endif // YMFM_H
