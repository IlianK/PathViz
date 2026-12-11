#pragma once
#include "grid.h"

#include <QRandomGenerator>
#include <QStringList>
#include <QVector>

// A grid algorithm that runs one small step at a time, so it can be animated.
// It records per-cell marks and the cells its latest step worked on for drawing.
class GridAlgorithm
{
public:
    enum class Kind { Pathfinder, MazeGenerator };
    enum Mark : quint8 { None, Frontier, Visited, Path };

    virtual ~GridAlgorithm() = default;

    virtual Kind kind() const = 0;
    virtual QStringList pseudocode() const = 0;

    // Attaches the grid and resets the algorithm (maze generators change the grid)
    void attach(Grid *g);
    void reset();

    // Performs one step; returns true once the algorithm is finished
    bool step();
    bool isFinished() const { return finished; }
    qint64 steps() const { return stepCount; }

    int currentLine() const { return line; }            // pseudocode line of the latest step, -1 = none
    int currentCell() const { return current; }         // cell the latest step worked on, -1 = none
    const QVector<int> &touchedCells() const { return touched; }   // cells it looked at
    const QVector<quint8> &marks() const { return cellMarks; }
    int markCount(Mark m) const { return counts[m]; }

protected:
    Grid *grid = nullptr;
    int line = -1;
    int current = -1;
    QVector<int> touched;

    virtual void resetState() = 0;
    virtual bool doStep() = 0;   // returns true when finished
    void setMark(int cell, Mark m);

private:
    QVector<quint8> cellMarks;
    int counts[4] = {0, 0, 0, 0};
    bool finished = false;
    qint64 stepCount = 0;
};

// Searches a path from the grid's start to its goal. After the search it
// reveals the found path one cell per step, from start to goal.
class Pathfinder : public GridAlgorithm
{
public:
    // Estimates of the remaining distance, used by A* and Greedy Best-First
    enum class Heuristic { Manhattan, Euclidean, Octile };

    Kind kind() const override { return Kind::Pathfinder; }
    virtual bool usesHeuristic() const { return false; }
    void setHeuristic(Heuristic h) { heuristicKind = h; }
    Heuristic heuristic() const { return heuristicKind; }

    bool searchFinished() const { return phase != Phase::Searching; }
    bool pathFound() const { return found; }
    int expandedCount() const { return expanded; }   // cells taken from the frontier and explored
    const QVector<int> &path() const { return fullPath; }   // start..goal once found
    double pathCost() const;                         // sum of move costs, -1 = no path

protected:
    enum class Search { Running, Found, NoPath };
    QVector<int> parent;   // the path is read back from the goal along these

    virtual Search searchStep() = 0;
    virtual int foundLine() const = 0;   // line of "return path(...)"
    void resetState() override;
    void expand(int cell);               // counts and marks a cell as explored
    double estimate(int cell) const;     // heuristic distance from cell to the goal
    QStringList heuristicLines() const;  // pseudocode of the chosen heuristic

private:
    enum class Phase { Searching, Tracing, Done };
    Phase phase = Phase::Searching;
    Heuristic heuristicKind = Heuristic::Manhattan;
    bool found = false;
    int expanded = 0;
    QVector<int> fullPath;
    int revealed = 0;

    bool doStep() override;
};

// Carves a maze into the grid: maze cells sit on odd coordinates, and the cells
// between two of them are walls or passages. Start and goal go to opposite corners.
class MazeGenerator : public GridAlgorithm
{
public:
    Kind kind() const override { return Kind::MazeGenerator; }
    void setSeed(quint32 seed) { rng.seed(seed); }

protected:
    QRandomGenerator rng{QRandomGenerator::global()->generate()};

    void placeMarkersInCorners();
    bool isMazeCell(int x, int y) const;
    int mazeNeighbors(int cell, int out[4]) const;   // maze cells two steps away
    int between(int a, int b) const;                 // the cell between two maze cells
    QVector<int> mazeCells() const;
};
