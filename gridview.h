#pragma once
#include "grid.h"
#include "searchtimer.h"
#include "algorithms/gridalgorithm.h"

#include <QColor>
#include <QElapsedTimer>
#include <QWidget>
#include <memory>

class QTimer;

// Colours of the grid, shared with the legend
namespace Palette {
const QColor kBackground(30, 32, 40);
const QColor kEmpty(42, 45, 57);
const QColor kWall(96, 104, 128);
const QColor kMud(126, 92, 54);
const QColor kFrontier(96, 178, 255);
const QColor kVisited(46, 82, 168);
const QColor kPath(250, 205, 80);
const QColor kCurrent(235, 80, 80);
const QColor kStart(70, 200, 110);
const QColor kGoal(198, 120, 221);
}

// "12", "71.6": a path cost without needless decimals
QString formatCost(double cost);

// Draws the grid and animates the attached algorithm step by step.
// Drag on the grid to paint walls or mud, or to move the start and goal.
class GridView : public QWidget
{
    Q_OBJECT
public:
    explicit GridView(QWidget *parent = nullptr);
    ~GridView() override;

    // The grid to search: its size, a ready-made layout, or hand-drawn cells
    void setGridSize(int width, int height);   // also builds a new layout of that size
    void generateLayout(const QString &key, bool animate);
    void clearWalls();
    void setBrush(Grid::Cell type) { brush = type; }
    void setDiagonal(bool on);

    // The search to run
    void choosePathfinder(const QString &key);
    void setHeuristic(Pathfinder::Heuristic h);
    bool pathfinderUsesHeuristic() const;

    void play();
    void pause();
    void stepOnce();
    void restart();
    void setStepsPerSecond(double sps);
    void setRightInset(int px);   // space covered by an overlay, kept free of cells

    // Race lanes: read-only views of a shared grid, stepped by the race clock
    void setLaneMode();
    void setGrid(const Grid &g);
    bool advance(int steps);   // true once the search is done
    bool hasSearchTiming() const { return timingReady; }
    SearchTiming searchTiming() const { return timing; }

    bool isRunning() const { return running; }
    bool isGenerating() const;   // a maze is being carved
    bool isFinished() const { return algo && algo->isFinished(); }
    QString pathfinderKey() const { return finderKey; }
    QString algorithmKey() const { return algoKey; }
    QString layoutKey() const { return layout; }
    QStringList pseudocode() const;
    const Grid &currentGrid() const { return grid; }

signals:
    void algorithmChanged(const QString &key);   // a different algorithm or pseudocode is shown
    void runningChanged(bool running);
    void codeLineChanged(int line);
    void statsChanged(int explored, int frontier, int moves, double cost);   // -1 = not applicable
    void searchTimeChanged(const QString &text);
    void finished(const QString &summary);
    void message(const QString &text);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    enum class Drag { None, Paint, MoveStart, MoveGoal };

    Grid grid{51, 31};
    std::unique_ptr<GridAlgorithm> algo;
    QString finderKey = "AStar";
    QString algoKey;
    QString layout = "Scattered";
    Pathfinder::Heuristic heuristic = Pathfinder::Heuristic::Manhattan;

    QTimer *timer = nullptr;
    QTimer *measureDelay = nullptr;
    bool running = false;
    double stepsPerSecond = 700.0;
    double stepBudget = 0.0;
    QElapsedTimer frameClock;
    int rightInset = 0;
    bool laneMode = false;
    SearchTiming timing;
    bool timingReady = false;

    Grid::Cell brush = Grid::Cell::Wall;
    Drag drag = Drag::None;
    Grid::Cell paintType = Grid::Cell::Wall;   // what the current stroke paints
    int lastCell = -1;

    void attach(const QString &key);
    void setRunning(bool on);
    void onTick();
    void afterSteps(bool done);
    void emitStats();
    void gridEdited();
    void scheduleMeasure();   // shows "…" until the grid stops changing
    void measureSearchTime();
    QString summary() const;

    int cellSize() const;
    QPoint origin() const;
    QRect cellRect(int cell) const;
    int cellAt(const QPoint &pos) const;
    void paintLine(int from, int to);
};
