#include "grid.h"

#include <QtGlobal>
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
constexpr double kSqrt2 = 1.4142135623730951;
}

Grid::Grid(int width, int height)
    : w(qMax(1, width))
    , h(qMax(1, height))
    , cells(w * h, quint8(Cell::Open))
{
    // Default markers: left and right of the centre, on odd coordinates so mazes keep them
    const int y = qMin(h - 1, (h / 2) | 1);
    startCell = index(qMin(w - 1, (w / 4) | 1), y);
    goalCell = index(qMin(w - 1, (3 * w / 4) | 1), y);
    if (goalCell == startCell)
        goalCell = cellCount() - 1;
}

void Grid::setType(int cell, Cell t)
{
    if (cell == startCell || cell == goalCell) return;
    cells[cell] = quint8(t);
}

void Grid::fill(Cell t)
{
    cells.fill(quint8(t));
    cells[startCell] = quint8(Cell::Open);
    cells[goalCell] = quint8(Cell::Open);
}

int Grid::count(Cell t) const
{
    return int(std::count(cells.cbegin(), cells.cend(), quint8(t)));
}

void Grid::setStart(int cell)
{
    if (cell == goalCell) return;
    startCell = cell;
    cells[cell] = quint8(Cell::Open);
}

void Grid::setGoal(int cell)
{
    if (cell == startCell) return;
    goalCell = cell;
    cells[cell] = quint8(Cell::Open);
}

void Grid::setMarkers(int start, int goal)
{
    if (start == goal) return;
    startCell = start;
    goalCell = goal;
    cells[start] = quint8(Cell::Open);
    cells[goal] = quint8(Cell::Open);
}

int Grid::neighbors(int cell, int out[8]) const
{
    const int x = xOf(cell);
    const int y = yOf(cell);
    auto open = [&](int dx, int dy) {
        return contains(x + dx, y + dy) && !isWall(index(x + dx, y + dy));
    };
    int n = 0;
    if (open(0, -1)) out[n++] = cell - w;
    if (open(1, 0)) out[n++] = cell + 1;
    if (open(0, 1)) out[n++] = cell + w;
    if (open(-1, 0)) out[n++] = cell - 1;
    if (!diagonalMoves) return n;

    static const int dx[4] = {1, 1, -1, -1};
    static const int dy[4] = {-1, 1, 1, -1};
    for (int d = 0; d < 4; ++d)
        if (open(dx[d], dy[d]) && open(dx[d], 0) && open(0, dy[d]))
            out[n++] = index(x + dx[d], y + dy[d]);
    return n;
}

double Grid::cost(int from, int to) const
{
    const bool straight = xOf(from) == xOf(to) || yOf(from) == yOf(to);
    const double move = straight ? 1.0 : kSqrt2;
    return isMud(to) ? move * kMudCost : move;
}

int Grid::distance(int a, int b) const
{
    return std::abs(xOf(a) - xOf(b)) + std::abs(yOf(a) - yOf(b));
}

bool Grid::operator==(const Grid &o) const
{
    return w == o.w && h == o.h && cells == o.cells && diagonalMoves == o.diagonalMoves
        && startCell == o.startCell && goalCell == o.goalCell;
}
