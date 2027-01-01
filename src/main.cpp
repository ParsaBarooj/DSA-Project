#include <iostream>
#include <sstream>
#include <string>

#include "Graph.hpp"

// Input:
//   <node count> <edge count>
//   <node numbers>
//   <u> <v> <cost>        (one line per street)
//
// Commands: test | join <node> | left <node> |
//           update <u> <v> <cost> | close <u> <v> | open <u> <v> |
//           add <u> <v> <cost> | remove <u> <v> |
//           mode fair | mode weighted <a> | exit
//
// Do not print prompt characters.

template <typename Number>
bool readNumber(std::istringstream& input, Number& value) {
    std::string token;
    if (!(input >> token)) {
        return false;
    }

    std::istringstream number(token);
    return (number >> value) && number.eof();
}

bool atEnd(std::istringstream& input) {
    return (input >> std::ws).eof();
}

bool readGraph(Graph& graph) {
    std::string line;
    if (!std::getline(std::cin, line)) {
        return false;
    }

    std::istringstream counts(line);
    int nodeCount = 0;
    int edgeCount = 0;
    if (!readNumber(counts, nodeCount) || !readNumber(counts, edgeCount) ||
        !atEnd(counts) || nodeCount < 0 || edgeCount < 0) {
        return false;
    }

    if (!std::getline(std::cin, line)) {
        return false;
    }

    std::istringstream nodes(line);
    for (int i = 0; i < nodeCount; ++i) {
        int number = 0;
        if (!readNumber(nodes, number) || !graph.addNode(number)) {
            return false;
        }
    }
    if (!atEnd(nodes)) {
        return false;
    }

    for (int i = 0; i < edgeCount; ++i) {
        if (!std::getline(std::cin, line)) {
            return false;
        }

        std::istringstream edge(line);
        int from = 0;
        int to = 0;
        int cost = 0;
        if (!readNumber(edge, from) || !readNumber(edge, to) ||
            !readNumber(edge, cost) || !atEnd(edge) ||
            !graph.addEdge(from, to, cost)) {
            return false;
        }
    }

    return true;
}

int main() {
    Graph graph;
    if (!readGraph(graph)) {
        std::cerr << "Invalid initial graph\n";
        return 1;
    }

    DynamicList<int> participants;
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream input(line);
        std::string command;
        if (!(input >> command)) {
            continue;
        }

        if (command == "exit" || command == "test") {
            if (!atEnd(input)) {
                std::cerr << "Invalid command\n";
                continue;
            }
            if (command == "exit") {
                break;
            }
            graph.printDfsOrder();
            continue;
        }

        const bool membershipCommand = command == "join" || command == "left";
        bool valid = false;
        
        if (membershipCommand) {
            int node = 0;
            if (readNumber(input, node) && atEnd(input) && graph.hasNode(node)) {
                if (command == "join") {
                    participants.pushBack(node);
                    valid = true;
                } else {
                    valid = participants.removeFirstIf([node](int origin) {
                        return origin == node;
                    });
                }
            }
        } else if (command == "mode") {
            std::string mode;
            if (input >> mode) {
                if (mode == "fair" && atEnd(input)) {
                    graph.setFairMode();
                    valid = true;
                } else if (mode == "weighted") {
                    double alpha = 0.0;
                    if (readNumber(input, alpha) && atEnd(input)) {
                        valid = graph.setWeightedMode(alpha);
                    }
                }
            }
        } else if (command == "add" || command == "update") {
            int from = 0;
            int to = 0;
            int cost = 0;
            if (readNumber(input, from) && readNumber(input, to) &&
                readNumber(input, cost) && atEnd(input)) {
                if (command == "add") {
                    valid = graph.addEdge(from, to, cost);
                } else {
                    valid = graph.updateEdge(from, to, cost);
                }
            }
        } else if (command == "open" || command == "close" || command == "remove") {
            int from = 0;
            int to = 0;
            if (readNumber(input, from) && readNumber(input, to) && atEnd(input)) {
                if (command == "open") {
                    valid = graph.openEdge(from, to);
                } else if (command == "close") {
                    valid = graph.closeEdge(from, to);
                } else {
                    valid = graph.removeEdge(from, to);
                }
            }
        }

        if (!valid) {
            std::cerr << "Invalid command\n";
        } else if (membershipCommand || !participants.isEmpty()) {
            graph.printFairMeetingNodes(participants);
        }
    }

    return 0;
}