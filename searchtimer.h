#pragma once
#include "grid.h"
#include "algorithms/gridalgorithm.h"

#include <QString>

// Real time a pathfinder needs to search a grid, without animation or drawing
struct SearchTiming {
    double ms = 0.0;
    bool timedOut = false;
};

namespace SearchTimer {

constexpr qint64 kLimitNs = 500'000'000;   // give up after 0.5 s

// Median of several runs; fast enough for any grid size the app offers
SearchTiming measure(const QString &key, const Grid &grid,
                     Pathfinder::Heuristic heuristic = Pathfinder::Heuristic::Manhattan,
                     qint64 limitNs = kLimitNs);

// "183 µs", "12.4 ms", "> 0.5 s"
QString format(const SearchTiming &t);

}
