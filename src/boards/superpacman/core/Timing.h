// Created by Jacob Hodgkins
#pragma once
namespace board_superpacman {
struct SuperPacTiming {
    static double frameRateHz() { return 6144000.0 / (384.0 * 264.0); }
};
}
