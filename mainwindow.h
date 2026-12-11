#pragma once
#include <QHash>
#include <QMainWindow>

class CodeDrawer;
class GridView;
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QStackedWidget;
class RaceView;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    GridView *gridView = nullptr;
    CodeDrawer *codeDrawer = nullptr;

    QComboBox *sizeCombo = nullptr;
    QComboBox *layoutCombo = nullptr;
    QPushButton *playButton = nullptr;
    QPushButton *pauseButton = nullptr;
    QSlider *speedSlider = nullptr;
    QLabel *exploredLabel = nullptr;
    QLabel *frontierLabel = nullptr;
    QLabel *pathLabel = nullptr;
    QLabel *timeLabel = nullptr;
    QWidget *searchStats = nullptr;   // single search only
    QWidget *winnerBy = nullptr;      // races only

    QStackedWidget *pages = nullptr;
    RaceView *raceView = nullptr;      // two lanes
    RaceView *compareView = nullptr;   // every search
    RaceView *activeRace = nullptr;    // the one on screen, nullptr for a single search
    QPushButton *raceButton = nullptr;
    QPushButton *compareButton = nullptr;
    QComboBox *brushCombo = nullptr;

    QComboBox *heuristicCombo = nullptr;
    QCheckBox *diagonalCheck = nullptr;
    QCheckBox *animateCheck = nullptr;

    QHash<QPushButton *, QString> pathfinderButtons;   // button -> algorithm key
    QPushButton *selectedButton = nullptr;

    QWidget *createSidebar();
    QWidget *createOptions(QWidget *parent);
    QWidget *createLegend(QWidget *parent);
    QWidget *createToolbar();
    QWidget *createStatsRow();
    void selectPathfinder(QPushButton *button);
    void generate();
    void setRaceMode(RaceView *race);
    void syncRace();   // the race gets the grid currently on screen
    void updateStats(int explored, int frontier, int moves, double cost);
    void onSpeedChanged(int value);
    QString runningName() const;
};
