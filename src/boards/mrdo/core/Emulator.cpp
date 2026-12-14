#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedMrDoROM.h"

namespace board_mrdo {

Emulator::Emulator()
    : rom_loaded_(false), machine_cycle_(0), frame_counter_(0), pixel_phase_(0), hpos_(0), scanline_(0) {
    cpu_.connectBus(&bus_);
    cpu_.connectTimingObserver(this);
    bus_.connect(&video_, &audio_, &input_, &cpu_);
}

bool Emulator::installRomSet(const RomSet& set, std::string& error) {
    if (!set.validateCanonicalMrDo(error)) return false;
    const std::vector<u8> program = set.assembledProgramROM();
    if (program.size() != 0x8000 || !bus_.installProgramROM(program)) {
        error = "Mr. Do! program ROM assembly failed.";
        return false;
    }
    rom_set_ = set;
    video_.setGraphicsROMs(set.assembledFgGraphicsROM(), set.assembledBgGraphicsROM(), set.assembledSpriteGraphicsROM());
    const RomFile* hi=set.paletteHighProm(); const RomFile* lo=set.paletteLowProm(); const RomFile* lut=set.spriteLookupProm();
    if (!hi || !lo || !lut) { error="Mr. Do! color PROMs are missing."; return false; }
    video_.setPROMs(hi->data,lo->data,lut->data);
    rom_loaded_=true;
    resetMachine(true);
    error.clear();
    return true;
}

bool Emulator::loadEmbeddedRomSet(std::string& error) {
    RomSet set;
    if (!loadEmbeddedMrDoROM(set,error)) return false;
    return installRomSet(set,error);
}

void Emulator::resetMachine(bool cold) {
    if (cold) {
        bus_.powerOnReset();
        input_.reset();
        audio_.reset();
        machine_cycle_=0;
        frame_counter_=0;
        pixel_phase_=0;
        hpos_=0;
        scanline_=0;
    } else {
        bus_.reset();
    }
    cpu_.reset();
}

void Emulator::reset() { resetMachine(false); }
void Emulator::powerCycle() { resetMachine(true); }

void Emulator::advanceRasterPixels(u64 pixels) {
    // CPU timing callbacks are normally only a handful of T-states, but keep
    // this routine correct for arbitrarily large batches.  Advancing a whole
    // scanline at a time removes the former per-pixel/per-T-state hot loop
    // without changing the raster edge on which VBLANK/IRQ is generated.
    while (pixels != 0) {
        const u64 toLineEnd = static_cast<u64>(MrDoTiming::HorizontalTotal - hpos_);
        if (pixels < toLineEnd) {
            hpos_ += static_cast<int>(pixels);
            return;
        }

        pixels -= toLineEnd;
        hpos_ = 0;
        ++scanline_;
        if (scanline_ == MrDoTiming::VisibleYEnd) {
            // VBLANK begins after visible line 223. The original driver uses
            // a held IRQ0 line, which our bus clears on acknowledge.
            video_.renderFrame(bus_.bgVideoRam(), bus_.fgVideoRam(), bus_.spriteRam());
            cpu_.requestIrq(0xff);
            ++frame_counter_;
        }
        if (scanline_ >= MrDoTiming::VerticalTotal) scanline_ = 0;
    }
}

void Emulator::advanceVideoCycles(int cpuCycles) {
    // Exact rational conversion: 4.9 MHz pixels from 4.1 MHz CPU T-states.
    // Keeping the remainder makes this bit-for-bit deterministic and avoids
    // floating point drift over long runs.
    const u64 accumulated = pixel_phase_ +
        static_cast<u64>(cpuCycles) * MrDoTiming::PixelClockHz;
    const u64 pixels = accumulated / MrDoTiming::CpuClockHz;
    pixel_phase_ = accumulated % MrDoTiming::CpuClockHz;
    if (pixels != 0) advanceRasterPixels(pixels);
}

void Emulator::onCpuTStates(int tstates) {
    if (tstates <= 0) return;
    machine_cycle_ += static_cast<u64>(tstates);
    audio_.tick(tstates);
    advanceVideoCycles(tstates);
}

int Emulator::stepInstruction() {
    if (!rom_loaded_) return 0;
    return cpu_.step();
}

void Emulator::runFrame() {
    if (!rom_loaded_) return;
    const u64 target=frame_counter_+1;
    while (frame_counter_<target) {
        if (cpu_.step()<=0) break;
    }
}

void Emulator::runFrames(u64 count) {
    for (u64 i=0;i<count && rom_loaded_;++i) runFrame();
}

} // namespace board_mrdo
