#pragma once
#include <QVector>

// Rectangular grid of open cells, walls and mud, with a start and a goal cell.
// Cells are addressed by index = y * width + x.
class Grid
{
public:
    enum class Cell : quint8 { Open, Wall, Mud };
    static constexpr double kMudCost = 5.0;   // entering mud costs this many normal moves

    Grid() = default;
    Grid(int width, int height);

    int width() const { return w; }
    int height() const { return h; }
    int cellCount() const { return w * h; }

    int index(int x, int y) const { return y * w + x; }
    int xOf(int cell) const { return cell % w; }
    int yOf(int cell) const { return cell / w; }
    bool contains(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }

    Cell type(int cell) const { return Cell(cells[cell]); }
    bool isWall(int cell) const { return type(cell) == Cell::Wall; }
    bool isMud(int cell) const { return type(cell) == Cell::Mud; }
    void setType(int cell, Cell t);        // start and goal always stay open
    void setWall(int cell, bool wall) { setType(cell, wall ? Cell::Wall : Cell::Open); }
    void fill(Cell t);
    int count(Cell t) const;

    int start() const { return startCell; }
    int goal() const { return goalCell; }
    void setStart(int cell);   // opens the cell; ignored on the goal
    void setGoal(int cell);    // opens the cell; ignored on the start
    void setMarkers(int start, int goal);   // moves both at once; they must differ

    // Diagonal moves are allowed only where they don't squeeze between two walls
    bool diagonal() const { return diagonalMoves; }
    void setDiagonal(bool on) { diagonalMoves = on; }

    // Cells reachable in one move: up, right, down, left, then the diagonals
    int neighbors(int cell, int out[8]) const;

    // Cost of a move between neighbours: 1 straight, √2 diagonally, times kMudCost into mud
    double cost(int from, int to) const;

    // Manhattan distance between two cells
    int distance(int a, int b) const;

    bool operator==(const Grid &o) const;
    bool operator!=(const Grid &o) const { return !(*this == o); }

private:
    int w = 0;
    int h = 0;
    QVector<quint8> cells;
    int startCell = 0;
    int goalCell = 0;
    bool diagonalMoves = false;
};
