#include "gridview.h"
#include "algorithms/algorithmregistry.h"
#include "layouts.h"
#include "searchtimer.h"

#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QRandomGenerator>
#include <QTimer>
#include <cmath>
#include <cstdlib>

using namespace Palette;

namespace {
constexpr int kFrameMs = 16;                            // ~60 FPS
constexpr qint64 kMaxStepTimePerFrameNs = 12'000'000;   // keep the UI responsive
constexpr int kMargin = 8;

QColor mix(const QColor &a, const QColor &b, double t)
{
    return QColor::fromRgbF(a.redF() * (1 - t) + b.redF() * t, a.greenF() * (1 - t) + b.greenF() * t,
                            a.blueF() * (1 - t) + b.blueF() * t);
}
}

QString formatCost(double cost)
{
    const double rounded = std::round(cost);
    if (std::abs(cost - rounded) < 1e-6)
        return QLocale().toString(qint64(rounded));
    return QLocale().toString(cost, 'f', 1);
}

GridView::GridView(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(200, 150);
    setMouseTracking(true);   // cursor feedback over the start and goal

    timer = new QTimer(this);
    timer->setTimerType(Qt::PreciseTimer);
    timer->setInterval(kFrameMs);
    connect(timer, &QTimer::timeout, this, &GridView::onTick);

    // Re-measure once editing pauses, not on every painted cell
    measureDelay = new QTimer(this);
    measureDelay->setSingleShot(true);
    measureDelay->setInterval(150);
    connect(measureDelay, &QTimer::timeout, this, &GridView::measureSearchTime);

    Layouts::generate(grid, layout, QRandomGenerator::global()->generate());
    attach(finderKey);
    measureDelay->start();
}

GridView::~GridView() = default;

void GridView::attach(const QString &key)
{
    std::unique_ptr<GridAlgorithm> next = AlgorithmRegistry::create(key);
    if (!next) return;
    if (auto *finder = dynamic_cast<Pathfinder *>(next.get()))
        finder->setHeuristic(heuristic);
    algo = std::move(next);
    algoKey = key;
    algo->attach(&grid);
    emit algorithmChanged(key);
    emit codeLineChanged(-1);
    emitStats();
    update();
}

bool GridView::isGenerating() const
{
    return algo && algo->kind() == GridAlgorithm::Kind::MazeGenerator && !algo->isFinished();
}

bool GridView::pathfinderUsesHeuristic() const
{
    const auto finder = AlgorithmRegistry::create(finderKey);
    return static_cast<const Pathfinder *>(finder.get())->usesHeuristic();
}

QStringList GridView::pseudocode() const
{
    return algo ? algo->pseudocode() : QStringList();
}

// --- The grid ------------------------------------------------------------

void GridView::setGridSize(int width, int height)
{
    const bool diagonal = grid.diagonal();
    grid = Grid(width, height);
    grid.setDiagonal(diagonal);
    generateLayout(layout, false);
}

void GridView::generateLayout(const QString &key, bool animate)
{
    setRunning(false);
    layout = key;
    if (animate && Layouts::isMaze(key)) {
        measureDelay->stop();
        attach(key);
        emit searchTimeChanged(QString::fromUtf8("–"));   // measured once the maze is done
        setRunning(true);
        return;
    }
    Layouts::generate(grid, key, QRandomGenerator::global()->generate());
    attach(finderKey);
    scheduleMeasure();
}

void GridView::clearWalls()
{
    setRunning(false);
    grid.fill(Grid::Cell::Open);
    attach(finderKey);   // also stops a maze being carved
    scheduleMeasure();
}

void GridView::setDiagonal(bool on)
{
    if (isGenerating())
        while (!algo->step()) {}   // finish the maze first; a half-carved one can't be searched
    grid.setDiagonal(on);
    gridEdited();
}

// --- The search ----------------------------------------------------------

void GridView::choosePathfinder(const QString &key)
{
    finderKey = key;
    if (isGenerating()) return;   // used once the maze is done
    setRunning(false);
    attach(key);
    scheduleMeasure();
}

void GridView::setHeuristic(Pathfinder::Heuristic h)
{
    heuristic = h;
    if (isGenerating()) return;
    setRunning(false);
    attach(finderKey);   // also refreshes the pseudocode
    scheduleMeasure();
}

void GridView::play()
{
    if (!algo) return;
    if (algo->isFinished()) {
        algo->reset();   // run the same search again
        emitStats();
    }
    setRunning(true);
}

void GridView::pause()
{
    setRunning(false);
}

void GridView::stepOnce()
{
    setRunning(false);
    if (!algo || algo->isFinished()) return;
    afterSteps(algo->step());
}

void GridView::restart()
{
    setRunning(false);
    if (isGenerating()) {
        attach(algoKey);   // carve a new maze from scratch
        return;
    }
    algo->reset();
    emit codeLineChanged(-1);
    emitStats();
    update();
}

void GridView::setStepsPerSecond(double sps)
{
    stepsPerSecond = qMax(1.0, sps);
}

void GridView::setRightInset(int px)
{
    rightInset = qMax(0, px);
    update();
}

void GridView::setLaneMode()
{
    laneMode = true;
    setMouseTracking(false);
}

void GridView::setGrid(const Grid &g)
{
    setRunning(false);
    grid = g;
    attach(finderKey);
    scheduleMeasure();
}

bool GridView::advance(int steps)
{
    if (!algo || !running) return true;
    bool done = false;
    for (int s = 0; s < steps && !done; ++s)
        done = algo->step();
    afterSteps(done);
    return done;
}

void GridView::setRunning(bool on)
{
    if (on == running) return;
    running = on;
    if (on && !laneMode) {   // lanes are stepped by the race clock
        stepBudget = 0.0;
        frameClock.start();
        timer->start();
    } else {
        timer->stop();
    }
    emit runningChanged(on);
}

void GridView::onTick()
{
    if (!algo) return;
    const double dtMs = qMin<double>(frameClock.restart(), 100.0);
    stepBudget += stepsPerSecond * dtMs / 1000.0;
    if (stepBudget < 1.0) return;

    QElapsedTimer work;
    work.start();
    bool done = false;
    for (qint64 s = 1; stepBudget >= 1.0; ++s) {
        stepBudget -= 1.0;
        done = algo->step();
        if (done) break;
        if ((s & 63) == 0 && work.nsecsElapsed() > kMaxStepTimePerFrameNs) {
            stepBudget = 0.0;   // can't keep up: drop the backlog
            break;
        }
    }
    afterSteps(done);
}

void GridView::afterSteps(bool done)
{
    emit codeLineChanged(algo->currentLine());
    emitStats();
    update();
    if (!done) return;

    setRunning(false);
    if (algo->kind() == GridAlgorithm::Kind::MazeGenerator) {
        attach(finderKey);
        measureSearchTime();
        emit finished(QString("Maze ready. Press Play to search it with %1")
                          .arg(AlgorithmRegistry::displayName(finderKey)));
        return;
    }
    emit finished(summary());
}

QString GridView::summary() const
{
    const auto *finder = static_cast<const Pathfinder *>(algo.get());
    const QLocale loc;
    const QString name = AlgorithmRegistry::displayName(algoKey);
    if (!finder->pathFound())
        return QString("%1 explored all %2 reachable cells: the goal can't be reached")
            .arg(name, loc.toString(finder->expandedCount()));

    const int moves = finder->path().size() - 1;
    const double cost = finder->pathCost();
    const QString costText = std::abs(cost - moves) > 1e-6 ? QString(" (cost %1)").arg(formatCost(cost)) : QString();
    return QString("%1 found a path of %2 moves%3 after exploring %4 cells")
        .arg(name, loc.toString(moves), costText, loc.toString(finder->expandedCount()));
}

void GridView::emitStats()
{
    if (!algo || algo->kind() != GridAlgorithm::Kind::Pathfinder) {
        emit statsChanged(-1, -1, -1, -1.0);
        return;
    }
    const auto *finder = static_cast<const Pathfinder *>(algo.get());
    const bool found = finder->pathFound();
    emit statsChanged(finder->expandedCount(), finder->markCount(GridAlgorithm::Frontier),
                      found ? finder->path().size() - 1 : -1, found ? finder->pathCost() : -1.0);
}

void GridView::gridEdited()
{
    setRunning(false);
    if (algo && algoKey == finderKey) {
        algo->reset();   // same search, new grid: no need to rebuild it
        emit codeLineChanged(-1);
        emitStats();
        update();
    } else {
        attach(finderKey);
    }
    scheduleMeasure();
}

void GridView::scheduleMeasure()
{
    timingReady = false;
    if (!measureDelay->isActive())
        emit searchTimeChanged(QString::fromUtf8("…"));
    measureDelay->start();
}

void GridView::measureSearchTime()
{
    if (isGenerating()) return;
    timing = SearchTimer::measure(finderKey, grid, heuristic);
    timingReady = true;
    emit searchTimeChanged(SearchTimer::format(timing));
}

// --- Geometry ------------------------------------------------------------

int GridView::cellSize() const
{
    const int w = width() - rightInset - 2 * kMargin;
    const int h = height() - 2 * kMargin;
    return qMax(2, qMin(w / grid.width(), h / grid.height()));
}

QPoint GridView::origin() const
{
    const int cs = cellSize();
    const int usableW = width() - rightInset;
    return QPoint(qMax(0, (usableW - cs * grid.width()) / 2), qMax(0, (height() - cs * grid.height()) / 2));
}

QRect GridView::cellRect(int cell) const
{
    const int cs = cellSize();
    const QPoint o = origin();
    return QRect(o.x() + grid.xOf(cell) * cs, o.y() + grid.yOf(cell) * cs, cs, cs);
}

int GridView::cellAt(const QPoint &pos) const
{
    const int cs = cellSize();
    const QPoint o = origin();
    if (pos.x() < o.x() || pos.y() < o.y()) return -1;
    const int x = (pos.x() - o.x()) / cs;
    const int y = (pos.y() - o.y()) / cs;
    return grid.contains(x, y) ? grid.index(x, y) : -1;
}

// --- Painting ------------------------------------------------------------

void GridView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), kBackground);

    const int cs = cellSize();
    const int gap = cs >= 6 ? 1 : 0;
    const QVector<quint8> &marks = algo->marks();
    for (int i = 0; i < grid.cellCount(); ++i) {
        const Grid::Cell type = grid.type(i);
        QColor c = type == Grid::Cell::Wall ? kWall : type == Grid::Cell::Mud ? kMud : kEmpty;
        // Marks win over the cell type; maze generators also mark walls they are about to open
        switch (marks[i]) {
        case GridAlgorithm::Frontier: c = kFrontier; break;
        case GridAlgorithm::Visited:  c = kVisited; break;
        case GridAlgorithm::Path:     c = kPath; break;
        default: break;
        }
        const QRect r = cellRect(i).adjusted(0, 0, -gap, -gap);
        p.fillRect(r, c);
        // Marked mud keeps a brown centre, so it still reads as mud
        if (type == Grid::Cell::Mud && marks[i] != GridAlgorithm::None) {
            if (cs >= 6) {
                const int m = r.width() * 3 / 10;
                p.fillRect(r.adjusted(m, m, -m, -m), kMud);
            } else {
                p.fillRect(r, mix(c, kMud, 0.4));
            }
        }
    }

    // The latest step: the cell it worked on and the neighbour it looked at
    if (algo->currentCell() >= 0 && !algo->isFinished())
        p.fillRect(cellRect(algo->currentCell()).adjusted(0, 0, -gap, -gap), kCurrent);
    if (cs >= 6) {
        p.setPen(QPen(kCurrent, qMax(1, cs / 8)));
        for (int c : algo->touchedCells())
            p.drawRect(cellRect(c).adjusted(1, 1, -gap - 2, -gap - 2));
    }

    // Start: green square; goal: purple square with a dark centre. Both a bit larger
    // than a cell, so they stay easy to spot and grab
    p.setRenderHint(QPainter::Antialiasing);
    const qreal grow = cs >= 6 ? cs * 0.18 : cs * 0.4;   // tiny cells: markers grow more
    const QRectF s = QRectF(cellRect(grid.start())).adjusted(-grow, -grow, grow - gap, grow - gap);
    const QRectF g = QRectF(cellRect(grid.goal())).adjusted(-grow, -grow, grow - gap, grow - gap);
    const qreal radius = s.width() * 0.28;
    p.setPen(QPen(kBackground, cs >= 6 ? 1.5 : 0.0));
    p.setBrush(kStart);
    p.drawRoundedRect(s, radius, radius);
    p.setBrush(kGoal);
    p.drawRoundedRect(g, radius, radius);
    if (cs >= 8) {
        const qreal inner = g.width() * 0.32;
        p.setPen(Qt::NoPen);
        p.setBrush(kBackground);
        p.drawEllipse(g.adjusted(inner, inner, -inner, -inner));
    }
}

// --- Editing -------------------------------------------------------------

void GridView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) return;
    const int cell = cellAt(event->pos());
    if (cell < 0) return;
    if (laneMode) {
        emit message("Race lanes are read-only: leave the race to edit the grid");
        return;
    }
    if (isGenerating()) {
        emit message("A maze is being carved: wait for it to finish, or press Generate or Clear");
        return;
    }
    if (cell == grid.start()) {
        drag = Drag::MoveStart;
        setCursor(Qt::ClosedHandCursor);
    } else if (cell == grid.goal()) {
        drag = Drag::MoveGoal;
        setCursor(Qt::ClosedHandCursor);
    } else {
        // Starting on the brush's own kind erases; anything else paints over
        drag = Drag::Paint;
        paintType = grid.type(cell) == brush ? Grid::Cell::Open : brush;
        grid.setType(cell, paintType);
        gridEdited();
    }
    lastCell = cell;
}

void GridView::mouseMoveEvent(QMouseEvent *event)
{
    if (laneMode) return;
    const int cell = cellAt(event->pos());
    if (drag == Drag::None) {
        const bool onMarker = cell >= 0 && (cell == grid.start() || cell == grid.goal()) && !isGenerating();
        setCursor(onMarker ? Qt::OpenHandCursor : Qt::ArrowCursor);
        return;
    }
    if (cell < 0 || cell == lastCell) return;

    if (drag == Drag::Paint) {
        paintLine(lastCell, cell);
        lastCell = cell;
        gridEdited();
        return;
    }
    // Move a marker; it can't land on a wall or on the other marker
    if (grid.isWall(cell) || cell == grid.start() || cell == grid.goal()) return;
    if (drag == Drag::MoveStart)
        grid.setStart(cell);
    else
        grid.setGoal(cell);
    lastCell = cell;
    gridEdited();
}

void GridView::mouseReleaseEvent(QMouseEvent *)
{
    if (drag == Drag::MoveStart || drag == Drag::MoveGoal)
        setCursor(Qt::OpenHandCursor);
    drag = Drag::None;
    lastCell = -1;
}

// Every cell on the line between two cells, so fast strokes leave no gaps
void GridView::paintLine(int from, int to)
{
    int x0 = grid.xOf(from), y0 = grid.yOf(from);
    const int x1 = grid.xOf(to), y1 = grid.yOf(to);
    const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
    const int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        grid.setType(grid.index(x0, y0), paintType);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
