// cerrada.hpp - Closed list: the nodes that have already been expanded.
#pragma once

#include <cstddef>
#include <unordered_map>
#include <vector>

#include "nodo.hpp"

// Closed nodes are kept in a vector, in the order they were closed, so each one
// has an index that never changes. Back pointers are such indices. A hash table
// from state to index answers whether a state is closed. It works with any State
// that has operator== and a std::hash specialisation.
//
// std::unordered_multimap accepts repeated keys, so insert() checks first: there
// is never more than one node per state.
template <class State>
class ClosedList {
public:
    // Returned by find() when the state is not closed.
    static constexpr std::size_t npos = Node<State>::kNoParent;

    // Reserves room for the expected number of states, to avoid reallocations.
    explicit ClosedList(std::size_t expected_states = 0) {
        index_by_state_.reserve(expected_states);
        nodes_.reserve(expected_states);
    }

    // Index of the closed node holding this state, or npos if there is none.
    std::size_t find(State state) const {
        // Average O(1) lookup in the hash table.
        const auto found = index_by_state_.find(state);
        return found == index_by_state_.end() ? npos : found->second;
    }

    // Closes the node and returns its index. If its state was already closed,
    // nothing changes and the index of the node stored before is returned.
    std::size_t insert(const Node<State>& node) {
        const std::size_t existing = find(node.state());
        if (existing != npos) return existing;

        // The new node goes at the end of the vector, so its index is the
        // current size. Both insertions are O(1) on average.
        const std::size_t index = nodes_.size();
        nodes_.push_back(node);
        index_by_state_.emplace(node.state(), index);
        return index;
    }

    // Node stored at that index. The reference is only valid until the next
    // insert(). Throws std::out_of_range if the index is not in use.
    const Node<State>& operator[](std::size_t index) const { return nodes_.at(index); }

    // Number of closed nodes (useful for statistics and memory estimates).
    std::size_t size() const { return nodes_.size(); }

private:
    // Members:
    // index_by_state_ -> hash table: state -> index of its node in nodes_
    // nodes_          -> closed nodes in closing order; indices are back pointers
    std::unordered_multimap<State, std::size_t> index_by_state_;
    std::vector<Node<State>> nodes_;
};
