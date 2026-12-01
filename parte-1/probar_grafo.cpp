// Temporary check of the loader (not part of the submission).
// Usage: ./probar_grafo <directory with the CSV files> [IATA]
#include <chrono>
#include <exception>
#include <iostream>

#include "grafo.hpp"

int main(int argc, char** argv) {
    try {
        const auto start = std::chrono::steady_clock::now();
        const Graph graph = Graph::load(argc > 1 ? argv[1] : ".");
        const std::chrono::duration<double, std::milli> elapsed =
            std::chrono::steady_clock::now() - start;

        std::cout << "airports:    " << graph.airportCount() << '\n'
                  << "flights:     " << graph.flightCount() << '\n'
                  << "self-loops:  " << graph.discardedSelfLoops() << " (discarded)\n"
                  << "connections: " << graph.connectionCount() << '\n'
                  << "load time:   " << elapsed.count() << " ms\n";

        if (const auto id = graph.findAirport(argc > 2 ? argv[2] : "KSC")) {
            for (const Flight& f : graph.flightsFrom(*id)) {
                std::cout << graph.airport(f.origin).iata << " - "
                          << graph.airport(f.destination).iata << ' ' << f.airline << ' '
                          << f.callsign << " departs_s=" << f.departure_s
                          << " duration_s=" << f.duration_s
                          << " distance_m=" << f.distance_m << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
