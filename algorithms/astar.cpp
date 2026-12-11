#include "astar.h"

QStringList AStar::pseudocode() const
{
    return QStringList{
        "aStar(start, goal):",
        "  g[every cell] = ∞; g[start] = 0",
        "  open = {start}   // by f = g + h",
        "  while open is not empty:",
        "    cell = open.popMin()",
        "    if cell is closed: continue",
        "    if cell == goal: return path(cell)",
        "    close cell",
        "    for each free neighbor n of cell:",
        "      g2 = g[cell] + cost(cell, n)",
        "      if g2 < g[n]:",
        "        g[n] = g2; parent[n] = cell",
        "        open.push(n)",
        "  return none   // unreachable",
    } + heuristicLines();
}
