// gestor.hpp - Manager of part 3: reads the problem, solves it and reports the
// solution.
//
// Input file:  four lines: the IATA code of the origin airport, that of the
//              destination, the start time as HH:MM (UTC) and the minimum time
//              between flights in minutes.
// Output:      one line per flight, shown on the screen and written to the output
//              file:  origin - destination airline callsign departure - arrival
#pragma once

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <regex>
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

    // Solves the problem in the input file with Dijkstra's algorithm.
    // Throws std::runtime_error if a file or a value is not valid.
    void run() {
        readInput();
        // Load the graph and share it with every state, together with the start
        // time and the slack, which the operators need to compute their cost.
        const Graph graph = Graph::load(data_directory_);
        State::init(graph, start_s_, slack_s_);
        // Bucket queue sized with the cost bounds (in seconds), then Dijkstra
        // (brute_force = true) from origin to destination, as in part 1.
        const BucketOpenList<State> open(State::minCost(), State::maxCost());
        Solver<State, BucketOpenList<State>> solver(
            stateOf(graph, origin_), stateOf(graph, destination_), true, open);
        const std::optional<Solution<State>> solution = solver.solve();
        // Print the flights on screen and write them to the output file.
        report(describe(graph, solution));

        // Search statistics for the analysis. They are shown only on request, on
        // the standard error stream, so that the required output stays clean.
        if (std::getenv("SOL_STATS") != nullptr) {
            std::cerr << "expanded: " << solver.expanded() << '\n'
                      << "generated: " << solver.generated() << '\n'
                      << "search time (s): " << solver.seconds() << '\n';
            if (solution) {
                std::cerr << "travel time (min): " << solution->cost / 60.0 << '\n';
            }
        }
    }

private:
    // Reads origin, destination, start time and slack; rejects bad or extra data.
    void readInput() {
        std::ifstream input(input_file_);
        if (not input) {
            throw std::runtime_error("cannot open input file " + input_file_.string());
        }
        std::string start, slack, extra;
        if (not (input >> origin_ >> destination_ >> start >> slack) || (input >> extra)) {
            throw std::runtime_error(input_file_.string() +
                                     ": expected origin, destination, HH:MM and minutes, "
                                     "one per line");
        }
        // Start time: HH:MM between 00:00 and 23:59, converted to seconds.
        std::smatch time;
        if (not std::regex_match(start, time, std::regex("([01][0-9]|2[0-3]):([0-5][0-9])"))) {
            throw std::runtime_error("invalid start time (expected HH:MM): " + start);
        }
        start_s_ = std::stoll(time[1].str()) * 3600 + std::stoll(time[2].str()) * 60;
        // Slack: a non-negative whole number of minutes, converted to seconds.
        if (not std::regex_match(slack, std::regex("[0-9]{1,6}"))) {
            throw std::runtime_error("invalid slack (expected whole minutes): " + slack);
        }
        slack_s_ = std::stoll(slack) * 60;
    }
    // Converts an IATA code into the state of that airport.
    static State stateOf(const Graph& graph, const std::string& iata) {
        const std::optional<int> airport = graph.findAirport(iata);
        if (not airport) throw std::runtime_error("unknown airport: " + iata);
        return State{*airport};
    }

    // HH:MM of a time of day in seconds. Seconds are dropped, not rounded.
    static std::string clock(std::int64_t seconds) {
        const std::int64_t minutes = (seconds % State::SecondsPerDay) / 60;
        std::ostringstream text;
        text << std::setfill('0') << std::setw(2) << minutes / 60 << ':' << std::setw(2)
             << minutes % 60;
        return text.str();
    }

    // Text of the solution, in the format of the output file.
    static std::string describe(const Graph& graph,
                                const std::optional<Solution<State>>& solution) {
        if (not solution) return "No route found\n";

        // The first node is the start, which was reached by no flight.
        std::ostringstream text;
        for (std::size_t i = 1; i < solution->path.size(); ++i) {
            // Each node stores the flight that reached it; print origin,
            // destination, airline, callsign, departure and arrival times.
            const Flight& flight = *solution->path[i].applied();
            text << graph.airport(flight.origin).iata << " - "
                 << graph.airport(flight.destination).iata << ' ' << flight.airline << ' '
                 << flight.callsign << ' ' << clock(flight.departure_s) << " - "
                 << clock(flight.departure_s + flight.duration_s) << '\n';
        }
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
    // Members: paths given by the script, and the data read from the input.
    std::filesystem::path input_file_;
    std::filesystem::path output_file_;
    std::filesystem::path data_directory_;
    std::string origin_;
    std::string destination_;
    std::int64_t start_s_ = 0;  // start time, in seconds after 00:00 UTC
    std::int64_t slack_s_ = 0;  // minimum time between flights, in seconds
};
