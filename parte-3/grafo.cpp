// grafo.cpp - Regular-expression loader for the airline graph.
//
// Each CSV file is read whole into one string. A regular expression then matches
// the leading columns of one record at a time, anchored at the start of its line,
// so no line can be skipped without being noticed. Columns after the last one
// needed are not examined, which makes loading considerably faster.
#include "grafo.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <regex>
#include <stdexcept>

namespace {

// One CSV field: either quoted (may contain commas and doubled quotes) or plain.
const std::string kField = R"re((?:"(?:[^"\r\n]|"")*"|[^,"\r\n]*))re";
const std::string kNumber = R"re((-?[0-9]+(?:\.[0-9]+)?(?:[eE][-+]?[0-9]+)?))re";
const std::string kIata = "([A-Z0-9]{3})";
// ISO 8601 UTC timestamp; only hours, minutes and seconds are captured.
const std::string kTime =
    "[0-9]{4}-[0-9]{2}-[0-9]{2}T([0-2][0-9]):([0-5][0-9]):([0-5][0-9])Z";

constexpr int kSecondsPerDay = 24 * 60 * 60;

// Joins the leading columns of a record. The lookahead requires the last of them
// to be complete: followed by another column or by the end of the line.
std::regex recordPattern(const std::vector<std::string>& columns) {
    std::string pattern;
    for (const std::string& column : columns) {
        if (!pattern.empty()) pattern += ',';
        pattern += column;
    }
    pattern += R"re((?=[,\r\n]|$))re";
    return std::regex(pattern);
}

std::string readFile(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary);
    if (!input) throw std::runtime_error("cannot open " + file.string());
    return std::string(std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>());
}

std::runtime_error parseError(const std::filesystem::path& file, std::size_t line,
                              const std::string& reason) {
    return std::runtime_error(file.string() + ":" + std::to_string(line) + ": " + reason);
}

// Calls onRecord(match, line) for every data line. The header must start with
// expected_header, which guarantees that the columns are in the assumed order.
template <class OnRecord>
void forEachRecord(const std::filesystem::path& file, const std::string& expected_header,
                   const std::regex& record, OnRecord onRecord) {
    const std::string text = readFile(file);
    const std::size_t header_end = text.find('\n');
    if (!text.starts_with(expected_header) || header_end == std::string::npos) {
        throw parseError(file, 1, "unexpected header");
    }

    auto cursor = text.cbegin() + header_end + 1;
    std::smatch match;
    for (std::size_t line = 2; cursor != text.cend(); ++line) {
        if (*cursor == '\n' || *cursor == '\r') {  // blank line
            if (*cursor == '\r') --line;           // count "\r\n" only once
            ++cursor;
            continue;
        }
        if (!std::regex_search(cursor, text.cend(), match, record,
                               std::regex_constants::match_continuous)) {
            throw parseError(file, line, "malformed record");
        }
        onRecord(match, line);
        cursor = std::find(match[0].second, text.cend(), '\n');
        if (cursor != text.cend()) ++cursor;
    }
}

// Removes the surrounding quotes of a quoted field and undoubles inner quotes.
std::string unquote(const std::string& field) {
    if (field.size() < 2 || field.front() != '"') return field;
    std::string value;
    for (std::size_t i = 1; i + 1 < field.size(); ++i) {
        value += field[i];
        if (field[i] == '"') ++i;
    }
    return value;
}

// Seconds after midnight from three consecutive capture groups (HH, MM, SS).
int secondsOfDay(const std::smatch& match, std::size_t first_group) {
    return std::stoi(match[first_group].str()) * 3600 +
           std::stoi(match[first_group + 1].str()) * 60 +
           std::stoi(match[first_group + 2].str());
}

}  // namespace

Graph Graph::load(const std::filesystem::path& directory) {
    Graph graph;
    graph.loadAirports(directory / "vertices.csv");
    graph.loadFlights(directory / "edges.csv");
    graph.buildConnections();
    return graph;
}

std::optional<int> Graph::findAirport(const std::string& iata) const {
    const auto found = id_by_iata_.find(iata);
    if (found == id_by_iata_.end()) return std::nullopt;
    return found->second;
}

void Graph::loadAirports(const std::filesystem::path& file) {
    // Note the column order: longitude comes before latitude.
    const std::regex record = recordPattern({kIata, kNumber, kNumber});

    forEachRecord(file, "acronym,longitude_deg,latitude_deg,", record,
                  [&](const std::smatch& match, std::size_t line) {
        Airport airport{match[1].str(), std::stod(match[3].str()), std::stod(match[2].str())};
        const int id = static_cast<int>(airports_.size());
        if (!id_by_iata_.emplace(airport.iata, id).second) {
            throw parseError(file, line, "repeated airport " + airport.iata);
        }
        airports_.push_back(airport);
    });

    flights_.resize(airports_.size());
    connections_.resize(airports_.size());
}

void Graph::loadFlights(const std::filesystem::path& file) {
    const std::string skipped = kField;
    const std::string captured = "(" + kField + ")";
    const std::regex record = recordPattern({
        kIata,     // origin
        kIata,     // destination
        skipped,   // flight_edge_id
        kTime,     // departure_time_utc
        kTime,     // arrival_time_utc
        skipped,   // duration_min (rounded, so it is derived from the times)
        kNumber,   // haversine_km
        captured,  // airline_name
        skipped,   // airline_iata
        skipped,   // airline_icao
        skipped,   // airline_country
        skipped,   // airline_active_openflights
        skipped,   // flight_number
        captured,  // callsign
    });
    const std::string header =
        "origin,destination,flight_edge_id,departure_time_utc,arrival_time_utc,"
        "duration_min,haversine_km,airline_name,airline_iata,airline_icao,"
        "airline_country,airline_active_openflights,flight_number,callsign,";

    forEachRecord(file, header, record, [&](const std::smatch& match, std::size_t line) {
        const auto origin = findAirport(match[1].str());
        const auto destination = findAirport(match[2].str());
        if (!origin || !destination) throw parseError(file, line, "unknown airport");
        if (*origin == *destination) {
            ++discarded_self_loops_;
            return;
        }

        const int departure = secondsOfDay(match, 3);
        const int arrival = secondsOfDay(match, 6);
        // Every flight lasts under 24 h, so the modulo handles midnight.
        const int duration = (arrival - departure + kSecondsPerDay) % kSecondsPerDay;
        // The file has at most three decimals, so whole metres are exact.
        const std::int64_t distance = std::llround(std::stod(match[9].str()) * 1000.0);
        if (duration <= 0 || distance <= 0) {
            throw parseError(file, line, "duration and distance must be positive");
        }

        flights_[*origin].push_back({*origin, *destination, departure, duration, distance,
                                     unquote(match[11].str()), unquote(match[10].str())});
        ++flight_count_;
    });
}

void Graph::buildConnections() {
    for (std::size_t id = 0; id < flights_.size(); ++id) {
        std::vector<Connection>& links = connections_[id];
        for (const Flight& flight : flights_[id]) {
            links.push_back({flight.destination, flight.distance_m});
        }
        // Sort by destination and then distance, and keep the first of each.
        std::sort(links.begin(), links.end(), [](const Connection& a, const Connection& b) {
            if (a.destination != b.destination) return a.destination < b.destination;
            return a.distance_m < b.distance_m;
        });
        const auto last = std::unique(links.begin(), links.end(),
                                      [](const Connection& a, const Connection& b) {
                                          return a.destination == b.destination;
                                      });
        links.erase(last, links.end());
        connection_count_ += links.size();
    }
}
