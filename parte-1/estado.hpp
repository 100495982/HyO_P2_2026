// estado.hpp - State of the route search problem and its operators.
#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>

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

    // Sets the graph shared by all states. It must be called before children(),
    // and the graph must outlive every state.
    static void init(const Graph& graph) {
        graph_ = &graph;
        // Scan every connection once to find the smallest and largest operator
        // cost; the bucket queue needs them to size its buckets.
        min_cost_ = std::numeric_limits<std::int64_t>::max();
        max_cost_ = 0;
        for (std::size_t id = 0; id < graph.airportCount(); ++id) {
            for (const Connection& link : graph.connectionsFrom(static_cast<int>(id))) {
                min_cost_ = std::min(min_cost_, link.distance_m);
                max_cost_ = std::max(max_cost_, link.distance_m);
            }
        }
    }

    // Access to the shared graph (used by the manager to print IATA codes).
    static const Graph& graph() { return *graph_; }

    // Smallest and largest cost of any operator, available after init().
    static std::int64_t minCost() { return min_cost_; }
    static std::int64_t maxCost() { return max_cost_; }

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
    // this function is what defines the expansion of a node which in result generates the children
    void children([[maybe_unused]] std::int64_t g, F&& callable) const {
        // Precondition: there is a connection from the current airport.
        // Postcondition: the traveller is at link.destination.
        // Cost: Haversine distance of the connection, in metres.
        for (const Connection& link : graph_->connectionsFrom(airport_)) {
            callable(link.distance_m, State{link.destination}, &link);
        }
    }

    // Two states are equal if they are at the same airport (needed by the
    // closed list and the goal test).
    bool operator==(const State& other) const = default;

private:
    // Static: one graph for the whole program instead of one per state.
    static inline const Graph* graph_ = nullptr;
    static inline std::int64_t min_cost_ = 0;
    static inline std::int64_t max_cost_ = 0;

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
