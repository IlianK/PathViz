#include "dijkstra.h"

QStringList Dijkstra::pseudocode() const
{
    return {
        "dijkstra(start, goal):",
        "  dist[every cell] = ∞; dist[start] = 0",
        "  queue = {start}   // by dist",
        "  while queue is not empty:",
        "    cell = queue.popMin()",
        "    if cell is done: continue",
        "    if cell == goal: return path(cell)",
        "    mark cell as done",
        "    for each free neighbor n of cell:",
        "      d = dist[cell] + cost(cell, n)",
        "      if d < dist[n]:",
        "        dist[n] = d; parent[n] = cell",
        "        queue.push(n)",
        "  return none   // unreachable",
    };
}
