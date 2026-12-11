#pragma once
#include "bestfirstsearch.h"

// Greedy Best-First Search: always heads for the cell that looks closest to the goal
// and ignores the cost so far. Usually very fast, but the path can be far from cheapest.
class GreedyBestFirst : public BestFirstSearch
{
public:
    QStringList pseudocode() const override;
    bool usesHeuristic() const override { return true; }

protected:
    Lines lines() const override { return {2, 4, -1, 5, 7, 8, 10}; }
    double priority(double, double h) const override { return h; }
    bool greedy() const override { return true; }
};
