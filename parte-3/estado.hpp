// estado.hpp - State of the travel time problem and its operators.
#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>

#include "grafo.hpp"

// The traveller's situation: the airport where they currently are. The time is
// not part of the state: it is the cost g of the node, measured in seconds from
// the start of the trip. Arriving earlier at an airport is never worse, since
// every flight that can be taken after a later arrival can also be taken after an
// earlier one. Two routes ending at the same airport therefore lead to the same
// state, and only the earlier one matters.
//
// A state is as small as an int, so it is passed by value.
class State {
public:
    static constexpr std::int64_t kSecondsPerDay = 24 * 60 * 60;

    // Description of an operator: the flight that was taken.
    using Operator = const Flight*;

    State() = delete;
    explicit State(int airport) : airport_(airport) {}

    // Sets the data shared by all states. It must be called before children(),
    // and the graph must outlive every state.
    //   start_s: time of day the trip starts, in seconds after 00:00 UTC
    //   slack_s: minimum time between an arrival and the next departure
    static void init(const Graph& graph, std::int64_t start_s, std::int64_t slack_s) {
        graph_ = &graph;
        start_s_ = start_s;
        slack_s_ = slack_s;

        std::int64_t shortest = std::numeric_limits<std::int64_t>::max();
        std::int64_t longest = 0;
        for (std::size_t id = 0; id < graph.airportCount(); ++id) {
            for (const Flight& flight : graph.flightsFrom(static_cast<int>(id))) {
                shortest = std::min<std::int64_t>(shortest, flight.duration_s);
                longest = std::max<std::int64_t>(longest, flight.duration_s);
            }
        }
        // An operator costs at least the duration of its flight. At most it adds
        // the slack and a wait of less than a day.
        min_cost_ = shortest;
        max_cost_ = slack_s + kSecondsPerDay - 1 + longest;
    }

    static const Graph& graph() { return *graph_; }

    // Smallest and largest cost of any operator, available after init().
    static std::int64_t minCost() { return min_cost_; }
    static std::int64_t maxCost() { return max_cost_; }

    int airport() const { return airport_; }

    bool goal(State target) const { return *this == target; }

    // Operators: take a flight that leaves this airport. For each of them, calls
    // callable(cost, successor, operator), where the cost is the time in seconds
    // from the moment the traveller arrived here until the flight lands. It adds:
    //   - the slack, except at the start, where there is no previous flight;
    //   - the wait until the next departure of the flight, which repeats daily;
    //   - the duration of the flight.
    //
    // g is the time elapsed since the start of the trip. It is 0 only at the
    // start node, since every operator costs more than 0.
    template <class F>
        requires std::invocable<F&, std::int64_t, State, Operator>
    void children(std::int64_t g, F&& callable) const {
        const std::int64_t slack = g > 0 ? slack_s_ : 0;
        const std::int64_t ready = start_s_ + g + slack;  // earliest departure
        for (const Flight& flight : graph_->flightsFrom(airport_)) {
            // Seconds until the flight leaves, between 0 and a day minus one.
            const std::int64_t wait =
                ((flight.departure_s - ready) % kSecondsPerDay + kSecondsPerDay) %
                kSecondsPerDay;
            callable(slack + wait + flight.duration_s, State{flight.destination}, &flight);
        }
    }

    bool operator==(const State& other) const = default;

private:
    // Static: one graph and one schedule for the whole program.
    static inline const Graph* graph_ = nullptr;
    static inline std::int64_t start_s_ = 0;
    static inline std::int64_t slack_s_ = 0;
    static inline std::int64_t min_cost_ = 0;
    static inline std::int64_t max_cost_ = 0;

    int airport_;  // airport identifier in the graph
};

// Hash function required to store states in unordered containers.
template <>
struct std::hash<State> {
    std::size_t operator()(State state) const noexcept {
        return std::hash<int>{}(state.airport());
    }
};
