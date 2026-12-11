#pragma once
#include "grid.h"
#include "algorithms/gridalgorithm.h"

#include <QElapsedTimer>
#include <QVector>
#include <QWidget>

class GridView;
class QComboBox;
class QLabel;
class QTimer;

// Searches racing on the same grid. One clock gives every lane the same
// number of steps per frame, so the lane that finishes first needed the fewest.
class RaceView : public QWidget
{
    Q_OBJECT
public:
    enum class Mode {
        Duel,   // two lanes, each with a search picker
        Grid    // every search in a 3 × 2 grid
    };

    // What decides the ranking; lower is better
    enum class Metric { Explored, PathCost, SearchTime };

    explicit RaceView(Mode mode, QWidget *parent = nullptr);

    void setGrid(const Grid &grid);
    void setHeuristic(Pathfinder::Heuristic h);
    void setMetric(Metric m);
    void play();
    void pause();
    void stepOnce();
    void restart();
    void setStepsPerSecond(double sps);

    bool isRunning() const;
    bool isFinished() const { return allFinished(); }
    QString title() const;   // e.g. "Dijkstra vs A* Search"

signals:
    void runningChanged(bool running);
    void raceFinished(const QString &summary);
    void message(const QString &text);

private:
    struct Lane {
        QComboBox *combo = nullptr;   // Duel only
        QLabel *name = nullptr;       // Grid only
        QLabel *stats = nullptr;
        QLabel *time = nullptr;
        QLabel *badge = nullptr;
        GridView *view = nullptr;
        int explored = 0;
        int frontier = 0;
        int moves = -1;   // -1 while no path is known
        double cost = -1.0;
        bool finished = false;
    };
    Mode mode;
    Metric metric = Metric::Explored;
    QVector<Lane> lanes;

    QTimer *clock = nullptr;
    QElapsedTimer frameClock;
    double stepsPerSecond = 700.0;
    double carry = 0.0;       // fraction of a step left from the last frame
    double loadScale = 1.0;   // < 1 when the machine can't keep up: slows all lanes equally
    void onClockTick();

    QWidget *createLane(int index, const QString &key);
    QString laneName(const Lane &lane) const;
    double metricValue(const Lane &lane) const;   // inf = no path, or timed out
    QString metricText(const Lane &lane) const;
    void updateStatsText(int index);
    void onLaneFinished(int index);
    void announceResult();
    void clearResults();
    void setBadge(Lane &lane, const QString &text, const char *color);
    bool allFinished() const;
};
