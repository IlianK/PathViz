#include "greedybestfirst.h"

QStringList GreedyBestFirst::pseudocode() const
{
    return QStringList{
        "greedyBestFirst(start, goal):",
        "  seen = {start}",
        "  open = {start}   // by h only",
        "  while open is not empty:",
        "    cell = open.popMin()",
        "    if cell == goal: return path(cell)",
        "    for each free neighbor n of cell:",
        "      if n not in seen:",
        "        seen.add(n); parent[n] = cell",
        "        open.push(n)",
        "  return none   // unreachable",
    } + heuristicLines();
}
