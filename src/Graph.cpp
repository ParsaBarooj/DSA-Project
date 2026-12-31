#include "Graph.hpp"
#include <iostream>

bool Graph::addNode(int number) {
    if (hasNode(number)) {
        return false;
    }

    Node* node = new Node(number);
    nodes_.insert(node);

    if (start_ == nullptr) {
        start_ = node;
    }

    return true;
}


bool Graph::addEdge(int a, int b, int cost) {
    if (a == b || cost < 0) {
        return false;
    }

    Node* first = nodes_.find(a);
    Node* second = nodes_.find(b);
    if (first == nullptr || second == nullptr) {
        return false;
    }

    for (auto* item = first->edges.head(); item != nullptr; item = item->next) {
        if (item->value.target == second) {
            return false;
        }
    }

    first->edges.pushBack(Edge{second, cost, false});
    try {
        second->edges.pushBack(Edge{first, cost, false});
    } catch (...) {
        first->edges.removeFirstIf([second](const Edge& edge) {
            return edge.target == second;
        });
        throw;
    }

    invalidateDijkstraCache();
    return true;
}


bool Graph::updateEdge(int /*a*/, int /*b*/, int /*cost*/) {
    // TODO: keep open/closed state; invalidate cache on real change.
    return false;
}

bool Graph::closeEdge(int /*a*/, int /*b*/) {
    // TODO: keep cost; invalidate cache on real change.
    return false;
}

bool Graph::openEdge(int /*a*/, int /*b*/) {
    // TODO: keep cost; invalidate cache on real change.
    return false;
}

bool Graph::hasNode(int number) const {
    return nodes_.find(number) != nullptr;
}

void Graph::printDfsOrder() {
    struct VisitOrder {
        DynamicList<Node*> nodes;

        ~VisitOrder() {
            for (auto* item = nodes.head(); item != nullptr; item = item->next) {
                item->value->visited = false;
            }
        }
    } visits;

    if (start_ != nullptr) {
        dfs(start_, visits.nodes);
    }

    for (auto* item = visits.nodes.head(); item != nullptr; item = item->next) {
        if (item != visits.nodes.head()) {
            std::cout << ' ';
        }
        std::cout << item->value->number;
    }

    std::cout << '\n';
}


void Graph::printFairMeetingNodes(const DynamicList<int>& /*participants*/) {
    // TODO: skip cafes unreachable for anyone; print all best cafes
    // in ascending order (ties within kScoreTolerance), else "None".
    // Use cached distances when the version matches.
}

void Graph::setFairMode() {
    // TODO
}

bool Graph::setWeightedMode(double /*alpha*/) {
    // TODO: alpha must be in [0, 1].
    return false;
}

void Graph::invalidateDijkstraCache() {
    // TODO: bump graphVersion_; stale caches are detected lazily.
}

void Graph::dfs(Node* node, DynamicList<Node*>& order) {
    order.pushBack(node);
    node->visited = true;

    for (auto* item = node->edges.head(); item != nullptr; item = item->next) {
        const Edge& edge = item->value;
        if (!edge.closed && !edge.target->visited) {
            dfs(edge.target, order);
        }
    }
}

void Graph::computeShortestDistances(Node& source, DynamicList<DijkstraResult>& results) {
    struct Candidate {
        Node* node;
        int distance;
        bool settled;
    };

    DynamicList<Candidate> candidates;
    candidates.pushBack(Candidate{&source, 0, false});

    for (;;) {
        Candidate* closest = nullptr;
        for (auto* item = candidates.head(); item != nullptr; item = item->next) {
            Candidate& candidate = item->value;
            if (!candidate.settled &&
                (closest == nullptr || candidate.distance < closest->distance)) {
                closest = &candidate;
            }
        }

        if (closest == nullptr) {
            break;
        }

        closest->settled = true;
        for (auto* item = closest->node->edges.head(); item != nullptr; item = item->next) {
            const Edge& edge = item->value;
            if (edge.closed) {
                continue;
            }

            const int distance = closest->distance + edge.cost;
            auto* record = candidates.head();
            while (record != nullptr && record->value.node != edge.target) {
                record = record->next;
            }

            if (record == nullptr) {
                candidates.pushBack(Candidate{edge.target, distance, false});
            } else if (distance < record->value.distance) {
                record->value.distance = distance;
            }
        }
    }

    results.clear();
    try {
        for (auto* item = candidates.head(); item != nullptr; item = item->next) {
            const Candidate& candidate = item->value;
            results.pushBack(DijkstraResult{candidate.node->number, candidate.distance});
        }
    } catch (...) {
        results.clear();
        throw;
    }
}
