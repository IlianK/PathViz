#include "bidirectionalbfs.h"

QStringList BidirectionalBfs::pseudocode() const
{
    return {
        "bidirectionalBfs(start, goal):",
        "  A = [start]; B = [goal]   // from both ends",
        "  while A and B are not empty:",
        "    for each cell in A's next layer:",
        "      for each free neighbor n of cell:",
        "        if B saw n: meet = best(meet, n)",
        "        else if n is new to A:",
        "          A.push(n); parent[n] = cell",
        "    if meet: return path through meet",
        "    swap A and B   // grow from the other end",
        "  return none   // unreachable",
    };
}

void BidirectionalBfs::resetState()
{
    Pathfinder::resetState();
    phase = Phase::Init;
    side = 0;
    for (int s = 0; s < 2; ++s) {
        queue[s].clear();
        head[s] = 0;
        layerEnd[s] = 0;
        dist[s].fill(-1, grid->cellCount());
    }
    parentToGoal.fill(-1, grid->cellCount());
    best = -1;
    meetA = meetB = -1;
    cell = -1;
    neighborCount = 0;
    next = 0;
}

Pathfinder::Search BidirectionalBfs::searchStep()
{
    switch (phase) {
    case Phase::Init: {
        const int ends[2] = {grid->start(), grid->goal()};
        for (int s = 0; s < 2; ++s) {
            queue[s].append(ends[s]);
            dist[s][ends[s]] = 0;
            setMark(ends[s], Frontier);
        }
        layerEnd[0] = 1;
        current = grid->start();
        line = 1;
        phase = Phase::Pop;
        return Search::Running;
    }

    case Phase::Pop:
        if (head[side] == layerEnd[side]) {
            // Layer done: stop at a meeting, otherwise continue from the other end
            if (best >= 0) {
                joinPaths();
                current = -1;
                line = 8;
                return Search::Found;
            }
            side = 1 - side;
            layerEnd[side] = queue[side].size();
            current = -1;
            if (head[side] == layerEnd[side]) {
                line = 10;
                return Search::NoPath;
            }
            line = 9;
            return Search::Running;
        }
        cell = queue[side][head[side]++];
        expand(cell);
        line = 3;
        neighborCount = grid->neighbors(cell, neighbors);
        next = 0;
        if (neighborCount > 0) phase = Phase::Neighbor;
        return Search::Running;

    case Phase::Neighbor: {
        const int n = neighbors[next++];
        const int other = 1 - side;
        current = cell;
        touched.append(n);
        if (dist[other][n] >= 0) {
            const int moves = dist[side][cell] + 1 + dist[other][n];
            if (best < 0 || moves < best) {
                best = moves;
                meetA = side == 0 ? cell : n;
                meetB = side == 0 ? n : cell;
            }
            line = 5;
        } else if (dist[side][n] < 0) {
            dist[side][n] = dist[side][cell] + 1;
            (side == 0 ? parent : parentToGoal)[n] = cell;
            queue[side].append(n);
            setMark(n, Frontier);
            line = 7;
        } else {
            line = 6;
        }
        if (next == neighborCount) phase = Phase::Pop;
        return Search::Running;
    }
    }
    return Search::Running;
}

// Turn the goal-side links around, so the whole path can be read back from the goal
void BidirectionalBfs::joinPaths()
{
    parent[meetB] = meetA;
    for (int c = meetB; c != grid->goal(); ) {
        const int towardGoal = parentToGoal[c];
        parent[towardGoal] = c;
        c = towardGoal;
    }
}
