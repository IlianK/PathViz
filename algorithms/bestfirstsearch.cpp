#include "bestfirstsearch.h"

#include <limits>
#include <tuple>

namespace {
constexpr double kInfinity = std::numeric_limits<double>::infinity();
}

// Lower f first; on a tie the cell closer to the goal, then the older entry
bool BestFirstSearch::Later::operator()(const Entry &a, const Entry &b) const
{
    return std::tie(a.f, a.h, a.order) > std::tie(b.f, b.h, b.order);
}

void BestFirstSearch::resetState()
{
    Pathfinder::resetState();
    phase = Phase::Init;
    open = {};
    g.fill(kInfinity, grid->cellCount());
    closed.fill(0, grid->cellCount());
    order = 0;
    cell = -1;
    neighborCount = 0;
    next = 0;
}

void BestFirstSearch::push(int c)
{
    const double h = usesHeuristic() ? estimate(c) : 0.0;
    open.push({priority(g[c], h), h, order++, c});
    setMark(c, Frontier);
}

Pathfinder::Search BestFirstSearch::searchStep()
{
    const Lines l = lines();
    switch (phase) {
    case Phase::Init:
        g[grid->start()] = 0.0;
        push(grid->start());
        current = grid->start();
        line = l.init;
        phase = Phase::Pop;
        return Search::Running;

    case Phase::Pop:
        if (open.empty()) {
            current = -1;
            line = l.none;
            return Search::NoPath;
        }
        cell = open.top().cell;
        open.pop();
        if (closed[cell]) {
            current = cell;   // an outdated entry: the cell was reached cheaper before
            line = l.skip;
            return Search::Running;
        }
        closed[cell] = 1;
        expand(cell);
        if (cell == grid->goal()) {
            line = l.found;
            return Search::Found;
        }
        line = l.pop;
        neighborCount = grid->neighbors(cell, neighbors);
        next = 0;
        if (neighborCount > 0) phase = Phase::Neighbor;
        return Search::Running;

    case Phase::Neighbor: {
        const int n = neighbors[next++];
        current = cell;
        touched.append(n);
        const double candidate = g[cell] + grid->cost(cell, n);
        const bool better = greedy() ? g[n] == kInfinity : candidate < g[n];
        if (closed[n] || !better) {
            line = l.reject;
        } else {
            g[n] = candidate;
            parent[n] = cell;
            push(n);
            line = l.accept;
        }
        if (next == neighborCount) phase = Phase::Pop;
        return Search::Running;
    }
    }
    return Search::Running;
}
