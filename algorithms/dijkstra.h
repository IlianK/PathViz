#pragma once
#include "bestfirstsearch.h"

// Dijkstra's algorithm: explores cells in order of their cost from the start,
// so it finds the cheapest path, but searches in every direction equally.
class Dijkstra : public BestFirstSearch
{
public:
    QStringList pseudocode() const override;

protected:
    Lines lines() const override { return {2, 4, 5, 6, 10, 11, 13}; }
    double priority(double cost, double) const override { return cost; }
};
