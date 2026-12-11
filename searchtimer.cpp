#include "searchtimer.h"
#include "algorithms/algorithmregistry.h"

#include <QElapsedTimer>
#include <algorithm>
#include <vector>

namespace {
constexpr int kMaxRuns = 7;
constexpr qint64 kRepeatBudgetNs = 20'000'000;
}

SearchTiming SearchTimer::measure(const QString &key, const Grid &input,
                                  Pathfinder::Heuristic heuristic, qint64 limitNs)
{
    SearchTiming result;
    std::unique_ptr<GridAlgorithm> algo = AlgorithmRegistry::create(key);
    auto *finder = dynamic_cast<Pathfinder *>(algo.get());
    if (!finder) return result;
    finder->setHeuristic(heuristic);

    Grid grid = input;
    std::vector<qint64> runs;
    qint64 total = 0;
    QElapsedTimer clock;
    while (int(runs.size()) < kMaxRuns && (runs.empty() || total < kRepeatBudgetNs)) {
        clock.start();
        finder->attach(&grid);
        for (qint64 i = 1; !finder->searchFinished(); ++i) {
            finder->step();
            if ((i & 1023) == 0 && clock.nsecsElapsed() > limitNs) {
                result.timedOut = true;
                result.ms = limitNs / 1e6;
                return result;
            }
        }
        const qint64 ns = clock.nsecsElapsed();
        runs.push_back(ns);
        total += ns;
    }
    std::nth_element(runs.begin(), runs.begin() + runs.size() / 2, runs.end());
    result.ms = runs[runs.size() / 2] / 1e6;
    return result;
}

QString SearchTimer::format(const SearchTiming &t)
{
    if (t.timedOut)
        return QString("> %1 s").arg(t.ms / 1000.0, 0, 'f', 1);
    if (t.ms < 1.0)
        return QString::fromUtf8("%1 µs").arg(t.ms * 1000.0, 0, 'f', 0);
    if (t.ms < 1000.0)
        return QString("%1 ms").arg(t.ms, 0, 'f', t.ms < 100.0 ? 1 : 0);
    return QString("%1 s").arg(t.ms / 1000.0, 0, 'f', 2);
}
