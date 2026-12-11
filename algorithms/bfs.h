#pragma once
#include "gridalgorithm.h"

// Breadth-first search: explores in rings of equal distance, so it finds the path
// with the fewest moves. It ignores costs, so mud doesn't slow it down.
class BreadthFirstSearch : public Pathfinder
{
public:
    QStringList pseudocode() const override;

protected:
    void resetState() override;
    Search searchStep() override;
    int foundLine() const override { return 4; }

private:
    enum class Phase { Init, Pop, Neighbor };
    Phase phase = Phase::Init;
    QVector<int> queue;
    int head = 0;
    QVector<quint8> seen;
    int cell = -1;
    int neighbors[8];
    int neighborCount = 0;
    int next = 0;
};
