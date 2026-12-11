#include "dfs.h"

QStringList DepthFirstSearch::pseudocode() const
{
    return {
        "dfs(start, goal):",
        "  stack = [start]",
        "  while stack is not empty:",
        "    cell = stack.pop()",
        "    if cell is visited: continue",
        "    mark cell as visited",
        "    if cell == goal: return path(cell)",
        "    for each free neighbor n of cell:",
        "      if n is not visited:",
        "        parent[n] = cell; stack.push(n)",
        "  return none   // unreachable",
    };
}

void DepthFirstSearch::resetState()
{
    Pathfinder::resetState();
    phase = Phase::Init;
    stack.clear();
    visited.fill(0, grid->cellCount());
    cell = -1;
    neighborCount = 0;
    next = 0;
}

// The latest push of a cell is popped first, so parent[] always holds the right link
Pathfinder::Search DepthFirstSearch::searchStep()
{
    switch (phase) {
    case Phase::Init:
        stack.append(grid->start());
        setMark(grid->start(), Frontier);
        current = grid->start();
        line = 1;
        phase = Phase::Pop;
        return Search::Running;

    case Phase::Pop:
        if (stack.isEmpty()) {
            current = -1;
            line = 10;
            return Search::NoPath;
        }
        cell = stack.takeLast();
        current = cell;
        if (visited[cell]) {
            line = 4;
            return Search::Running;
        }
        visited[cell] = 1;
        expand(cell);
        if (cell == grid->goal()) {
            line = 6;
            return Search::Found;
        }
        line = 5;
        neighborCount = grid->neighbors(cell, neighbors);
        next = neighborCount;   // pushed in reverse, so "up" is explored first
        if (neighborCount > 0) phase = Phase::Neighbor;
        return Search::Running;

    case Phase::Neighbor: {
        const int n = neighbors[--next];
        current = cell;
        touched.append(n);
        if (visited[n]) {
            line = 8;
        } else {
            parent[n] = cell;
            stack.append(n);
            setMark(n, Frontier);
            line = 9;
        }
        if (next == 0) phase = Phase::Pop;
        return Search::Running;
    }
    }
    return Search::Running;
}
