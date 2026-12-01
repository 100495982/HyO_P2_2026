// Temporary check of the solver (not part of the submission).
// Usage: ./probar_busqueda <directory with the CSV files> [origin destination]
#include <exception>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

#include "abierta_prueba.hpp"
#include "busqueda.hpp"
#include "estado.hpp"
#include "grafo.hpp"

namespace {

State stateFor(const Graph& graph, const std::string& iata) {
    const auto id = graph.findAirport(iata);
    if (!id) throw std::runtime_error("unknown airport " + iata);
    return State{*id};
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Graph graph = Graph::load(argc > 1 ? argv[1] : ".");
        State::init(graph);

        const State start = stateFor(graph, argc > 3 ? argv[2] : "MAD");
        const State goal = stateFor(graph, argc > 3 ? argv[3] : "BTS");

        Solver<State, PriorityOpenList<State>> solver(start, goal, true);
        const auto solution = solver.solve();

        if (!solution) {
            std::cout << "no route\n";
        } else {
            // Distance in kilometres with two decimals, then the route.
            std::cout << std::fixed << std::setprecision(2)
                      << static_cast<double>(solution->cost) / 1000.0 << '\n';
            const char* separator = "";
            for (const Node<State>& node : solution->path) {
                std::cout << separator << graph.airport(node.state().airport()).iata;
                separator = " - ";
            }
            std::cout << '\n';
        }
        std::cout << "expanded:  " << solver.expanded() << '\n'
                  << "generated: " << solver.generated() << '\n'
                  << "time:      " << std::setprecision(6) << solver.seconds() << " s\n";
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
