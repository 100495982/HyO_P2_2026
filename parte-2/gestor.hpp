// gestor.hpp - Manager of part 2: reads the problem, solves it and reports the
// solution.
//
// Input file:  the IATA code of the origin airport and then that of the
//              destination, one per line.
// Output:      the total distance in kilometres and then the route, both shown
//              on the screen and written to the output file.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

#include "abierta.hpp"
#include "busqueda.hpp"
#include "estado.hpp"
#include "grafo.hpp"
// Manager: connects the input file, the graph, the search and the output.
class Manager {
public:
    // data_directory is where vertices.csv and edges.csv are.
    Manager(const std::filesystem::path& input_file,
            const std::filesystem::path& output_file,
            const std::filesystem::path& data_directory)
        : input_file_(input_file),
          output_file_(output_file),
          data_directory_(data_directory) {}

    // Solves the problem in the input file with the A* algorithm.
    // Throws std::runtime_error if a file or an airport code is not valid.
    void run() {
        readInput();
        // Load the airport graph and share it with every state.
        const Graph graph = Graph::load(data_directory_);
        State::init(graph);
        // A* (brute_force = false, so h comes from State) with the merge open
        // list. Unlike part 1, the list needs no cost bounds, so the default
        // MergeOpenList is used.
        constexpr bool BruteForce = false;  // use the heuristic
        Solver<State, MergeOpenList<State>> solver(
            stateOf(graph, origin_), stateOf(graph, destination_), BruteForce);
        const std::optional<Solution<State>> solution = solver.solve();
        // Print the solution on screen and write it to the output file.
        report(describe(graph, solution));

        // Search statistics for the analysis. They are shown only on request, on
        // the standard error stream, so that the required output stays clean.
        if (std::getenv("SOL_STATS") != nullptr) {
            std::cerr << "expanded: " << solver.expanded() << '\n'
                      << "generated: " << solver.generated() << '\n'
                      << "search time (s): " << solver.seconds() << '\n';
        }
    }

private:
    // Reads the origin and destination IATA codes; rejects missing or extra data.
    void readInput() {
        std::ifstream input(input_file_);
        if (not input) {
            throw std::runtime_error("cannot open input file " + input_file_.string());
        }
        std::string extra;
        if (not (input >> origin_ >> destination_) || (input >> extra)) {
            throw std::runtime_error(input_file_.string() +
                                     ": expected two airport codes, one per line");
        }
    }
    // Converts an IATA code into the state of that airport.
    static State stateOf(const Graph& graph, const std::string& iata) {
        const std::optional<int> airport = graph.findAirport(iata);
        if (not airport) throw std::runtime_error("unknown airport: " + iata);
        return State{*airport};
    }

    // Text of the solution, in the format of the output file.
    static std::string describe(const Graph& graph,
                                const std::optional<Solution<State>>& solution) {
        if (not solution) return "No route found\n";

        // Metres to kilometres rounded to two decimals, using only integers.
        const std::int64_t hundredths = (solution->cost + 5) / 10;
        std::ostringstream text;
        text << hundredths / 100 << '.' << std::setw(2) << std::setfill('0')
             << hundredths % 100 << '\n';
        // Route: IATA codes from origin to destination, separated by " - ".
        const char* separator = "";
        for (const Node<State>& node : solution->path) {
            text << separator << graph.airport(node.state().airport()).iata;
            separator = " - ";
        }
        text << '\n';
        return text.str();
    }
    // Writes the text to the output file first, then shows it on screen.
    void report(const std::string& text) const {
        std::ofstream output(output_file_);
        output << text << std::flush;
        if (not output) {
            throw std::runtime_error("cannot write output file " + output_file_.string());
        }
        std::cout << text;
    }
    // Members: paths given by the script, and the airports read from the input.
    std::filesystem::path input_file_;
    std::filesystem::path output_file_;
    std::filesystem::path data_directory_;
    std::string origin_;
    std::string destination_;
};
