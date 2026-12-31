#include "Graph.hpp"
#include <iostream>
#include <cmath>
#include <utility>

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

    if (findEdge(first, second) != nullptr) {
        return false;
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


bool Graph::updateEdge(int a, int b, int cost) {
    if (cost < 0) {
        return false;
    }

    Node* first = nodes_.find(a);
    Node* second = nodes_.find(b);
    Edge* forward = findEdge(first, second);
    Edge* backward = findEdge(second, first);
    if (forward == nullptr || backward == nullptr) {
        return false;
    }

    if (forward->cost != cost || backward->cost != cost) {
        forward->cost = cost;
        backward->cost = cost;
        invalidateDijkstraCache();
    }

    return true;
}

bool Graph::closeEdge(int a, int b) {
    return setEdgeClosed(a, b, true);
}

bool Graph::openEdge(int a, int b) {
    return setEdgeClosed(a, b, false);
}

bool Graph::removeEdge(int a, int b) {
    Node* first = nodes_.find(a);
    Node* second = nodes_.find(b);
    if (findEdge(first, second) == nullptr || findEdge(second, first) == nullptr) {
        return false;
    }

    first->edges.removeFirstIf([second](const Edge& edge) {
        return edge.target == second;
    });
    second->edges.removeFirstIf([first](const Edge& edge) {
        return edge.target == first;
    });
    invalidateDijkstraCache();
    return true;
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


void Graph::printFairMeetingNodes(const DynamicList<int>& participants) {
    if (participants.isEmpty()) {
        std::cout << "None\n";
        return;
    }

    DynamicList<Node*> origins;
    for (auto* item = participants.head(); item != nullptr; item = item->next) {
        Node* origin = nodes_.find(item->value);
        if (origin == nullptr) {
            std::cout << "None\n";
            return;
        }

        // computeShortestDistances(*origin, origin->dijkstraResults);
        if (origin->dijkstraCacheVersion != graphVersion_) {
            computeShortestDistances(*origin, origin->dijkstraResults);
            origin->dijkstraCacheVersion = graphVersion_;
        }
        origins.pushBack(origin);
    }

    const auto distanceTo = [](const Node& origin, int destination) {
        for (auto* item = origin.dijkstraResults.head(); item != nullptr; item = item->next) {
            if (item->value.destination == destination) {
                return item->value.distance;
            }
        }
        return -1;
    };

    struct MeetingScore {
        int number;
        double score;
    };

    DynamicList<MeetingScore> scores;
    double bestScore = 0.0;
    const double count = participants.size();
    const double pairCount = count * (count - 1.0) / 2.0;

    const Node* firstOrigin = origins.head()->value;
    for (auto* item = firstOrigin->dijkstraResults.head(); item != nullptr; item = item->next) {
        const int number = item->value.destination;
        DynamicList<int> distances;
        double totalDistance = 0.0;
        double totalDifference = 0.0;

        for (auto* origin = origins.head(); origin != nullptr; origin = origin->next) {
            const int distance = distanceTo(*origin->value, number);
            if (distance < 0) {
                break;
            }

            for (auto* earlier = distances.head(); earlier != nullptr; earlier = earlier->next) {
                totalDifference += std::abs(distance - earlier->value);
            }

            distances.pushBack(distance);
            totalDistance += distance;
        }

        if (distances.size() != participants.size()) {
            continue;
        }

        const double fair = pairCount > 0.0 ? totalDifference / pairCount : 0.0;
        const double average = totalDistance / count;
        const double score = alpha_ * fair + (1.0 - alpha_) * average;
        if (scores.isEmpty() || score < bestScore) {
            bestScore = score;
        }
        scores.pushBack(MeetingScore{number, score});
    }

    DynamicList<int> winners;
    for (auto* item = scores.head(); item != nullptr; item = item->next) {
        if (item->value.score - bestScore <= kScoreTolerance) {
            winners.pushBack(item->value.number);
        }
    }

    if (winners.isEmpty()) {
        std::cout << "None\n";
        return;
    }

    for (auto* first = winners.head(); first != nullptr; first = first->next) {
        for (auto* item = first->next; item != nullptr; item = item->next) {
            if (item->value < first->value) {
                std::swap(first->value, item->value);
            }
        }

        if (first != winners.head()) {
            std::cout << ' ';
        }
        std::cout << first->value;
    }
    std::cout << '\n';
}

void Graph::setFairMode() {
    alpha_ = 1.0;
}

bool Graph::setWeightedMode(double alpha) {
    if (!(alpha >= 0.0 && alpha <= 1.0)) {
        return false;
    }

    alpha_ = alpha;
    return true;
}

void Graph::invalidateDijkstraCache() {
    ++graphVersion_;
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

Edge* Graph::findEdge(Node* from, const Node* to) {
    if (from == nullptr || to == nullptr) {
        return nullptr;
    }

    for (auto* item = from->edges.head(); item != nullptr; item = item->next) {
        if (item->value.target == to) {
            return &item->value;
        }
    }

    return nullptr;
}

bool Graph::setEdgeClosed(int a, int b, bool closed) {
    Node* first = nodes_.find(a);
    Node* second = nodes_.find(b);
    Edge* forward = findEdge(first, second);
    Edge* backward = findEdge(second, first);
    if (forward == nullptr || backward == nullptr) {
        return false;
    }

    if (forward->closed != closed || backward->closed != closed) {
        forward->closed = closed;
        backward->closed = closed;
        invalidateDijkstraCache();
    }

    return true;
}
