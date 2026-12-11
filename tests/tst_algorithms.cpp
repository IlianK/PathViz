#include "algorithms/algorithmregistry.h"
#include "layouts.h"
#include "searchtimer.h"

#include <QRandomGenerator>
#include <QtTest>
#include <cmath>
#include <deque>
#include <limits>
#include <queue>

Q_DECLARE_METATYPE(Pathfinder::Heuristic)

namespace {
constexpr double kEps = 1e-9;

// Plain BFS as a reference: fewest moves from start to goal, -1 if unreachable
int referenceMoves(const Grid &g, int *reachable = nullptr)
{
    QVector<int> dist(g.cellCount(), -1);
    std::deque<int> queue{g.start()};
    dist[g.start()] = 0;
    int count = 1;
    while (!queue.empty()) {
        const int c = queue.front();
        queue.pop_front();
        int n[8];
        const int k = g.neighbors(c, n);
        for (int i = 0; i < k; ++i)
            if (dist[n[i]] < 0) {
                dist[n[i]] = dist[c] + 1;
                queue.push_back(n[i]);
                ++count;
            }
    }
    if (reachable) *reachable = count;
    return dist[g.goal()];
}

// Plain Dijkstra as a reference: cheapest cost from start to goal, -1 if unreachable
double referenceCost(const Grid &g)
{
    QVector<double> dist(g.cellCount(), std::numeric_limits<double>::infinity());
    using Item = std::pair<double, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> queue;
    dist[g.start()] = 0.0;
    queue.push({0.0, g.start()});
    while (!queue.empty()) {
        const auto [d, c] = queue.top();
        queue.pop();
        if (d > dist[c]) continue;
        int n[8];
        const int k = g.neighbors(c, n);
        for (int i = 0; i < k; ++i)
            if (d + g.cost(c, n[i]) < dist[n[i]]) {
                dist[n[i]] = d + g.cost(c, n[i]);
                queue.push({dist[n[i]], n[i]});
            }
    }
    return std::isinf(dist[g.goal()]) ? -1.0 : dist[g.goal()];
}

Grid layout(const QString &key, int w, int h, bool diagonal, quint32 seed)
{
    Grid g(w, h);
    g.setDiagonal(diagonal);
    Layouts::generate(g, key, seed);
    return g;
}

// Runs to the end and checks every step reports valid lines and cells
void runChecked(GridAlgorithm &algo, const Grid &g)
{
    const int lines = algo.pseudocode().size();
    const qint64 maxSteps = 200LL * g.cellCount() + 100;
    bool done = false;
    while (!done) {
        done = algo.step();
        QVERIFY2(algo.steps() <= maxSteps, "too many steps");
        QVERIFY(algo.currentLine() >= -1 && algo.currentLine() < lines);
        QVERIFY(algo.currentCell() >= -1 && algo.currentCell() < g.cellCount());
        for (int c : algo.touchedCells())
            QVERIFY(c >= 0 && c < g.cellCount());
        int total = 0;
        for (int m = 0; m < 4; ++m) total += algo.markCount(GridAlgorithm::Mark(m));
        QCOMPARE(total, g.cellCount());
    }
}

bool areNeighbors(const Grid &g, int a, int b)
{
    int n[8];
    const int k = g.neighbors(a, n);
    return std::find(n, n + k, b) != n + k;
}

int expandedOnEmpty(const char *key, QSize size)
{
    Grid g(size.width(), size.height());
    auto algo = AlgorithmRegistry::create(key);
    auto *finder = static_cast<Pathfinder *>(algo.get());
    finder->attach(&g);
    while (!finder->searchFinished()) finder->step();
    return finder->expandedCount();
}
}

class TestAlgorithms : public QObject
{
    Q_OBJECT

private slots:
    void registry();
    void gridMovesAndCosts();
    void pathfinders_data();
    void pathfinders();
    void unreachableAndAdjacent_data();
    void unreachableAndAdjacent();
    void guidedSearchesExploreLess();
    void mazesArePerfect_data();
    void mazesArePerfect();
    void layouts_data();
    void layouts();
    void searchTimer();
};

void TestAlgorithms::registry()
{
    QCOMPARE(AlgorithmRegistry::keys(GridAlgorithm::Kind::Pathfinder),
             QStringList({"BFS", "BidirectionalBFS", "DFS", "Dijkstra", "AStar", "GreedyBestFirst"}));
    QCOMPARE(AlgorithmRegistry::keys(GridAlgorithm::Kind::MazeGenerator),
             QStringList({"RecursiveBacktracker", "Prim", "Kruskal", "RecursiveDivision", "Wilson"}));
    QVERIFY(!AlgorithmRegistry::create("Nope"));
    QCOMPARE(AlgorithmRegistry::displayName("AStar"), QString("A* Search"));
    for (const QString &key : AlgorithmRegistry::keys(GridAlgorithm::Kind::Pathfinder))
        QVERIFY(dynamic_cast<Pathfinder *>(AlgorithmRegistry::create(key).get()));
}

void TestAlgorithms::gridMovesAndCosts()
{
    Grid g(5, 5);
    const int c = g.index(2, 2);
    int n[8];
    QCOMPARE(g.neighbors(c, n), 4);
    g.setDiagonal(true);
    QCOMPARE(g.neighbors(c, n), 8);
    QCOMPARE(g.cost(c, g.index(3, 2)), 1.0);
    QVERIFY(std::abs(g.cost(c, g.index(3, 3)) - std::sqrt(2.0)) < kEps);
    g.setType(g.index(3, 2), Grid::Cell::Mud);
    QCOMPARE(g.cost(c, g.index(3, 2)), Grid::kMudCost);
    QCOMPARE(g.cost(g.index(3, 2), c), 1.0);   // leaving mud is free

    // No squeezing diagonally past a wall corner
    g.setType(g.index(3, 2), Grid::Cell::Wall);
    QVERIFY(!areNeighbors(g, c, g.index(3, 3)));
    QVERIFY(!areNeighbors(g, c, g.index(3, 1)));
    QVERIFY(areNeighbors(g, c, g.index(1, 1)));

    // Start and goal can't be covered
    g.setType(g.start(), Grid::Cell::Wall);
    g.setType(g.goal(), Grid::Cell::Mud);
    QCOMPARE(g.type(g.start()), Grid::Cell::Open);
    QCOMPARE(g.type(g.goal()), Grid::Cell::Open);
}

void TestAlgorithms::pathfinders_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QString>("layoutKey");
    QTest::addColumn<bool>("diagonal");
    QTest::addColumn<Pathfinder::Heuristic>("heuristic");
    QTest::addColumn<quint32>("seed");

    const QVector<QPair<Pathfinder::Heuristic, QString>> heuristics = {
        {Pathfinder::Heuristic::Manhattan, "manhattan"},
        {Pathfinder::Heuristic::Euclidean, "euclidean"},
        {Pathfinder::Heuristic::Octile, "octile"}};
    for (const QString &key : AlgorithmRegistry::keys(GridAlgorithm::Kind::Pathfinder)) {
        const bool informed = AlgorithmRegistry::create(key)->kind() == GridAlgorithm::Kind::Pathfinder
            && static_cast<Pathfinder *>(AlgorithmRegistry::create(key).get())->usesHeuristic();
        for (const auto &h : heuristics) {
            if (!informed && h.first != Pathfinder::Heuristic::Manhattan) continue;
            for (const QString &lk : Layouts::keys())
                for (bool diagonal : {false, true})
                    for (quint32 seed = 1; seed <= (lk == "Empty" ? 1u : 6u); ++seed)
                        QTest::newRow(qPrintable(QString("%1 %2 %3 %4 #%5").arg(key, h.second, lk,
                                                 diagonal ? "diag" : "4dir").arg(seed)))
                            << key << lk << diagonal << h.first << seed;
        }
    }
}

void TestAlgorithms::pathfinders()
{
    QFETCH(QString, key);
    QFETCH(QString, layoutKey);
    QFETCH(bool, diagonal);
    QFETCH(Pathfinder::Heuristic, heuristic);
    QFETCH(quint32, seed);

    Grid g = layout(layoutKey, seed % 2 ? 51 : 25, seed % 2 ? 31 : 15, diagonal, seed);
    const Grid before = g;
    const int moves = referenceMoves(g);
    const double cheapest = referenceCost(g);
    QVERIFY(moves >= 0);   // every layout keeps the goal reachable

    auto algo = AlgorithmRegistry::create(key);
    auto *finder = static_cast<Pathfinder *>(algo.get());
    finder->setHeuristic(heuristic);
    finder->attach(&g);
    runChecked(*finder, g);
    QVERIFY(g == before);   // searching never changes the grid
    QVERIFY(finder->pathFound());
    QVERIFY(finder->expandedCount() <= g.cellCount());

    const QVector<int> &path = finder->path();
    QCOMPARE(path.first(), g.start());
    QCOMPARE(path.last(), g.goal());
    for (int i = 1; i < path.size(); ++i)
        QVERIFY2(areNeighbors(g, path[i - 1], path[i]), "every move is a legal move");
    for (int c : path)
        QCOMPARE(int(finder->marks()[c]), int(GridAlgorithm::Path));
    QCOMPARE(finder->markCount(GridAlgorithm::Path), path.size());

    // What each algorithm promises
    const double cost = finder->pathCost();
    QVERIFY(cost >= cheapest - kEps);
    QVERIFY(path.size() - 1 >= moves);
    if (key == "BFS" || key == "BidirectionalBFS")
        QCOMPARE(path.size() - 1, moves);
    const bool admissible = heuristic != Pathfinder::Heuristic::Manhattan || !diagonal;
    if (key == "Dijkstra" || (key == "AStar" && admissible))
        QVERIFY2(std::abs(cost - cheapest) < kEps,
                 qPrintable(QString("cost %1, cheapest %2").arg(cost).arg(cheapest)));
}

void TestAlgorithms::unreachableAndAdjacent_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<bool>("diagonal");
    for (const QString &key : AlgorithmRegistry::keys(GridAlgorithm::Kind::Pathfinder))
        for (bool diagonal : {false, true})
            QTest::newRow(qPrintable(key + (diagonal ? " diag" : " 4dir"))) << key << diagonal;
}

void TestAlgorithms::unreachableAndAdjacent()
{
    QFETCH(QString, key);
    QFETCH(bool, diagonal);

    // Goal boxed in by walls, including the diagonals
    Grid boxed(25, 15);
    boxed.setDiagonal(diagonal);
    const int gx = boxed.xOf(boxed.goal()), gy = boxed.yOf(boxed.goal());
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            boxed.setType(boxed.index(gx + dx, gy + dy), Grid::Cell::Wall);
    int reachable = 0;
    QCOMPARE(referenceMoves(boxed, &reachable), -1);
    auto algo = AlgorithmRegistry::create(key);
    auto *finder = static_cast<Pathfinder *>(algo.get());
    finder->attach(&boxed);
    runChecked(*finder, boxed);
    QVERIFY(!finder->pathFound());
    QCOMPARE(finder->pathCost(), -1.0);
    QVERIFY(finder->path().isEmpty());
    QVERIFY(finder->expandedCount() <= reachable + 1);

    // Goal right next to the start
    Grid next(25, 15);
    next.setDiagonal(diagonal);
    next.setGoal(next.start() + 1);
    finder->attach(&next);
    runChecked(*finder, next);
    QVERIFY(finder->pathFound());
    if (key != "DFS")   // DFS may wander off first
        QCOMPARE(finder->path(), QVector<int>({next.start(), next.goal()}));
}

void TestAlgorithms::guidedSearchesExploreLess()
{
    for (auto size : {QSize(25, 15), QSize(51, 31), QSize(101, 61)}) {
        const int dijkstra = expandedOnEmpty("Dijkstra", size);
        const int aStar = expandedOnEmpty("AStar", size);
        const int bfs = expandedOnEmpty("BFS", size);
        const int bidirectional = expandedOnEmpty("BidirectionalBFS", size);
        const int greedy = expandedOnEmpty("GreedyBestFirst", size);
        QVERIFY2(aStar * 3 < dijkstra, qPrintable(QString("A* %1 vs Dijkstra %2").arg(aStar).arg(dijkstra)));
        QVERIFY2(bidirectional < bfs, qPrintable(QString("bidirectional %1 vs BFS %2").arg(bidirectional).arg(bfs)));
        QVERIFY(greedy <= aStar);
    }
}

void TestAlgorithms::mazesArePerfect_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<int>("width");
    QTest::addColumn<int>("height");
    QTest::addColumn<quint32>("seed");
    for (const QString &key : AlgorithmRegistry::keys(GridAlgorithm::Kind::MazeGenerator))
        for (auto size : {QSize(5, 3), QSize(5, 7), QSize(25, 15), QSize(51, 31), QSize(101, 61), QSize(24, 16)})
            for (quint32 seed : {1u, 2u, 3u})
                QTest::newRow(qPrintable(QString("%1 %2x%3 #%4").arg(key).arg(size.width()).arg(size.height()).arg(seed)))
                    << key << size.width() << size.height() << seed;
}

void TestAlgorithms::mazesArePerfect()
{
    QFETCH(QString, key);
    QFETCH(int, width);
    QFETCH(int, height);
    QFETCH(quint32, seed);

    Grid g(width, height);
    g.setType(0, Grid::Cell::Mud);   // old mud must go
    auto algo = AlgorithmRegistry::create(key);
    auto *gen = static_cast<MazeGenerator *>(algo.get());
    gen->setSeed(seed);
    gen->attach(&g);
    runChecked(*gen, g);
    QCOMPARE(gen->markCount(GridAlgorithm::None), g.cellCount());   // no leftover marks
    QCOMPARE(g.count(Grid::Cell::Mud), 0);

    // Maze cells sit on odd coordinates inside the border
    const int cols = (width - 1) / 2;
    const int rows = (height - 1) / 2;
    const int cells = cols * rows;
    QCOMPARE(g.start(), g.index(1, 1));
    QCOMPARE(g.goal(), g.index(2 * cols - 1, 2 * rows - 1));
    int open = 0;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const bool wall = g.isWall(g.index(x, y));
            if (!wall) ++open;
            if (x % 2 == 1 && y % 2 == 1 && x < 2 * cols && y < 2 * rows)
                QVERIFY2(!wall, "every maze cell is open");
            if (x == 0 || y == 0 || x >= 2 * cols || y >= 2 * rows)
                QVERIFY2(wall, "the border stays closed");
            if (x % 2 == 0 && y % 2 == 0)
                QVERIFY2(wall, "corners between cells stay walls");
        }
    // A tree: all cells connected by exactly cells - 1 passages
    QCOMPARE(open, 2 * cells - 1);
    int reachable = 0;
    QVERIFY(referenceMoves(g, &reachable) >= 0);
    QCOMPARE(reachable, open);
}

void TestAlgorithms::layouts_data()
{
    QTest::addColumn<QString>("key");
    for (const QString &key : Layouts::keys())
        QTest::newRow(qPrintable(key)) << key;
}

void TestAlgorithms::layouts()
{
    QFETCH(QString, key);
    QVERIFY(!Layouts::displayName(key).isEmpty());
    QCOMPARE(Layouts::isMaze(key), AlgorithmRegistry::keys(GridAlgorithm::Kind::MazeGenerator).contains(key));
    for (bool diagonal : {false, true})
        for (quint32 seed = 1; seed <= 30; ++seed) {
            const Grid g = layout(key, 51, 31, diagonal, seed);
            QCOMPARE(g.width(), 51);
            QCOMPARE(g.height(), 31);
            QCOMPARE(g.diagonal(), diagonal);
            QVERIFY(Layouts::reachable(g));
            Grid straight = g;   // still reachable once diagonals are turned off
            straight.setDiagonal(false);
            QVERIFY(Layouts::reachable(straight));
            QVERIFY(g == layout(key, 51, 31, diagonal, seed));   // same seed, same grid
            if (key == "Empty") QCOMPARE(g.count(Grid::Cell::Open), g.cellCount());
            if (key == "Mud") QVERIFY(g.count(Grid::Cell::Mud) > g.cellCount() / 20);
            if (key == "Scattered") QVERIFY(g.count(Grid::Cell::Wall) > g.cellCount() / 5);
        }
    if (key != "Empty")
        QVERIFY(layout(key, 51, 31, false, 1) != layout(key, 51, 31, false, 2));
}

void TestAlgorithms::searchTimer()
{
    const Grid g = layout("RecursiveBacktracker", 101, 61, false, 1);
    for (const QString &key : AlgorithmRegistry::keys(GridAlgorithm::Kind::Pathfinder)) {
        const SearchTiming t = SearchTimer::measure(key, g, Pathfinder::Heuristic::Octile);
        QVERIFY(!t.timedOut);
        QVERIFY2(t.ms > 0.0 && t.ms < 100.0, qPrintable(QString::number(t.ms)));
    }
    QVERIFY(SearchTimer::measure("Prim", g).ms == 0.0);
    QVERIFY(SearchTimer::measure("BFS", g, Pathfinder::Heuristic::Manhattan, 1).timedOut);
    QCOMPARE(SearchTimer::format({0.183, false}), QString::fromUtf8("183 µs"));
    QCOMPARE(SearchTimer::format({12.44, false}), QString("12.4 ms"));
    QCOMPARE(SearchTimer::format({500.0, true}), QString("> 0.5 s"));
}

QTEST_APPLESS_MAIN(TestAlgorithms)
#include "tst_algorithms.moc"
