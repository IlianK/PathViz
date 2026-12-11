#include "gridalgorithm.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

void GridAlgorithm::attach(Grid *g)
{
    grid = g;
    reset();
}

void GridAlgorithm::reset()
{
    cellMarks.fill(None, grid ? grid->cellCount() : 0);
    std::fill(std::begin(counts), std::end(counts), 0);
    counts[None] = cellMarks.size();
    line = -1;
    current = -1;
    touched.clear();
    finished = false;
    stepCount = 0;
    if (grid) resetState();
}

bool GridAlgorithm::step()
{
    if (finished || !grid) return true;
    touched.clear();
    ++stepCount;
    finished = doStep();
    return finished;
}

void GridAlgorithm::setMark(int cell, Mark m)
{
    --counts[cellMarks[cell]];
    cellMarks[cell] = m;
    ++counts[m];
}

void Pathfinder::resetState()
{
    parent.fill(-1, grid->cellCount());
    phase = Phase::Searching;
    found = false;
    expanded = 0;
    fullPath.clear();
    revealed = 0;
}

void Pathfinder::expand(int cell)
{
    setMark(cell, Visited);
    ++expanded;
    current = cell;
}

double Pathfinder::pathCost() const
{
    if (!found) return -1.0;
    double cost = 0.0;
    for (int i = 1; i < fullPath.size(); ++i)
        cost += grid->cost(fullPath[i - 1], fullPath[i]);
    return cost;
}

bool Pathfinder::doStep()
{
    if (phase == Phase::Searching) {
        const Search s = searchStep();
        if (s == Search::Running) return false;
        if (s == Search::NoPath) {
            phase = Phase::Done;
            return true;
        }
        found = true;
        for (int c = grid->goal(); c != -1; c = parent[c])
            fullPath.append(c);
        std::reverse(fullPath.begin(), fullPath.end());
        phase = Phase::Tracing;
        return false;
    }

    // Reveal the path, one cell per step
    line = foundLine();
    current = fullPath[revealed];
    setMark(current, Path);
    if (++revealed < fullPath.size()) return false;
    phase = Phase::Done;
    return true;
}

double Pathfinder::estimate(int cell) const
{
    const double dx = std::abs(grid->xOf(cell) - grid->xOf(grid->goal()));
    const double dy = std::abs(grid->yOf(cell) - grid->yOf(grid->goal()));
    switch (heuristicKind) {
    case Heuristic::Manhattan: return dx + dy;
    case Heuristic::Euclidean: return std::sqrt(dx * dx + dy * dy);
    case Heuristic::Octile:    return std::max(dx, dy) + (std::sqrt(2.0) - 1.0) * std::min(dx, dy);
    }
    return 0.0;
}

QStringList Pathfinder::heuristicLines() const
{
    QString name, formula;
    switch (heuristicKind) {
    case Heuristic::Manhattan: name = "Manhattan"; formula = "dx + dy"; break;
    case Heuristic::Euclidean: name = "Euclidean"; formula = QString::fromUtf8("√(dx² + dy²)"); break;
    case Heuristic::Octile:    name = "Octile"; formula = QString::fromUtf8("max(dx, dy) + 0.41·min(dx, dy)"); break;
    }
    return {"", "// " + name + " heuristic", "dx = |n.x - goal.x|; dy = |n.y - goal.y|", "h(n) = " + formula};
}

void MazeGenerator::placeMarkersInCorners()
{
    auto lastOdd = [](int n) { return qMax(1, (n - 2) % 2 == 1 ? n - 2 : n - 3); };
    grid->setMarkers(grid->index(1, 1), grid->index(lastOdd(grid->width()), lastOdd(grid->height())));
}

bool MazeGenerator::isMazeCell(int x, int y) const
{
    return x % 2 == 1 && y % 2 == 1 && x < grid->width() - 1 && y < grid->height() - 1;
}

int MazeGenerator::mazeNeighbors(int cell, int out[4]) const
{
    static const int dx[4] = {0, 2, 0, -2};
    static const int dy[4] = {-2, 0, 2, 0};
    const int x = grid->xOf(cell);
    const int y = grid->yOf(cell);
    int n = 0;
    for (int d = 0; d < 4; ++d)
        if (x + dx[d] > 0 && y + dy[d] > 0 && isMazeCell(x + dx[d], y + dy[d]))
            out[n++] = grid->index(x + dx[d], y + dy[d]);
    return n;
}

int MazeGenerator::between(int a, int b) const
{
    return grid->index((grid->xOf(a) + grid->xOf(b)) / 2, (grid->yOf(a) + grid->yOf(b)) / 2);
}

QVector<int> MazeGenerator::mazeCells() const
{
    QVector<int> result;
    for (int y = 1; y < grid->height() - 1; y += 2)
        for (int x = 1; x < grid->width() - 1; x += 2)
            result << grid->index(x, y);
    return result;
}
