#pragma once
#include "gridalgorithm.h"

// Randomized Prim: grows the maze from the start by opening a random cell on its
// edge each step. Makes many short dead ends that branch off everywhere.
class Prim : public MazeGenerator
{
public:
    QStringList pseudocode() const override;

protected:
    void resetState() override;
    bool doStep() override;

private:
    QVector<quint8> inMaze;
    QVector<quint8> inFrontier;
    QVector<int> frontier;

    void addFrontierAround(int cell);
};
