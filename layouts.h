#pragma once
#include "grid.h"

#include <QString>
#include <QStringList>

// Ready-made grids to search: empty, scattered walls, mud patches, or a maze
// built by one of the maze generators.
namespace Layouts {

QStringList keys();                 // "Empty", "Scattered", "Mud", then the maze generator keys
QString displayName(const QString &key);
bool isMaze(const QString &key);    // built by a maze generator, which can be animated

// Replaces the grid with a new layout of the same size and movement rules.
// Scattered walls and mud are rerolled until the goal is reachable.
void generate(Grid &grid, const QString &key, quint32 seed);

bool reachable(const Grid &grid);   // is there any path from start to goal

}
