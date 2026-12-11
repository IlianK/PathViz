#pragma once
#include "gridalgorithm.h"

// Depth-first search: follows one direction as far as it can before backing up.
// It finds a path if there is one, but often a long, winding one.
class DepthFirstSearch : public Pathfinder
{
public:
    QStringList pseudocode() const override;

protected:
    void resetState() override;
    Search searchStep() override;
    int foundLine() const override { return 6; }

private:
    enum class Phase { Init, Pop, Neighbor };
    Phase phase = Phase::Init;
    QVector<int> stack;
    QVector<quint8> visited;
    int cell = -1;
    int neighbors[8];
    int neighborCount = 0;
    int next = 0;
};
