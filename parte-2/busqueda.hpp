// busqueda.hpp - Best-first search for one optimal path.
//
// Nodes are expanded in increasing order of f = g + h. With brute_force, h is
// always 0 and the search is Dijkstra's algorithm; otherwise it is A*.
//
// State must provide goal(State), children(g, callable), the type Operator,
// operator== and a std::hash specialisation. For A* it must also provide
// h(State goal), a consistent estimate of the cost to the goal. All operator
// costs must be non-negative.
#pragma once

#include <algorithm>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

#include "cerrada.hpp"
#include "nodo.hpp"

// What the solver needs from an open list. pop() removes and returns a node that
// is safe to expand next: one with the lowest f, or another one whose state is
// already known to have no cheaper path.
template <class Open, class State>
concept OpenListFor = requires(Open open, const Open& read_only,
                               const std::vector<Node<State>>& nodes) {
    open.insert(nodes);
    { open.pop() } -> std::same_as<Node<State>>;
    { read_only.empty() } -> std::same_as<bool>;
    open.clear();
};

// States that can estimate the remaining cost to a goal.
template <class State>
concept HasHeuristic = requires(State state, State goal) {
    { state.h(goal) } -> std::convertible_to<std::int64_t>;
};

// An optimal path: its nodes from the start to the goal, and its total cost.
template <class State>
struct Solution {
    std::int64_t cost;
    std::vector<Node<State>> path;
};
// Solver: generic best-first search engine. The same class runs Dijkstra
// (brute_force = true, h = 0) and A* (brute_force = false, h from State).
// The problem data lives in its members, so solve() takes no arguments.
template <class State, class Open>
    requires OpenListFor<Open, State>
class Solver {
public:
    // open is an empty open list, already configured if it needs to be.
    // Throws std::invalid_argument if heuristic search is requested for a state
    // without a heuristic.
    Solver(State start, State goal, bool brute_force, const Open& open = Open{})
        : start_(start), goal_(goal), brute_force_(brute_force), open_(open) {
        // A* needs h(); fail early if the state does not provide one.
        if (not brute_force_ && not HasHeuristic<State>) {
            throw std::invalid_argument("this state has no heuristic");
        }
    }

    // Returns an optimal path from the start to the goal, or nothing if the goal
    // cannot be reached.
    std::optional<Solution<State>> solve() {
        // Only the search is timed; loading the graph is not included.
        const auto begin = std::chrono::steady_clock::now();
        std::optional<Solution<State>> solution = search();
        seconds_ = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin)
                       .count();
        return solution;
    }

    // Statistics of the last call to solve().
    std::size_t expanded() const { return expanded_; }    // nodes expanded
    std::size_t generated() const { return generated_; }  // successors generated
    double seconds() const { return seconds_; }           // elapsed time

private:
    // Main search loop: pop the best node, close it, test the goal, expand it.
    std::optional<Solution<State>> search() {
        // Reset the lists and counters so solve() can be called more than once.
        open_.clear();
        closed_ = ClosedList<State>();
        expanded_ = 0;
        generated_ = 0;

        // The start node has g = 0 and no parent; it is the first node in open.
        // The same vector is reused later for each batch of successors.
        std::vector<Node<State>> successors{Node<State>(start_, 0, heuristic(start_))};
        open_.insert(successors);

        // If open runs out before the goal is popped, the goal is unreachable.
        while (not open_.empty()) {
            const Node<State> node = open_.pop();

            // The open list may return a state more than once. The first node
            // popped for it is the cheapest, so later ones are discarded.
            if (closed_.find(node.state()) != ClosedList<State>::npos) continue;
            // Close the node; its index in the closed list acts as a back pointer
            // for its children.
            const std::size_t index = closed_.insert(node);

            // The goal is tested now, not when it is generated: only a popped
            // node is guaranteed to have been reached by an optimal path.
            if (node.state().goal(goal_)) return pathTo(index);

            // Expand the node: generate every successor through children().
            ++expanded_;
            successors.clear();
            node.state().children(
                node.g(),
                [&](std::int64_t cost, State next, typename State::Operator applied) {
                    ++generated_;
                    // Successors whose state is already closed have an optimal
                    // path already, so they are not added to open.
                    if (closed_.find(next) != ClosedList<State>::npos) return;
                    // New node: g = parent's g + operator cost, parent = index.
                    successors.emplace_back(next, node.g() + cost, heuristic(next),
                                            index, applied);
                });
            // All successors are inserted in open as one batch.
            open_.insert(successors);
        }
        return std::nullopt;
    }

    // Returns h(state) for A*, or 0 for Dijkstra or states without a heuristic.
    std::int64_t heuristic(State state) const {
        if constexpr (HasHeuristic<State>) {
            if (not brute_force_) return state.h(goal_);
        }
        return 0;
    }

    // Follows the back pointers from the closed node at that index to the start.
    Solution<State> pathTo(std::size_t index) const {
        Solution<State> solution{closed_[index].g(), {}};
        for (std::size_t i = index; i != Node<State>::NoParent; i = closed_[i].parent()) {
            solution.path.push_back(closed_[i]);
        }
        // The path was built from goal to start, so reverse it.        
        std::reverse(solution.path.begin(), solution.path.end());
        return solution;
    }

    // Members:
    // start_, goal_ -> initial and goal states of the problem
    // brute_force_  -> true for Dijkstra (h = 0), false for A*
    // open_         -> open list (bucket queue in parts 1 and 3, merge list in part 2)
    // closed_       -> closed list: expanded nodes, indexed for path reconstruction
    // expanded_, generated_, seconds_ -> statistics for the analysis
    State start_;
    State goal_;
    bool brute_force_;
    Open open_;
    ClosedList<State> closed_;
    std::size_t expanded_ = 0;
    std::size_t generated_ = 0;
    double seconds_ = 0.0;
};
