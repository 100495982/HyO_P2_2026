// grafo.hpp - Airline graph loaded from vertices.csv and edges.csv.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// An airport (vertex). Its identifier is its position in the graph.
struct Airport {
    // IATA code and coordinates (used for the part 2 heuristic).
    std::string iata;
    double latitude_deg;
    double longitude_deg;
};

// One observed flight (an edge of the time-dependent multigraph).
struct Flight {
    // origin and destination are airport ids; callsign and airline are
    // printed in part 3.
    int origin;
    int destination;
    int departure_s;          // seconds after 00:00 UTC
    int duration_s;           // arrival minus departure, in seconds
    std::int64_t distance_m;  // haversine distance, in metres
    std::string callsign;
    std::string airline;
};

// A direct link between two airports, ignoring schedules.
struct Connection {
    // Parallel flights between the same airports are merged into one
    // connection, since they all have the same distance.
    int destination;
    std::int64_t distance_m;
};

// Read-only directed graph. Airport identifiers go from 0 to airportCount() - 1.
// Flights from an airport to itself are discarded, since they can never be part
// of an optimal route.
class Graph {
public:
    // Loads vertices.csv and edges.csv from the given directory.
    // Throws std::runtime_error if a file cannot be read or is malformed.
    static Graph load(const std::filesystem::path& directory);

    // Identifier of the airport with that IATA code, if there is one.
    std::optional<int> findAirport(const std::string& iata) const;

    // Airport data by id (used to print IATA codes in the output).
    const Airport& airport(int id) const { return airports_.at(id); }

    // Every flight leaving the airport (used when schedules matter).
    const std::vector<Flight>& flightsFrom(int id) const { return flights_.at(id); }

    // One entry per distinct destination (used when only distance matters).
    const std::vector<Connection>& connectionsFrom(int id) const { return connections_.at(id); }

    // Graph size and loading statistics (for tests and the analysis).
    std::size_t airportCount() const { return airports_.size(); }
    std::size_t flightCount() const { return flight_count_; }
    std::size_t connectionCount() const { return connection_count_; }
    std::size_t discardedSelfLoops() const { return discarded_self_loops_; }

private:
    // Private constructor: a graph can only be created through load().
    Graph() = default;

    // Loading steps: airports first (to map IATA codes to ids), then flights,
    // then the distinct connections derived from the flights.    
    void loadAirports(const std::filesystem::path& file);
    void loadFlights(const std::filesystem::path& file);
    void buildConnections();

    // Members:
    // airports_    -> airports indexed by id
    // id_by_iata_  -> hash table: IATA code -> airport id
    // flights_     -> adjacency lists of flights (part 3)
    // connections_ -> adjacency lists of distinct connections (parts 1 and 2)
    // *_count_     -> totals for statistics
    std::vector<Airport> airports_;
    std::unordered_map<std::string, int> id_by_iata_;
    std::vector<std::vector<Flight>> flights_;
    std::vector<std::vector<Connection>> connections_;
    std::size_t flight_count_ = 0;
    std::size_t connection_count_ = 0;
    std::size_t discarded_self_loops_ = 0;
};
