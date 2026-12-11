#include "mainwindow.h"
#include "codedrawer.h"
#include "gridview.h"
#include "layouts.h"
#include "raceview.h"
#include "algorithms/algorithmregistry.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QSlider>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QtMath>
#include <cmath>

namespace {
const char *kSelectedStyle = "background-color: #4e6ef2; color: white; font-weight: bold;";

struct GridSize {
    const char *label;
    int width;
    int height;
};
// Odd sizes, so mazes fit exactly with a closed border
const GridSize kGridSizes[] = {
    {"Small (25 × 15)", 25, 15},
    {"Medium (51 × 31)", 51, 31},
    {"Large (101 × 61)", 101, 61},
};

// Sidebar groups: searches that look everywhere, and searches guided by a heuristic
const QStringList kUninformed = {"BFS", "BidirectionalBFS", "DFS", "Dijkstra"};
const QStringList kInformed = {"AStar", "GreedyBestFirst"};

QPushButton *toolButton(const QString &text, const QString &icon, QWidget *parent)
{
    auto *b = new QPushButton(QIcon(":/icons/icons/" + icon), text, parent);
    b->setIconSize(QSize(25, 25));
    b->setMinimumSize(90, 36);
    b->setMaximumHeight(36);
    return b;
}

QLabel *groupLabel(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    QFont f = l->font();
    f.setBold(true);
    l->setFont(f);
    l->setAlignment(Qt::AlignCenter);
    return l;
}

QPixmap swatch(const QColor &c)
{
    QPixmap pm(12, 12);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(c);
    p.drawRoundedRect(QRectF(0.5, 0.5, 11, 11), 3, 3);
    return pm;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("PathViz");

    auto *central = new QWidget(this);
    auto *columns = new QHBoxLayout(central);
    columns->setContentsMargins(9, 9, 9, 0);
    columns->setSpacing(12);

    // The grid view sits in a host that the pseudocode drawer slides over
    auto *host = new QWidget(central);
    auto *hostLayout = new QVBoxLayout(host);
    hostLayout->setContentsMargins(0, 0, 0, 0);
    gridView = new GridView(host);
    hostLayout->addWidget(gridView);
    codeDrawer = new CodeDrawer(host);
    gridView->setRightInset(codeDrawer->coveredWidth());

    // Single search, Race and Compare all share the space under the toolbar
    pages = new QStackedWidget(central);
    raceView = new RaceView(RaceView::Mode::Duel, pages);
    compareView = new RaceView(RaceView::Mode::Grid, pages);
    pages->addWidget(host);
    pages->addWidget(raceView);
    pages->addWidget(compareView);

    auto *right = new QVBoxLayout;
    right->setSpacing(6);
    right->addWidget(createToolbar());
    right->addWidget(createStatsRow());
    right->addWidget(pages, 1);
    right->addWidget(createLegend(central));

    columns->addWidget(createSidebar());
    columns->addLayout(right, 1);
    setCentralWidget(central);

    connect(codeDrawer, &CodeDrawer::coveredWidthChanged, gridView, &GridView::setRightInset);
    connect(gridView, &GridView::algorithmChanged, this, [this](const QString &key) {
        codeDrawer->setCode(AlgorithmRegistry::displayName(key), gridView->pseudocode());
    });
    connect(gridView, &GridView::codeLineChanged, codeDrawer, &CodeDrawer::setCurrentLine);
    connect(gridView, &GridView::statsChanged, this, &MainWindow::updateStats);
    connect(gridView, &GridView::searchTimeChanged, this, [this](const QString &text) {
        timeLabel->setText("Search time: " + text);
    });
    connect(gridView, &GridView::runningChanged, this, [this](bool running) {
        playButton->setEnabled(!running);
        pauseButton->setEnabled(running);
    });
    connect(gridView, &GridView::finished, this, [this](const QString &s) { statusBar()->showMessage(s); });
    connect(gridView, &GridView::message, this, [this](const QString &s) { statusBar()->showMessage(s, 4000); });
    for (RaceView *race : {raceView, compareView}) {
        connect(race, &RaceView::runningChanged, this, [this, race](bool running) {
            if (race != activeRace) return;
            playButton->setEnabled(!running);
            pauseButton->setEnabled(running);
        });
        connect(race, &RaceView::raceFinished, this, [this, race](const QString &s) {
            if (race == activeRace)   // a hidden race re-ranking must not overwrite the message
                statusBar()->showMessage(s);
        });
        connect(race, &RaceView::message, this, [this](const QString &s) { statusBar()->showMessage(s, 4000); });
    }

    codeDrawer->setCode(AlgorithmRegistry::displayName(gridView->algorithmKey()), gridView->pseudocode());
    pauseButton->setEnabled(false);
    updateStats(0, 0, -1, -1.0);
    timeLabel->setText(QString::fromUtf8("Search time: …"));
    onSpeedChanged(speedSlider->value());

    statusBar()->showMessage("Pick a search and press Play. Drag on the grid to draw, "
                             "or move the green start and purple goal");
    resize(1280, 800);
}

// --- Sidebar: what to run, options, legend --------------------------------

QWidget *MainWindow::createSidebar()
{
    auto *content = new QWidget;
    auto *v = new QVBoxLayout(content);
    v->setContentsMargins(0, 0, 4, 0);
    v->setSpacing(5);

    auto *title = new QLabel("PathViz", content);
    QFont f = title->font();
    f.setPointSize(15);
    f.setBold(true);
    title->setFont(f);
    title->setAlignment(Qt::AlignCenter);
    v->addWidget(title);

    auto addGroup = [&](const QString &name, const QString &tip, const QStringList &keys) {
        QLabel *label = groupLabel(name, content);
        label->setToolTip(tip);
        v->addWidget(label);
        for (const QString &key : keys) {
            auto *b = new QPushButton(AlgorithmRegistry::displayName(key), content);
            pathfinderButtons.insert(b, key);
            connect(b, &QPushButton::clicked, this, [this, b] { selectPathfinder(b); });
            v->addWidget(b);
            if (key == gridView->pathfinderKey()) {
                b->setStyleSheet(kSelectedStyle);
                selectedButton = b;
            }
        }
    };
    addGroup("Uninformed search", "Search without knowing where the goal is", kUninformed);
    addGroup("Informed search", "Guided by a heuristic: an estimate of the distance to the goal", kInformed);

    v->addWidget(groupLabel("Compare", content));
    raceButton = new QPushButton("Race", content);
    raceButton->setToolTip("Two searches side by side on the same grid");
    compareButton = new QPushButton("Compare all", content);
    compareButton->setToolTip("Every search at once on the same grid, ranked at the end");
    for (QPushButton *b : {raceButton, compareButton}) {
        b->setCheckable(true);
        b->setStyleSheet(QString("QPushButton:checked { %1 }").arg(kSelectedStyle));
        v->addWidget(b);
    }
    connect(raceButton, &QPushButton::toggled, this, [this](bool on) {
        setRaceMode(on ? raceView : (activeRace == raceView ? nullptr : activeRace));
    });
    connect(compareButton, &QPushButton::toggled, this, [this](bool on) {
        setRaceMode(on ? compareView : (activeRace == compareView ? nullptr : activeRace));
    });

    v->addSpacing(6);
    v->addWidget(createOptions(content));
    v->addStretch();

    auto *scroll = new QScrollArea(this);
    scroll->setWidget(content);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFixedWidth(196);
    return scroll;
}

QWidget *MainWindow::createOptions(QWidget *parent)
{
    auto *box = new QWidget(parent);
    auto *grid = new QGridLayout(box);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setVerticalSpacing(5);
    grid->addWidget(groupLabel("Options", box), 0, 0, 1, 2);

    auto *brush = brushCombo = new QComboBox(box);
    brush->addItem("Walls", int(Grid::Cell::Wall));
    brush->addItem("Mud", int(Grid::Cell::Mud));
    brush->setToolTip(QString("What dragging on the grid paints. Start a stroke on the same kind to erase.\n"
                              "Mud can be crossed, but entering it costs %1 moves.").arg(Grid::kMudCost));
    connect(brush, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, brush] {
        gridView->setBrush(Grid::Cell(brush->currentData().toInt()));
    });
    grid->addWidget(new QLabel("Draw", box), 1, 0);
    grid->addWidget(brush, 1, 1);

    heuristicCombo = new QComboBox(box);
    heuristicCombo->addItem("Manhattan", int(Pathfinder::Heuristic::Manhattan));
    heuristicCombo->addItem("Euclidean", int(Pathfinder::Heuristic::Euclidean));
    heuristicCombo->addItem("Octile", int(Pathfinder::Heuristic::Octile));
    heuristicCombo->setToolTip("How A* and Greedy Best-First estimate the distance to the goal.\n"
                               "With diagonal moves, Manhattan overestimates, so A* may miss the cheapest path.");
    connect(heuristicCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        const auto h = Pathfinder::Heuristic(heuristicCombo->currentData().toInt());
        gridView->setHeuristic(h);
        raceView->setHeuristic(h);
        compareView->setHeuristic(h);
    });
    grid->addWidget(new QLabel("Heuristic", box), 2, 0);
    grid->addWidget(heuristicCombo, 2, 1);
    heuristicCombo->setEnabled(gridView->pathfinderUsesHeuristic());

    diagonalCheck = new QCheckBox("Diagonal moves", box);
    diagonalCheck->setToolTip(QString::fromUtf8("Also move diagonally (cost √2), but never between two walls"));
    connect(diagonalCheck, &QCheckBox::toggled, this, [this](bool on) {
        gridView->setDiagonal(on);
        syncRace();
        // The heuristic that fits the moves: Octile with diagonals, Manhattan without
        heuristicCombo->setCurrentIndex(heuristicCombo->findData(
            int(on ? Pathfinder::Heuristic::Octile : Pathfinder::Heuristic::Manhattan)));
        statusBar()->showMessage(on ? "Diagonal moves on; heuristic set to Octile, which matches them"
                                    : "Diagonal moves off; heuristic set to Manhattan", 5000);
    });
    grid->addWidget(diagonalCheck, 3, 0, 1, 2);

    animateCheck = new QCheckBox("Animate mazes", box);
    animateCheck->setToolTip("Watch mazes being built step by step, with their pseudocode,\n"
                             "instead of getting them instantly");
    grid->addWidget(animateCheck, 4, 0, 1, 2);
    grid->setColumnStretch(1, 1);
    return box;
}

// One row under the grid: what each colour means
QWidget *MainWindow::createLegend(QWidget *parent)
{
    auto *box = new QWidget(parent);
    auto *row = new QHBoxLayout(box);
    row->setContentsMargins(0, 2, 0, 4);
    row->setSpacing(5);

    const QVector<QPair<QColor, QString>> items = {
        {Palette::kStart, "Start"},      {Palette::kGoal, "Goal"},
        {Palette::kWall, "Wall"},        {Palette::kMud, "Mud"},
        {Palette::kFrontier, "Frontier"}, {Palette::kVisited, "Explored"},
        {Palette::kPath, "Path"},        {Palette::kCurrent, "Current"},
    };
    for (const auto &item : items) {
        auto *icon = new QLabel(box);
        icon->setPixmap(swatch(item.first));
        row->addWidget(icon);
        row->addWidget(new QLabel(item.second, box));
        row->addSpacing(12);
    }
    row->addStretch();
    return box;
}

// --- Toolbar and stats ----------------------------------------------------

QWidget *MainWindow::createToolbar()
{
    auto *row = new QWidget(this);
    auto *h = new QHBoxLayout(row);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(6);

    sizeCombo = new QComboBox(row);
    for (const GridSize &s : kGridSizes)
        sizeCombo->addItem(QString::fromUtf8(s.label));
    sizeCombo->setCurrentIndex(1);
    sizeCombo->setMinimumHeight(36);
    sizeCombo->setToolTip("Grid size in cells. Changing it generates a new layout.");
    connect(sizeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int i) {
        gridView->setGridSize(kGridSizes[i].width, kGridSizes[i].height);
        syncRace();
        statusBar()->clearMessage();
    });

    layoutCombo = new QComboBox(row);
    for (const QString &key : Layouts::keys())
        layoutCombo->addItem(Layouts::displayName(key), key);
    layoutCombo->setCurrentIndex(layoutCombo->findData(gridView->layoutKey()));
    layoutCombo->setMinimumHeight(36);
    layoutCombo->setToolTip("What to search through. Picking one generates it right away.");
    connect(layoutCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { generate(); });

    auto *generateButton = toolButton("Generate", "shuffle-svgrepo-com.svg", row);
    generateButton->setToolTip("Generate a new grid of the chosen layout");
    connect(generateButton, &QPushButton::clicked, this, [this] { generate(); });

    auto *restart = toolButton("Restart", "restart-svgrepo-com.svg", row);
    restart->setToolTip("Reset the search and keep the grid");
    playButton = toolButton("Play", "play-svgrepo-com.svg", row);
    pauseButton = toolButton("Pause", "pause-svgrepo-com.svg", row);
    auto *step = toolButton("Step", "rewind-forward-svgrepo-com.svg", row);
    step->setToolTip("Perform exactly one step");
    auto *clear = toolButton("Clear", "eraser.svg", row);
    clear->setToolTip("Remove all walls and mud");

    connect(restart, &QPushButton::clicked, this, [this] {
        if (activeRace)
            activeRace->restart();
        else
            gridView->restart();
        statusBar()->clearMessage();
    });
    connect(playButton, &QPushButton::clicked, this, [this] {
        if (activeRace) {
            activeRace->play();
            statusBar()->showMessage(QString("Race: %1…").arg(activeRace->title()));
            return;
        }
        gridView->play();
        statusBar()->showMessage(gridView->isGenerating() ? QString("Building a maze with %1…").arg(runningName())
                                                          : QString("Searching with %1…").arg(runningName()));
    });
    connect(pauseButton, &QPushButton::clicked, this, [this] {
        if (activeRace)
            activeRace->pause();
        else
            gridView->pause();
        statusBar()->showMessage("Paused");
    });
    connect(step, &QPushButton::clicked, this, [this] {
        if (activeRace) {
            activeRace->stepOnce();
            if (!activeRace->isFinished())
                statusBar()->showMessage("Race: one step for every lane (press Play to continue)");
            return;
        }
        const bool wasGenerating = gridView->isGenerating();
        gridView->stepOnce();
        if (gridView->isFinished() || wasGenerating != gridView->isGenerating())
            return;   // the step finished the run: keep its summary
        statusBar()->showMessage(QString("%1: single step (press Play to continue)").arg(runningName()));
    });
    connect(clear, &QPushButton::clicked, this, [this] {
        gridView->clearWalls();
        syncRace();
        statusBar()->clearMessage();
    });

    h->addWidget(sizeCombo);
    h->addWidget(layoutCombo);
    for (QPushButton *b : {generateButton, restart, playButton, pauseButton, step, clear})
        h->addWidget(b);
    h->addStretch();
    return row;
}

QWidget *MainWindow::createStatsRow()
{
    auto *row = new QWidget(this);
    auto *h = new QHBoxLayout(row);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(10);

    h->addWidget(new QLabel("Speed", row));
    speedSlider = new QSlider(Qt::Horizontal, row);
    speedSlider->setRange(0, 100);
    speedSlider->setValue(60);
    speedSlider->setFixedWidth(180);
    connect(speedSlider, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);
    h->addWidget(speedSlider);
    h->addSpacing(24);

    searchStats = new QWidget(row);
    auto *stats = new QHBoxLayout(searchStats);
    stats->setContentsMargins(0, 0, 0, 0);
    stats->setSpacing(10);
    exploredLabel = new QLabel(searchStats);
    exploredLabel->setToolTip("Cells taken from the frontier and explored");
    frontierLabel = new QLabel(searchStats);
    frontierLabel->setToolTip("Cells found but not explored yet");
    pathLabel = new QLabel(searchStats);
    pathLabel->setToolTip(QString::fromUtf8("Moves on the path found, and its cost when that differs\n"
                                            "(diagonal moves cost √2, entering mud %1)").arg(Grid::kMudCost));
    timeLabel = new QLabel(searchStats);
    timeLabel->setToolTip("Real time this algorithm needs to search the grid, measured without\n"
                          "animation (median of several runs). The Speed slider doesn't affect it.");
    for (QLabel *l : {timeLabel, exploredLabel, frontierLabel, pathLabel}) {
        stats->addWidget(l);
        stats->addSpacing(14);
    }
    h->addWidget(searchStats);

    // Races: what decides the ranking, shared by Race and Compare all
    winnerBy = new QWidget(row);
    auto *pick = new QHBoxLayout(winnerBy);
    pick->setContentsMargins(0, 0, 0, 0);
    pick->addWidget(new QLabel("Winner by", winnerBy));
    auto *metric = new QComboBox(winnerBy);
    metric->addItem("Explored cells", int(RaceView::Metric::Explored));
    metric->addItem("Path cost", int(RaceView::Metric::PathCost));
    metric->addItem("Search time", int(RaceView::Metric::SearchTime));
    metric->setToolTip("What decides the ranking; changing it re-ranks a finished race.\n"
                       "Every lane gets the same number of steps per frame, whatever wins.");
    connect(metric, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, metric] {
        const auto m = RaceView::Metric(metric->currentData().toInt());
        raceView->setMetric(m);
        compareView->setMetric(m);
    });
    pick->addWidget(metric);
    winnerBy->hide();
    h->addWidget(winnerBy);
    h->addStretch();
    return row;
}

void MainWindow::selectPathfinder(QPushButton *button)
{
    if (selectedButton) selectedButton->setStyleSheet("");
    button->setStyleSheet(kSelectedStyle);
    selectedButton = button;
    gridView->choosePathfinder(pathfinderButtons.value(button));
    heuristicCombo->setEnabled(gridView->pathfinderUsesHeuristic());
    statusBar()->clearMessage();
}

void MainWindow::setRaceMode(RaceView *race)
{
    gridView->pause();
    raceView->pause();
    compareView->pause();
    activeRace = race;
    const bool on = race != nullptr;

    // Only one of Race / Compare all can be active
    const QSignalBlocker b1(raceButton), b2(compareButton);
    raceButton->setChecked(race == raceView);
    compareButton->setChecked(race == compareView);

    // The race starts from the grid currently on screen; a half-carved maze is finished first
    if (on && gridView->isGenerating())
        gridView->generateLayout(gridView->layoutKey(), false);
    syncRace();
    pages->setCurrentIndex(race == raceView ? 1 : race == compareView ? 2 : 0);

    // Lanes are read-only and pick their own searches
    for (QPushButton *b : pathfinderButtons.keys())
        b->setEnabled(!on);
    brushCombo->setEnabled(!on);
    animateCheck->setEnabled(!on);
    heuristicCombo->setEnabled(on || gridView->pathfinderUsesHeuristic());
    searchStats->setVisible(!on);
    winnerBy->setVisible(on);

    playButton->setEnabled(true);
    pauseButton->setEnabled(false);
    if (race == raceView)
        statusBar()->showMessage("Race: pick a search per lane and press Play");
    else if (race == compareView)
        statusBar()->showMessage("Compare all: press Play to race every search on the same grid");
    else
        statusBar()->clearMessage();
}

void MainWindow::syncRace()
{
    if (activeRace)
        activeRace->setGrid(gridView->currentGrid());
}

void MainWindow::generate()
{
    const QString key = layoutCombo->currentData().toString();
    const bool animate = animateCheck->isChecked() && Layouts::isMaze(key) && !activeRace;
    gridView->generateLayout(key, animate);
    if (activeRace) {
        syncRace();
        statusBar()->showMessage(QString("New %1. Press Play to race on it").arg(Layouts::displayName(key).toLower()), 5000);
        return;
    }
    if (animate)
        statusBar()->showMessage(QString("Building a maze with %1…").arg(AlgorithmRegistry::displayName(key)));
    else
        statusBar()->showMessage(QString("New %1. Press Play to search it with %2")
                                     .arg(Layouts::displayName(key).toLower(),
                                          AlgorithmRegistry::displayName(gridView->pathfinderKey())), 5000);
}

void MainWindow::updateStats(int explored, int frontier, int moves, double cost)
{
    const QLocale loc;
    const QString none = QString::fromUtf8("–");
    exploredLabel->setText("Explored: " + (explored < 0 ? none : loc.toString(explored)));
    frontierLabel->setText("Frontier: " + (frontier < 0 ? none : loc.toString(frontier)));
    QString path = moves < 0 ? none : loc.toString(moves) + " moves";
    if (moves >= 0 && std::abs(cost - moves) > 1e-6)
        path += QString::fromUtf8(" · cost ") + formatCost(cost);
    pathLabel->setText("Path: " + path);
}

// 5 to 20,000 steps per second, exponential so both ends are usable
void MainWindow::onSpeedChanged(int value)
{
    const double sps = 5.0 * qPow(4000.0, value / 100.0);
    gridView->setStepsPerSecond(sps);
    raceView->setStepsPerSecond(sps);
    compareView->setStepsPerSecond(sps);
    speedSlider->setToolTip(QString("Animation speed: %1 steps/s").arg(QLocale().toString(qRound64(sps))));
}

QString MainWindow::runningName() const
{
    return AlgorithmRegistry::displayName(gridView->algorithmKey());
}
