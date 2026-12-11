#pragma once
#include "gridalgorithm.h"

#include <queue>
#include <vector>

// Shared engine of Dijkstra, A* and Greedy Best-First: always explores the frontier
// cell with the lowest priority, built from g (cost so far) and h (estimate of the rest).
class BestFirstSearch : public Pathfinder
{
protected:
    // Pseudocode lines the steps highlight, -1 = not shown
    struct Lines {
        int init, pop, skip, found, reject, accept, none;
    };
    virtual Lines lines() const = 0;
    virtual double priority(double cost, double h) const = 0;
    virtual bool greedy() const { return false; }   // never revisit a seen cell

    void resetState() override;
    Search searchStep() override;
    int foundLine() const override { return lines().found; }

private:
    struct Entry {
        double f;
        double h;
        quint32 order;   // equal priorities leave in insertion order
        int cell;
    };
    struct Later {
        bool operator()(const Entry &a, const Entry &b) const;
    };

    enum class Phase { Init, Pop, Neighbor };
    Phase phase = Phase::Init;
    std::priority_queue<Entry, std::vector<Entry>, Later> open;
    QVector<double> g;
    QVector<quint8> closed;
    quint32 order = 0;
    int cell = -1;
    int neighbors[8];
    int neighborCount = 0;
    int next = 0;

    void push(int c);
};
