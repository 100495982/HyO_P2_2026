// nodo.hpp - Search node: a state plus what the search knows about it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

// A node has a state, the cost g of the path that reached it, the heuristic
// estimate h of the remaining cost, a back pointer to its parent and the
// operator that generated it. State must define the type State::Operator.
template <class State>
class Node {
public:
    using Operator = typename State::Operator;

    // Back pointer of the start node, which has no parent.
    static constexpr std::size_t kNoParent = std::numeric_limits<std::size_t>::max();

    // parent is the index of the parent node in the closed list.
    explicit Node(State state, std::int64_t g = 0, std::int64_t h = 0,
                  std::size_t parent = kNoParent, Operator applied = Operator{})
        : state_(state), g_(g), h_(h), parent_(parent), applied_(applied) {}

    State state() const { return state_; }
    std::int64_t g() const { return g_; }
    std::int64_t h() const { return h_; }
    std::int64_t f() const { return g_ + h_; }
    std::size_t parent() const { return parent_; }
    Operator applied() const { return applied_; }

private:
    State state_;
    std::int64_t g_;
    std::int64_t h_;
    std::size_t parent_;
    Operator applied_;
};
