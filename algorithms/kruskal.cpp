#include "kruskal.h"

#include <algorithm>

QStringList Kruskal::pseudocode() const
{
    return {
        "kruskal(grid):",
        "  fill with walls; open every cell   // own sets",
        "  walls = all walls between cells, shuffled",
        "  for each wall in walls:",
        "    a, b = the cells on both sides of it",
        "    if find(a) != find(b):   // not connected yet",
        "      open the wall; union(a, b)",
    };
}

void Kruskal::resetState()
{
    placeMarkersInCorners();
    grid->fill(Grid::Cell::Wall);
    setOf.resize(grid->cellCount());
    const QVector<int> cells = mazeCells();
    for (int c : cells) {
        grid->setWall(c, false);
        setOf[c] = c;
    }

    // Each cell links to the one to its right and the one below
    edges.clear();
    for (int c : cells) {
        int n[4];
        const int count = mazeNeighbors(c, n);
        for (int i = 0; i < count; ++i)
            if (n[i] > c) edges.append({c, n[i], between(c, n[i])});
    }
    for (int i = edges.size() - 1; i > 0; --i)
        std::swap(edges[i], edges[rng.bounded(i + 1)]);
    nextEdge = 0;
    joins = 0;
    joinsNeeded = qMax(0, int(cells.size()) - 1);
    line = 2;
}

int Kruskal::find(int cell)
{
    while (setOf[cell] != cell) {
        setOf[cell] = setOf[setOf[cell]];   // path halving keeps the trees flat
        cell = setOf[cell];
    }
    return cell;
}

bool Kruskal::doStep()
{
    if (joins == joinsNeeded || nextEdge == edges.size()) {
        current = -1;
        return true;
    }
    const Edge e = edges[nextEdge++];
    current = e.wall;
    touched << e.a << e.b;
    const int ra = find(e.a);
    const int rb = find(e.b);
    if (ra == rb) {
        line = 5;
    } else {
        setOf[ra] = rb;
        grid->setWall(e.wall, false);
        ++joins;
        line = 6;
    }
    return joins == joinsNeeded;
}
