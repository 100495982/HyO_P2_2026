// Temporary check of part 2 (not part of the submission).
// Usage: ./probar_parte2 <directory with the CSV files> [number of pairs]
//
// It checks that the heuristic is consistent for every goal, and compares A* with
// Dijkstra (h = 0) using the same open list.
#include <exception>
#include <iostream>
#include <random>
#include <string>

#include "abierta.hpp"
#include "busqueda.hpp"
#include "estado.hpp"
#include "grafo.hpp"

int main(int argc, char** argv) {
    try {
        const Graph graph = Graph::load(argc > 1 ? argv[1] : ".");
        State::init(graph);
        const int airports = static_cast<int>(graph.airportCount());
        int failures = 0;

        long long violations = 0;
        for (int target = 0; target < airports; ++target) {
            const State goal{target};
            if (goal.h(goal) != 0) ++violations;
            for (int origin = 0; origin < airports; ++origin) {
                const State state{origin};
                const std::int64_t estimate = state.h(goal);
                state.children(0, [&](std::int64_t cost, State next, State::Operator) {
                    if (estimate > cost + next.h(goal)) ++violations;
                });
            }
        }
        std::cout << (violations == 0 ? "ok    " : "FAIL  ")
                  << "heuristic consistent for every goal (" << violations
                  << " violations)\n";
        if (violations != 0) ++failures;

        const int pairs = argc > 2 ? std::stoi(argv[2]) : 5000;
        std::mt19937 random(2026);
        int different = 0;
        double seconds[2] = {0, 0};
        std::size_t expanded[2] = {0, 0};
        std::size_t generated[2] = {0, 0};
        for (int i = 0; i < pairs; ++i) {
            const State start{static_cast<int>(random() % static_cast<unsigned>(airports))};
            const State goal{static_cast<int>(random() % static_cast<unsigned>(airports))};
            std::int64_t cost[2] = {-1, -1};
            for (const bool brute_force : {false, true}) {
                Solver<State, MergeOpenList<State>> solver(start, goal, brute_force);
                const auto solution = solver.solve();
                if (solution) cost[brute_force] = solution->cost;
                seconds[brute_force] += solver.seconds();
                expanded[brute_force] += solver.expanded();
                generated[brute_force] += solver.generated();
            }
            if (cost[0] != cost[1]) ++different;
        }
        std::cout << (different == 0 ? "ok    " : "FAIL  ") << pairs
                  << " random pairs, A* and Dijkstra give the same costs\n";
        if (different != 0) ++failures;

        std::cout << "                  A*   Dijkstra\n"
                  << "mean expanded:    " << static_cast<double>(expanded[0]) / pairs
                  << "   " << static_cast<double>(expanded[1]) / pairs << '\n'
                  << "mean generated:   " << static_cast<double>(generated[0]) / pairs
                  << "   " << static_cast<double>(generated[1]) / pairs << '\n'
                  << "mean time (us):   " << 1e6 * seconds[0] / pairs << "   "
                  << 1e6 * seconds[1] / pairs << '\n';
        return failures == 0 ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
