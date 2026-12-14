#include "Emulator.h"
#include <fstream>
#include <cstdio>

namespace board_qix {

Emulator::Emulator()
    : vaddr_hi_(0), vaddr_lo_(0), scanline_(0), scanline_latch_(0),
      rom_loaded_(false), frame_(0), audio_cycle_rem_(0), main_cycle_credit_(0),
      video_cycle_credit_(0), audio_cycle_credit_(0), coin_lockout_(true),
      coin_counter_line_(false), coin_counter_(0) {
    shared_.fill(0);
    mainram_.fill(0);
    nvram_.fill(0); // MAME models a brand-new Qix CMOS store as all zero.
    vram_.fill(0);
    maincpu_.connect([this](u16 a) { return mainRead(a); },
                     [this](u16 a, u8 v) { mainWrite(a, v); });
    videocpu_.connect([this](u16 a) { return videoRead(a); },
                      [this](u16 a, u8 v) { videoWrite(a, v); });
    configurePIAs();
}

void Emulator::configurePIAs() {
    pia0_.setReadA([this]() { return input_.p1Port(); });
    pia0_.setReadB([this]() { return input_.coinPort(); });
    pia0_.setPortAInputOverrideMask(0xff);

    pia1_.setReadA([]() { return u8(0xff); }); // SPARE
    pia1_.setReadB([]() { return u8(0xff); }); // IN0
    pia1_.setPortAInputOverrideMask(0xff);

    pia2_.setReadA([this]() { return input_.p2Port(); });
    // U30 port B is an external output.  Un-driven/tri-stated input bits read
    // as zero on this board, matching the PIA's Qix-specific TS callback.
    pia2_.setReadB([]() { return u8(0x00); });
    pia2_.setWriteB([this](u8 v) {
        coin_lockout_ = (v & 0x04) == 0;  // bit 2: active-low lockout
        const bool counter = (v & 0x02) != 0; // bit 1: mechanical counter
        if (counter && !coin_counter_line_) ++coin_counter_;
        coin_counter_line_ = counter;
    });
    pia2_.setPortAInputOverrideMask(0xff);

    // PIA 3 is the data/sound communication PIA.  Both of its interrupt
    // outputs are wire-ORed onto the data CPU IRQ input.
    // On the data/sound PIA, undriven port-B pins are pulled high.  This is
    // distinct from PIA 2 coin-control and the sound-board DAC PIA, whose
    // tri-stated B pins are modeled low.
    sndpia0_.setPortBTriStateValue(0xff);
    sndpia0_.setIRQOut([this](bool state) { maincpu_.setIRQ(state); });
    sndpia0_.setCB2Out([this](bool state) {
        if (video_.flip() != state) {
            video_.updatePartial(scanline_, vram_);
            video_.setFlip(state);
        }
    });
    audio_.connectMainPIA(sndpia0_);
}

bool Emulator::loadEmbeddedRomSet(std::string& error) {
    if (!roms_.loadEmbedded(error)) return false;
    audio_.setROM(roms_.audio());
    rom_loaded_ = true;
    reset();
    return true;
}

bool Emulator::loadNvramFile(const std::string& path, std::string& error) {
    error.clear();
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) return true; // First run: zero-filled CMOS enters Qix operator setup.

    std::array<u8, 0x400> temp;
    in.read(reinterpret_cast<char*>(temp.data()), temp.size());
    if (in.gcount() != static_cast<std::streamsize>(temp.size())) {
        error = "Qix NVRAM file has the wrong size (expected 1024 bytes): " + path;
        return false;
    }
    char extra = 0;
    if (in.read(&extra, 1)) {
        error = "Qix NVRAM file is larger than 1024 bytes: " + path;
        return false;
    }
    nvram_ = temp;
    return true;
}

bool Emulator::saveNvramFile(const std::string& path, std::string& error) const {
    error.clear();
    const std::string temp = path + ".tmp";
    {
        std::ofstream out(temp.c_str(), std::ios::binary | std::ios::trunc);
        if (!out) {
            error = "Could not write Qix NVRAM: " + temp;
            return false;
        }
        out.write(reinterpret_cast<const char*>(nvram_.data()), static_cast<std::streamsize>(nvram_.size()));
        if (!out) {
            error = "Failed while writing Qix NVRAM: " + temp;
            return false;
        }
    }
    if (std::rename(temp.c_str(), path.c_str()) != 0) {
        std::remove(temp.c_str());
        error = "Could not replace Qix NVRAM file: " + path;
        return false;
    }
    return true;
}

void Emulator::reset() {
    shared_.fill(0);
    mainram_.fill(0);
    // The 1K CMOS RAM is battery-backed and must survive a machine reset.
    vram_.fill(0);
    vaddr_hi_ = vaddr_lo_ = 0;
    scanline_ = 0;
    scanline_latch_ = 0;
    frame_ = 0;
    audio_cycle_rem_ = 0;
    main_cycle_credit_ = video_cycle_credit_ = audio_cycle_credit_ = 0;
    coin_lockout_ = true;
    coin_counter_line_ = false;
    // The cabinet coin meter is mechanical bookkeeping and is not cleared by
    // a board reset.  Only its driven line returns inactive.
    input_.reset();
    video_.reset();
    pia0_.reset();
    pia1_.reset();
    pia2_.reset();
    sndpia0_.reset();
    configurePIAs();
    audio_.setROM(roms_.audio());
    audio_.reset();
    maincpu_.reset();
    videocpu_.reset();
}

u8 Emulator::mainRead(u16 a) {
    if (a >= 0xa000) return roms_.main()[a];
    if (a >= 0x8000 && a <= 0x83ff) return shared_[a & 0x3ff];
    if (a >= 0x8400 && a <= 0x87ff) return mainram_[a & 0x3ff];
    if (a >= 0x8800 && a <= 0x8bff) return 0x00; // diagnostic-only 6850 ACIA, not populated here
    if (a >= 0x8c00 && a <= 0x8fff) {
        if ((a & 1) == 0) videocpu_.setFIRQ(true);
        else maincpu_.setFIRQ(false);
        return 0xff;
    }
    if (a >= 0x9000 && a <= 0x93ff) return sndpia0_.read(a & 3);
    if (a >= 0x9400 && a <= 0x97ff) return pia0_.read(a & 3);
    if (a >= 0x9800 && a <= 0x9bff) return pia1_.read(a & 3);
    if (a >= 0x9c00 && a <= 0x9fff) return pia2_.read(a & 3);
    return 0xff;
}

void Emulator::mainWrite(u16 a, u8 v) {
    if (a >= 0x8000 && a <= 0x83ff) { shared_[a & 0x3ff] = v; return; }
    if (a >= 0x8400 && a <= 0x87ff) { mainram_[a & 0x3ff] = v; return; }
    if (a >= 0x8800 && a <= 0x8bff) return; // diagnostic ACIA
    if (a >= 0x8c00 && a <= 0x8fff) {
        if ((a & 1) == 0) videocpu_.setFIRQ(true);
        else maincpu_.setFIRQ(false);
        return;
    }
    if (a >= 0x9000 && a <= 0x93ff) { sndpia0_.write(a & 3, v); return; }
    if (a >= 0x9400 && a <= 0x97ff) { pia0_.write(a & 3, v); return; }
    if (a >= 0x9800 && a <= 0x9bff) { pia1_.write(a & 3, v); return; }
    if (a >= 0x9c00 && a <= 0x9fff) { pia2_.write(a & 3, v); return; }
}

u8 Emulator::videoRead(u16 a) {
    if (a >= 0xa000) return roms_.video()[a];
    if (a < 0x8000) {
        const u16 off = u16(a + ((vaddr_hi_ & 0x80) << 8));
        return vram_[off];
    }
    if (a <= 0x83ff) return shared_[a & 0x3ff];
    if (a >= 0x8400 && a <= 0x87ff) return nvram_[a & 0x3ff];
    if (a >= 0x8c00 && a <= 0x8fff) {
        if ((a & 1) == 0) maincpu_.setFIRQ(true);
        else videocpu_.setFIRQ(false);
        return 0xff;
    }
    if (a >= 0x9000 && a <= 0x93ff) return video_.readPalette(a & 0x3ff);
    if (a >= 0x9400 && a <= 0x97ff) {
        switch (a & 3) {
            case 0: return vram_[(u16(vaddr_hi_) << 8) | vaddr_lo_];
            default:return 0xff;
        }
    }
    if (a >= 0x9800 && a <= 0x9bff) return scanline_latch_;
    if (a >= 0x9c00 && a <= 0x9fff) return (a & 1) ? video_.readCRTC() : u8(0xff);
    return 0xff;
}

void Emulator::videoWrite(u16 a, u8 v) {
    if (a < 0x8000) {
        // Qix can deliberately write behind the display beam.  Preserve the
        // already-scanned portion before changing VRAM.
        video_.updatePartial(scanline_, vram_);
        const u16 off = u16(a + ((vaddr_hi_ & 0x80) << 8));
        vram_[off] = v;
        return;
    }
    if (a >= 0x8000 && a <= 0x83ff) { shared_[a & 0x3ff] = v; return; }
    if (a >= 0x8400 && a <= 0x87ff) { nvram_[a & 0x3ff] = v; return; }
    if (a >= 0x8800 && a <= 0x8bff) {
        const u8 bank = v & 3;
        if (bank != video_.paletteBank()) {
            video_.updatePartial(scanline_, vram_);
            video_.setPaletteBank(bank);
        }
        return;
    }
    if (a >= 0x8c00 && a <= 0x8fff) {
        if ((a & 1) == 0) maincpu_.setFIRQ(true);
        else videocpu_.setFIRQ(false);
        return;
    }
    if (a >= 0x9000 && a <= 0x93ff) {
        const int offset = a & 0x3ff;
        if ((offset >> 8) == video_.paletteBank() && video_.readPalette(offset) != v)
            video_.updatePartial(scanline_, vram_);
        video_.writePalette(offset, v);
        return;
    }
    if (a >= 0x9400 && a <= 0x97ff) {
        switch (a & 3) {
            case 0:
                video_.updatePartial(scanline_, vram_);
                vram_[(u16(vaddr_hi_) << 8) | vaddr_lo_] = v;
                break;
            case 2: vaddr_hi_ = v; break;
            case 3: vaddr_lo_ = v; break;
            default: break;
        }
        return;
    }
    if (a >= 0x9c00 && a <= 0x9fff) {
        if (a & 1) {
            // MC6845 timing/start-address registers are mostly write-only.
            // Compare against the controller's internal masked register image,
            // not external readback (which is zero for those registers), or a
            // write-to-zero can incorrectly skip the raster partial update.
            if (video_.selectedCRTCWriteWouldChange(v))
                video_.updatePartial(scanline_, vram_);
            video_.writeCRTC(v);
        } else {
            video_.setCRTCAddress(v);
        }
    }
}

void Emulator::runFrame() {
    if (!rom_loaded_) return;

    // The two 6809E CPUs are 1.25 MHz (5 MHz pixel clock / 4).  Qix is very
    // sensitive to communication latency, so schedule all three CPUs at
    // instruction granularity against a common emulated-time axis.
    int mainCycles = main_cycle_credit_;
    int videoCycles = video_cycle_credit_;
    int audioCycles = audio_cycle_credit_;
    int audioTarget = 0;

    video_.beginFrame();

    for (int y = 0; y < QixTiming::VerticalTotal; ++y) {
        scanline_ = y;

        if (y < QixTiming::VisibleHeight && video_.displayEnabledForRaster(y))
            scanline_latch_ = video_.scanlineLatchForRaster(y);

        // PIA 3 CB1 is driven by the MC6845 VSYNC signal.  The original
        // MC6845 pulse is 16 raster lines, beginning at CRTC register 7.
        sndpia0_.setCB1(video_.vsyncForRaster(y));

        const int cpuTarget = (y + 1) * (QixTiming::HorizontalTotal / 4);
        audio_cycle_rem_ += u64(QixTiming::AudioCpuClockHz) * QixTiming::HorizontalTotal;
        audioTarget += int(audio_cycle_rem_ / QixTiming::PixelClockHz);
        audio_cycle_rem_ %= QixTiming::PixelClockHz;

        while (mainCycles < cpuTarget || videoCycles < cpuTarget || audioCycles < audioTarget) {
            int which = -1;
            u64 best = ~u64(0);

            if (mainCycles < cpuTarget) {
                const u64 t = u64(mainCycles) * u64(QixTiming::AudioCpuClockHz);
                if (t < best) { best = t; which = 0; }
            }
            if (videoCycles < cpuTarget) {
                const u64 t = u64(videoCycles) * u64(QixTiming::AudioCpuClockHz);
                if (t < best) { best = t; which = 1; }
            }
            if (audioCycles < audioTarget) {
                const u64 t = u64(audioCycles) * u64(QixTiming::CpuClockHz);
                if (t < best) { best = t; which = 2; }
            }

            if (which == 0) mainCycles += maincpu_.step();
            else if (which == 1) videoCycles += videocpu_.step();
            else if (which == 2) audioCycles += audio_.stepCpu();
            else break;
        }

        // If no visible memory/palette write forced an earlier partial update,
        // commit this scanline now using the state that actually reached it.
        if (y < QixTiming::VisibleHeight)
            video_.updatePartial(y, vram_);
    }

    sndpia0_.setCB1(false);
    video_.finishFrame(vram_);
    scanline_ = 0;
    main_cycle_credit_ = mainCycles - QixTiming::CpuCyclesPerFrame;
    video_cycle_credit_ = videoCycles - QixTiming::CpuCyclesPerFrame;
    audio_cycle_credit_ = audioCycles - audioTarget;
    ++frame_;
}


} // namespace board_qix
