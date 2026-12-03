// estado.hpp - State of the route search problem, its operators and heuristic.
#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <numbers>

#include "grafo.hpp"

// The traveller's situation: the airport where they currently are. The cost of
// getting there is not part of the state, so two routes ending at the same
// airport lead to the same state.
//
// A state is as small as an int, so it is passed by value.
class State {
public:
    // Description of an operator: the connection that was flown.
    using Operator = const Connection*;
    // No default constructor: a state must always name an airport.
    State() = delete;
    explicit State(int airport) : airport_(airport) {}

    // Sets the graph shared by all states. It must be called before children()
    // or h(), and the graph must outlive every state.
    static void init(const Graph& graph) { graph_ = &graph; }

    static const Graph& graph() { return *graph_; }

    int airport() const { return airport_; }
    // Goal test: the traveller is at the destination airport.
    bool goal(State target) const { return *this == target; }

    // Operators: fly from this airport to another one linked to it. For each
    // applicable operator, calls callable(cost, successor, operator), where the
    // cost is the distance in metres.
    //
    // g is the cost of reaching this state. Distances do not depend on it.
    template <class F>
        requires std::invocable<F&, std::int64_t, State, Operator>
    void children([[maybe_unused]] std::int64_t g, F&& callable) const {
        // Precondition: there is a connection from the current airport.
        // Postcondition: the traveller is at link.destination.
        // Cost: Haversine distance of the connection, in metres.
        for (const Connection& link : graph_->connectionsFrom(airport_)) {
            callable(link.distance_m, State{link.destination}, &link);
        }
    }

    // Heuristic: great-circle distance to the goal in metres, slightly reduced.
    // No sequence of flights can be shorter than the great circle, so it does
    // not overestimate.
    //
    // It must also be consistent: h(a) <= cost(a, b) + h(b). The exact distance
    // satisfies this (triangle inequality), but the costs in the file are rounded
    // to whole metres and can fall short by a fraction of a metre. The factor
    // below provides a margin of at least 4 m on the shortest connection.
    std::int64_t h(State goal) const {
        const double metres = greatCircleMetres(graph_->airport(airport_),
                                                graph_->airport(goal.airport_));
        // Round down, so the estimate never exceeds the real distance.
        return static_cast<std::int64_t>(std::floor(kHeuristicFactor * metres));
    }
    // Two states are equal if they are at the same airport (needed by the
    // closed list and the goal test).
    bool operator==(const State& other) const = default;

private:
    // Mean Earth radius used by the data set to compute the distances.
    static constexpr double kEarthRadiusMetres = 6'371'008.8;
    // Reduction factor that keeps h consistent despite distances rounded to metres.
    static constexpr double kHeuristicFactor = 0.999;

    // Haversine formula.
    static double greatCircleMetres(const Airport& from, const Airport& to) {
        constexpr double kRadians = std::numbers::pi / 180.0;
        const double sin_latitude =
            std::sin((to.latitude_deg - from.latitude_deg) * kRadians / 2);
        const double sin_longitude =
            std::sin((to.longitude_deg - from.longitude_deg) * kRadians / 2);
        // a = sin^2(dLat/2) + cos(lat1) * cos(lat2) * sin^2(dLon/2)
        // distance = 2 * R * asin(sqrt(a))
        const double a = sin_latitude * sin_latitude +
                         std::cos(from.latitude_deg * kRadians) *
                             std::cos(to.latitude_deg * kRadians) *
                             sin_longitude * sin_longitude;
        // min() guards against rounding slightly above 1 for opposite points.
        return 2 * kEarthRadiusMetres * std::asin(std::min(1.0, std::sqrt(a)));
    }

    // Static: one graph for the whole program instead of one per state.
    static inline const Graph* graph_ = nullptr;

    int airport_;  // airport identifier in the graph
};

// Hash function required to store states in unordered containers.
template <>
struct std::hash<State> {
    std::size_t operator()(State state) const noexcept {
        // Airport ids are unique integers, so hashing the id is enough.
        return std::hash<int>{}(state.airport());
    }
};
