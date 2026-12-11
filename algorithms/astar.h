#pragma once
#include "bestfirstsearch.h"

// A*: like Dijkstra, but adds an estimate of the remaining distance, so it heads
// towards the goal. Finds the cheapest path as long as the estimate never overshoots.
class AStar : public BestFirstSearch
{
public:
    QStringList pseudocode() const override;
    bool usesHeuristic() const override { return true; }

protected:
    Lines lines() const override { return {2, 4, 5, 6, 10, 11, 13}; }
    double priority(double cost, double h) const override { return cost + h; }
};
