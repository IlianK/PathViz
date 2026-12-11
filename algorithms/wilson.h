#pragma once
#include "gridalgorithm.h"

// Wilson's algorithm: random walks that erase their own loops, added to the maze
// once they hit it. Slow to start, but every possible maze is equally likely.
class Wilson : public MazeGenerator
{
public:
    QStringList pseudocode() const override;

protected:
    void resetState() override;
    bool doStep() override;

private:
    QVector<quint8> inMaze;
    QVector<int> walk;
    QVector<int> walkIndex;   // position of a cell on the walk, -1 = not on it
    QVector<int> pending;     // maze cells in random order, to start walks from
    int nextPending = 0;
    int carving = -1;         // next walk cell to carve, -1 = still walking
    int cellsLeft = 0;

    void startWalk();
};
