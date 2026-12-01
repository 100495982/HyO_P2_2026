// Temporary check of state, node and closed list (not part of the submission).
// Usage: ./probar_estructuras <directory with the CSV files>
#include <algorithm>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "cerrada.hpp"
#include "estado.hpp"
#include "grafo.hpp"
#include "nodo.hpp"

namespace {

int failures = 0;

void check(bool passed, const std::string& description) {
    std::cout << (passed ? "ok    " : "FAIL  ") << description << '\n';
    if (!passed) ++failures;
}

// Expands the parent and returns the child node that reaches the target state.
Node<State> childOf(const Node<State>& parent, std::size_t parent_index, State target) {
    std::vector<Node<State>> found;
    parent.state().children(parent.g(), [&](std::int64_t cost, State next, State::Operator op) {
        if (next == target) found.emplace_back(next, parent.g() + cost, 0, parent_index, op);
    });
    if (found.empty()) throw std::runtime_error("expected connection is missing");
    return found.front();
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Graph graph = Graph::load(argc > 1 ? argv[1] : ".");
        State::init(graph);

        const State mad{graph.findAirport("MAD").value()};
        const State tls{graph.findAirport("TLS").value()};
        const State bts{graph.findAirport("BTS").value()};

        check(mad == State{mad.airport()} && !(mad == tls), "states compare by airport");
        check(mad.goal(mad) && !mad.goal(bts), "goal test");

        std::size_t generated = 0;
        bool consistent = true;
        mad.children(0, [&](std::int64_t cost, State next, State::Operator op) {
            ++generated;
            consistent = consistent && cost > 0 && cost == op->distance_m &&
                         next.airport() == op->destination && !(next == mad);
        });
        check(generated == graph.connectionsFrom(mad.airport()).size() && generated > 0,
              "one child per destination of MAD (" + std::to_string(generated) + ")");
        check(consistent, "each child matches its connection");

        const Node<State> start(mad);
        check(start.g() == 0 && start.parent() == Node<State>::kNoParent &&
                  start.applied() == nullptr,
              "the start node has no parent");
        check(Node<State>(mad, 5, 7).f() == 12, "f = g + h");

        ClosedList<State> closed(graph.airportCount());
        check(closed.size() == 0 && closed.find(mad) == ClosedList<State>::npos,
              "closed list starts empty");

        const std::size_t first = closed.insert(start);
        const std::size_t second = closed.insert(childOf(closed[first], first, tls));
        const std::size_t third = closed.insert(childOf(closed[second], second, bts));
        check(first == 0 && second == 1 && third == 2, "indices are consecutive");
        check(closed.find(tls) == second && closed[second].state() == tls,
              "a closed state can be found");
        check(closed.insert(Node<State>(tls, 1)) == second && closed.size() == 3 &&
                  closed[second].g() > 1,
              "a repeated state keeps the first node");

        bool thrown = false;
        try {
            closed[ClosedList<State>::npos];
        } catch (const std::out_of_range&) {
            thrown = true;
        }
        check(thrown, "an unused index throws");

        // Follow the back pointers from the last node to the start.
        std::vector<std::string> route;
        for (std::size_t i = third; i != Node<State>::kNoParent; i = closed[i].parent()) {
            route.push_back(graph.airport(closed[i].state().airport()).iata);
        }
        std::reverse(route.begin(), route.end());
        check(route == std::vector<std::string>{"MAD", "TLS", "BTS"},
              "back pointers rebuild MAD - TLS - BTS");
        check(closed[third].g() == 1860330, "its cost is 1860330 m");
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return failures == 0 ? 0 : 1;
}
