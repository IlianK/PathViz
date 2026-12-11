#pragma once
#include "gridalgorithm.h"

// Bidirectional BFS: grows one BFS from the start and one from the goal, a whole
// layer at a time, until they meet. Fewest moves again, with far less exploring.
class BidirectionalBfs : public Pathfinder
{
public:
    QStringList pseudocode() const override;

protected:
    void resetState() override;
    Search searchStep() override;
    int foundLine() const override { return 8; }

private:
    enum class Phase { Init, Pop, Neighbor };
    Phase phase = Phase::Init;
    int side = 0;                 // 0 grows from the start, 1 from the goal
    QVector<int> queue[2];
    int head[2] = {0, 0};
    int layerEnd[2] = {0, 0};     // the current layer ends here in the queue
    QVector<int> dist[2];         // moves from each end, -1 = not seen
    QVector<int> parentToGoal;    // links of the goal-side search
    int best = -1;                // moves of the best meeting found, -1 = none
    int meetA = -1;               // last start-side cell of that path
    int meetB = -1;               // first goal-side cell of that path
    int cell = -1;
    int neighbors[8];
    int neighborCount = 0;
    int next = 0;

    void joinPaths();
};
