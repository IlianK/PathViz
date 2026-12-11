#include "algorithmregistry.h"
#include "astar.h"
#include "bfs.h"
#include "bidirectionalbfs.h"
#include "dfs.h"
#include "dijkstra.h"
#include "greedybestfirst.h"
#include "kruskal.h"
#include "prim.h"
#include "recursivebacktracker.h"
#include "recursivedivision.h"
#include "wilson.h"

#include <functional>
#include <vector>

namespace {
struct Entry {
    QString key;
    QString displayName;
    GridAlgorithm::Kind kind;
    std::function<std::unique_ptr<GridAlgorithm>()> create;
};

template <class T>
Entry entry(const char *key, const char *displayName)
{
    return {QString::fromLatin1(key), QString::fromUtf8(displayName), T().kind(),
            [] { return std::make_unique<T>(); }};
}

const std::vector<Entry> &registry()
{
    static const std::vector<Entry> list = {
        entry<BreadthFirstSearch>("BFS", "Breadth-First Search"),
        entry<BidirectionalBfs>("BidirectionalBFS", "Bidirectional BFS"),
        entry<DepthFirstSearch>("DFS", "Depth-First Search"),
        entry<Dijkstra>("Dijkstra", "Dijkstra"),
        entry<AStar>("AStar", "A* Search"),
        entry<GreedyBestFirst>("GreedyBestFirst", "Greedy Best-First"),
        entry<RecursiveBacktracker>("RecursiveBacktracker", "Recursive Backtracker"),
        entry<Prim>("Prim", "Prim"),
        entry<Kruskal>("Kruskal", "Kruskal"),
        entry<RecursiveDivision>("RecursiveDivision", "Recursive Division"),
        entry<Wilson>("Wilson", "Wilson"),
    };
    return list;
}
}

QStringList AlgorithmRegistry::keys(GridAlgorithm::Kind kind)
{
    QStringList result;
    for (const Entry &e : registry())
        if (e.kind == kind)
            result << e.key;
    return result;
}

std::unique_ptr<GridAlgorithm> AlgorithmRegistry::create(const QString &key)
{
    for (const Entry &e : registry())
        if (e.key == key)
            return e.create();
    return nullptr;
}

QString AlgorithmRegistry::displayName(const QString &key)
{
    for (const Entry &e : registry())
        if (e.key == key)
            return e.displayName;
    return key;
}
