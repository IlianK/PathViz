#pragma once
#include "gridalgorithm.h"

// Randomized Kruskal: starts with every cell as its own room and knocks down random
// walls, but only between rooms that aren't connected yet (tracked with union-find).
class Kruskal : public MazeGenerator
{
public:
    QStringList pseudocode() const override;

protected:
    void resetState() override;
    bool doStep() override;

private:
    struct Edge {
        int a, b, wall;
    };
    QVector<Edge> edges;
    int nextEdge = 0;
    int joins = 0;
    int joinsNeeded = 0;
    QVector<int> setOf;   // union-find parent per cell

    int find(int cell);
};
