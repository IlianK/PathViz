#pragma once
#include "gridalgorithm.h"

// Recursive Division: starts with an open room and splits it with a wall that has
// one gap, then splits both halves the same way. Makes long straight walls.
class RecursiveDivision : public MazeGenerator
{
public:
    QStringList pseudocode() const override;

protected:
    void resetState() override;
    bool doStep() override;

private:
    struct Chamber {
        int x0, y0, x1, y1;   // open area, inclusive; corners on maze cells
    };
    QVector<Chamber> chambers;
    QVector<int> wallCells;   // the wall being built, one cell per step
    int nextWallCell = 0;
};
