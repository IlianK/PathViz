#include "raceview.h"
#include "gridview.h"
#include "algorithms/algorithmregistry.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
const char *kBadgeStyle = "padding: 2px 10px; border-radius: 9px; font-weight: bold; color: white; background: %1;";
const char *kSmallBadgeStyle = "padding: 1px 6px; border-radius: 8px; font-weight: bold; color: white; background: %1;";
const char *kWinColor = "#2f9e5b";
const char *kLoseColor = "#5a6070";
const char *kDoneColor = "#4e6ef2";

// Same order as the sidebar: uninformed searches first, then the informed ones
const QStringList kGridKeys = {"BFS", "BidirectionalBFS", "DFS", "Dijkstra", "AStar", "GreedyBestFirst"};
constexpr int kGridColumns = 3;
constexpr double kInf = std::numeric_limits<double>::infinity();

// Label that shrinks with "…" instead of pushing its neighbours
class ElidedLabel : public QLabel
{
public:
    using QLabel::QLabel;
    QSize minimumSizeHint() const override { return QSize(0, QLabel::minimumSizeHint().height()); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setPen(palette().color(QPalette::WindowText));
        p.drawText(rect(), Qt::AlignLeft | Qt::AlignVCenter,
                   fontMetrics().elidedText(text(), Qt::ElideRight, width()));
    }
};

// "+0.3%", "+56%": one decimal only where it matters
QString percentMore(double value, double best)
{
    const double more = 100.0 * (value - best) / best;
    return QString("+%1%").arg(more, 0, 'f', more < 10.0 ? 1 : 0);
}

// Word used in duel badges like "+56% explored"
QString metricWord(RaceView::Metric m)
{
    switch (m) {
    case RaceView::Metric::Explored:   return "explored";
    case RaceView::Metric::PathCost:   return "cost";
    case RaceView::Metric::SearchTime: return "slower";
    }
    return QString();
}

// "A, B and C"
QString joinNames(const QStringList &names)
{
    if (names.size() < 2) return names.join(QString());
    return QStringList(names.mid(0, names.size() - 1)).join(", ") + " and " + names.last();
}
}

RaceView::RaceView(Mode raceMode, QWidget *parent)
    : QWidget(parent)
    , mode(raceMode)
{
    clock = new QTimer(this);
    clock->setTimerType(Qt::PreciseTimer);
    clock->setInterval(16);
    connect(clock, &QTimer::timeout, this, &RaceView::onClockTick);

    if (mode == Mode::Duel) {
        lanes.resize(2);
        auto *layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(12);
        layout->addWidget(createLane(0, "Dijkstra"), 1);
        layout->addWidget(createLane(1, "AStar"), 1);
    } else {
        lanes.resize(kGridKeys.size());
        auto *layout = new QGridLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setHorizontalSpacing(12);
        layout->setVerticalSpacing(8);
        for (int i = 0; i < kGridKeys.size(); ++i)
            layout->addWidget(createLane(i, kGridKeys[i]), i / kGridColumns, i % kGridColumns);
        for (int c = 0; c < kGridColumns; ++c)
            layout->setColumnStretch(c, 1);
        for (int r = 0; r < layout->rowCount(); ++r)
            layout->setRowStretch(r, 1);
    }
}

QWidget *RaceView::createLane(int index, const QString &key)
{
    Lane &lane = lanes[index];
    auto *box = new QWidget(this);
    box->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);   // equal columns
    auto *v = new QVBoxLayout(box);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(mode == Mode::Grid ? 2 : 4);

    auto *header = new QHBoxLayout;
    header->setSpacing(8);
    if (mode == Mode::Duel) {
        lane.combo = new QComboBox(box);
        for (const QString &k : AlgorithmRegistry::keys(GridAlgorithm::Kind::Pathfinder))
            lane.combo->addItem(AlgorithmRegistry::displayName(k), k);
        lane.combo->setCurrentIndex(lane.combo->findData(key));
        header->addWidget(lane.combo);
    } else {
        lane.name = new ElidedLabel(AlgorithmRegistry::displayName(key), box);
        lane.name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        QFont f = lane.name->font();
        f.setBold(true);
        lane.name->setFont(f);
        header->addWidget(lane.name, 1);
    }
    header->addStretch();

    lane.stats = new ElidedLabel(box);
    lane.stats->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    lane.time = new QLabel(box);
    lane.time->setToolTip("Real time this search needs on the grid, without animation");
    lane.badge = new QLabel(box);
    lane.badge->hide();

    if (mode == Mode::Duel) {
        header->addWidget(lane.time);
        header->addWidget(lane.badge);
        v->addLayout(header);
        v->addWidget(lane.stats);
    } else {
        // Compact: name and badge, then the counts and search time in small grey text
        header->addWidget(lane.badge);
        v->addLayout(header);
        auto *info = new QHBoxLayout;
        for (QLabel *l : {lane.stats, lane.time}) {
            QFont f = l->font();
            f.setPointSizeF(f.pointSizeF() * 0.9);
            l->setFont(f);
            l->setStyleSheet("color: #a0a6b4;");
        }
        info->addWidget(lane.stats, 1);
        info->addWidget(lane.time);
        v->addLayout(info);
    }

    lane.view = new GridView(box);
    lane.view->setLaneMode();
    lane.view->choosePathfinder(key);
    v->addWidget(lane.view, 1);

    connect(lane.view, &GridView::statsChanged, this, [this, index](int explored, int frontier, int moves, double cost) {
        Lane &l = lanes[index];
        l.explored = qMax(0, explored);
        l.frontier = qMax(0, frontier);
        l.moves = moves;
        l.cost = cost;
        updateStatsText(index);
    });
    connect(lane.view, &GridView::searchTimeChanged, this, [this, index](const QString &text) {
        lanes[index].time->setText(mode == Mode::Duel ? "Search time: " + text : text);
        if (metric == Metric::SearchTime && allFinished())
            announceResult();   // the result was waiting for this timing
    });
    connect(lane.view, &GridView::finished, this, [this, index] { onLaneFinished(index); });
    connect(lane.view, &GridView::runningChanged, this, [this] { emit runningChanged(isRunning()); });
    connect(lane.view, &GridView::message, this, &RaceView::message);
    if (lane.combo) {
        connect(lane.combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, index] {
            lanes[index].view->choosePathfinder(lanes[index].combo->currentData().toString());
            restart();   // a fair race needs both lanes to start together
        });
    }
    updateStatsText(index);
    return box;
}

void RaceView::updateStatsText(int index)
{
    const Lane &l = lanes[index];
    const QLocale loc;
    const QString none = QString::fromUtf8("–");
    QString path = l.moves < 0 ? (l.finished ? QString("none") : none) : loc.toString(l.moves) + " moves";
    if (l.moves >= 0 && std::abs(l.cost - l.moves) > 1e-6)
        path += QString::fromUtf8(" · cost ") + formatCost(l.cost);

    if (mode == Mode::Duel)
        l.stats->setText(QString("Explored: %1     Frontier: %2     Path: %3")
                             .arg(loc.toString(l.explored), loc.toString(l.frontier), path));
    else
        l.stats->setText(QString::fromUtf8("%1 explored · path %2").arg(loc.toString(l.explored), path));
}

void RaceView::setGrid(const Grid &g)
{
    clock->stop();
    for (Lane &l : lanes)
        l.view->setGrid(g);
    clearResults();
}

void RaceView::setHeuristic(Pathfinder::Heuristic h)
{
    clock->stop();
    for (Lane &l : lanes)
        l.view->setHeuristic(h);
    clearResults();
}

void RaceView::setMetric(Metric m)
{
    metric = m;
    if (allFinished())
        announceResult();   // re-rank the finished race
}

void RaceView::play()
{
    if (allFinished())
        restart();   // replay the same race
    for (Lane &l : lanes)
        if (!l.finished)
            l.view->play();
    carry = 0.0;
    frameClock.start();
    clock->start();
}

void RaceView::pause()
{
    clock->stop();
    for (Lane &l : lanes)
        l.view->pause();
}

void RaceView::onClockTick()
{
    const double dtMs = qMin<double>(frameClock.restart(), 100.0);
    carry += stepsPerSecond * dtMs / 1000.0 * loadScale;
    const int steps = int(carry);
    carry -= steps;

    QElapsedTimer work;
    work.start();
    bool anyRunning = false;
    for (Lane &l : lanes) {
        if (!l.view->isRunning()) continue;
        if (steps > 0) l.view->advance(steps);
        anyRunning = true;
    }
    if (!anyRunning) {
        clock->stop();
        return;
    }

    // Keep the UI responsive by slowing every lane by the same factor
    const qint64 ms = work.elapsed();
    if (ms > 12)
        loadScale = qMax(0.01, loadScale * 0.8);
    else if (ms < 8 && loadScale < 1.0)
        loadScale = qMin(1.0, loadScale * 1.1);
}

// One step for every lane, so stepping stays fair
void RaceView::stepOnce()
{
    clock->stop();
    for (Lane &l : lanes)
        if (!l.finished)
            l.view->stepOnce();
}

void RaceView::restart()
{
    clock->stop();
    loadScale = 1.0;
    for (Lane &l : lanes)
        l.view->restart();
    clearResults();
}

void RaceView::setStepsPerSecond(double sps)
{
    stepsPerSecond = qMax(1.0, sps);
    loadScale = 1.0;
}

bool RaceView::isRunning() const
{
    for (const Lane &l : lanes)
        if (l.view->isRunning())
            return true;
    return false;
}

QString RaceView::title() const
{
    if (mode == Mode::Grid)
        return QString("all %1 searches").arg(lanes.size());
    return laneName(lanes[0]) + " vs " + laneName(lanes[1]);
}

QString RaceView::laneName(const Lane &lane) const
{
    return lane.combo ? lane.combo->currentText() : lane.name->text();
}

double RaceView::metricValue(const Lane &l) const
{
    switch (metric) {
    case Metric::Explored:
        return l.explored;
    case Metric::PathCost:
        // Rounded, so equal costs summed in a different order still tie
        return l.moves < 0 ? kInf : std::round(l.cost * 1e6) / 1e6;
    case Metric::SearchTime: {
        const SearchTiming t = l.view->searchTiming();
        return t.timedOut ? kInf : t.ms;
    }
    }
    return 0.0;
}

QString RaceView::metricText(const Lane &l) const
{
    switch (metric) {
    case Metric::Explored:   return QLocale().toString(l.explored) + " explored cells";
    case Metric::PathCost:   return l.moves < 0 ? QString("no path") : "a path cost of " + formatCost(l.cost);
    case Metric::SearchTime: return SearchTimer::format(l.view->searchTiming());
    }
    return QString();
}

bool RaceView::allFinished() const
{
    for (const Lane &l : lanes)
        if (!l.finished)
            return false;
    return true;
}

void RaceView::clearResults()
{
    for (int i = 0; i < lanes.size(); ++i) {
        lanes[i].finished = false;
        lanes[i].badge->hide();
        updateStatsText(i);
    }
}

void RaceView::setBadge(Lane &lane, const QString &text, const char *color)
{
    // Style first, so the size fits the text
    lane.badge->setStyleSheet(QString(mode == Mode::Grid ? kSmallBadgeStyle : kBadgeStyle).arg(color));
    lane.badge->setMinimumWidth(0);
    lane.badge->setMaximumWidth(QWIDGETSIZE_MAX);
    lane.badge->setText(text);
    lane.badge->setFixedWidth(lane.badge->sizeHint().width());
    lane.badge->show();
}

void RaceView::onLaneFinished(int index)
{
    Lane &lane = lanes[index];
    lane.finished = true;
    updateStatsText(index);
    setBadge(lane, mode == Mode::Grid ? QString::fromUtf8("✓") : QString("Finished"), kDoneColor);
    if (allFinished())
        announceResult();
}

// Rank the lanes by the chosen metric, lower is better (equal values share a rank)
void RaceView::announceResult()
{
    if (metric == Metric::SearchTime)
        for (const Lane &l : lanes)
            if (!l.view->hasSearchTiming())
                return;   // called again once the timing arrives

    if (metric == Metric::PathCost && lanes[0].moves < 0) {
        for (Lane &l : lanes)
            setBadge(l, "No path", kLoseColor);
        emit raceFinished("No search found a path: the goal can't be reached");
        return;
    }

    QVector<Lane *> ranked;
    for (Lane &l : lanes)
        ranked << &l;
    std::stable_sort(ranked.begin(), ranked.end(),
                     [this](const Lane *a, const Lane *b) { return metricValue(*a) < metricValue(*b); });

    const double best = metricValue(*ranked.first());
    const double worst = metricValue(*ranked.last());
    QStringList winnerNames, lastNames;
    for (const Lane *l : ranked) {
        if (metricValue(*l) == best) winnerNames << laneName(*l);
        if (metricValue(*l) == worst) lastNames << laneName(*l);
    }
    const bool allTie = winnerNames.size() == ranked.size();

    for (Lane *l : ranked) {
        const double value = metricValue(*l);
        const int rank = 1 + int(std::count_if(ranked.cbegin(), ranked.cend(),
                                               [&](const Lane *o) { return metricValue(*o) < value; }));
        QString behind;
        if (std::isinf(value))
            behind = metric == Metric::PathCost ? QString("no path") : SearchTimer::format(l->view->searchTiming());
        else if (best > 0)
            behind = percentMore(value, best);
        else
            behind = "+" + QLocale().toString(value);

        if (mode == Mode::Grid)
            setBadge(*l, rank == 1 ? QString("#1") : QString("#%1 %2").arg(rank).arg(behind),
                     rank == 1 ? kWinColor : kLoseColor);
        else if (rank == 1)
            setBadge(*l, allTie ? QString("Tie") : QString("Winner"), kWinColor);
        else
            setBadge(*l, std::isinf(value) ? behind : behind + " " + metricWord(metric), kLoseColor);
    }

    const QString lead = winnerNames.size() > 1 ? "Tie: " + joinNames(winnerNames) : winnerNames.first() + " wins";
    const QString what = metric == Metric::Explored ? "explored cells"
                       : metric == Metric::PathCost ? "path cost"
                                                    : "search time";
    if (allTie) {
        emit raceFinished(QString("Tie: all with %1").arg(metricText(*ranked.first())));
    } else if (mode == Mode::Grid) {
        emit raceFinished(QString("%1 with %2; %3 %4 last with %5")
                              .arg(lead, metricText(*ranked.first()), joinNames(lastNames),
                                   lastNames.size() > 1 ? "are" : "is", metricText(*ranked.last())));
    } else {
        QStringList parts;
        for (const Lane *l : ranked)
            parts << QString("%1: %2").arg(laneName(*l), metricText(*l));
        emit raceFinished(QString::fromUtf8("%1 on %2 — %3").arg(lead, what, parts.join(", ")));
    }
}
