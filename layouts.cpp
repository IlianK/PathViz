#include "layouts.h"
#include "algorithms/algorithmregistry.h"

#include <QRandomGenerator>
#include <QtMath>

namespace {
constexpr int kMaxTries = 100;

void scatter(Grid &g, QRandomGenerator &rng, double density, Grid::Cell type)
{
    for (int i = 0; i < g.cellCount(); ++i)
        if (rng.generateDouble() < density)
            g.setType(i, type);
}

// Round blobs of mud with ragged edges, plus a few walls
void mudPatches(Grid &g, QRandomGenerator &rng)
{
    scatter(g, rng, 0.08, Grid::Cell::Wall);
    const int size = qMin(g.width(), g.height());
    const int patches = 4 + (g.width() * g.height()) / 300;
    for (int p = 0; p < patches; ++p) {
        const int cx = rng.bounded(g.width());
        const int cy = rng.bounded(g.height());
        const double r = size * (0.08 + 0.12 * rng.generateDouble());
        for (int y = qMax(0, int(cy - r)); y <= qMin(g.height() - 1, int(cy + r)); ++y)
            for (int x = qMax(0, int(cx - r)); x <= qMin(g.width() - 1, int(cx + r)); ++x) {
                const double d = qSqrt(qreal((x - cx) * (x - cx) + (y - cy) * (y - cy)));
                if (d < r * (0.75 + 0.35 * rng.generateDouble()))
                    g.setType(g.index(x, y), Grid::Cell::Mud);
            }
    }
}
}

QStringList Layouts::keys()
{
    return QStringList{"Empty", "Scattered", "Mud"} + AlgorithmRegistry::keys(GridAlgorithm::Kind::MazeGenerator);
}

QString Layouts::displayName(const QString &key)
{
    if (key == "Empty") return "Empty grid";
    if (key == "Scattered") return "Scattered walls";
    if (key == "Mud") return "Mud patches";
    if (key == "RecursiveBacktracker") return "Maze: Backtracker";
    if (key == "RecursiveDivision") return "Maze: Division";
    return "Maze: " + AlgorithmRegistry::displayName(key);
}

bool Layouts::isMaze(const QString &key)
{
    return AlgorithmRegistry::keys(GridAlgorithm::Kind::MazeGenerator).contains(key);
}

void Layouts::generate(Grid &grid, const QString &key, quint32 seed)
{
    const bool diagonal = grid.diagonal();
    QRandomGenerator rng(seed);

    if (isMaze(key)) {
        grid = Grid(grid.width(), grid.height());
        grid.setDiagonal(diagonal);
        auto algo = AlgorithmRegistry::create(key);
        static_cast<MazeGenerator *>(algo.get())->setSeed(rng.generate());
        algo->attach(&grid);
        while (!algo->step()) {}
        return;
    }

    for (int attempt = 0; attempt < kMaxTries; ++attempt) {
        grid = Grid(grid.width(), grid.height());
        grid.setDiagonal(diagonal);
        if (key == "Scattered")
            scatter(grid, rng, 0.3, Grid::Cell::Wall);
        else if (key == "Mud")
            mudPatches(grid, rng);
        // Checked without diagonals, so turning them off later can't cut the goal off
        Grid straight = grid;
        straight.setDiagonal(false);
        if (reachable(straight)) return;
    }
    grid.fill(Grid::Cell::Open);   // practically never: give up on walls
}

bool Layouts::reachable(const Grid &grid)
{
    QVector<quint8> seen(grid.cellCount(), 0);
    QVector<int> queue{grid.start()};
    seen[grid.start()] = 1;
    for (int head = 0; head < queue.size(); ++head) {
        int n[8];
        const int count = grid.neighbors(queue[head], n);
        for (int i = 0; i < count; ++i) {
            if (n[i] == grid.goal()) return true;
            if (!seen[n[i]]) {
                seen[n[i]] = 1;
                queue.append(n[i]);
            }
        }
    }
    return false;
}
