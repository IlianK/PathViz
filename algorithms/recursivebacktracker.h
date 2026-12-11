#pragma once
#include "gridalgorithm.h"

// Depth-first maze: carves in random directions and backs up when stuck, giving long
// winding corridors with one path between any two cells (maze cells on odd coordinates).
class RecursiveBacktracker : public MazeGenerator
{
public:
    QStringList pseudocode() const override;

protected:
    void resetState() override;
    bool doStep() override;

private:
    QVector<int> stack;
    QVector<quint8> visited;

    void open(int cell);
};
