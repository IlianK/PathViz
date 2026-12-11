#pragma once
#include "gridalgorithm.h"

#include <QString>
#include <QStringList>
#include <memory>

namespace AlgorithmRegistry {

// Keys of all algorithms of one kind, in sidebar order
QStringList keys(GridAlgorithm::Kind kind);

// Creates the algorithm for 'key', or nullptr if the key is unknown
std::unique_ptr<GridAlgorithm> create(const QString &key);

// Human-readable name, e.g. "A* Search" for "AStar"
QString displayName(const QString &key);

}
