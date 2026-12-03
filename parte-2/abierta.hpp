// abierta.hpp - Open list for A*: a sorted vector maintained with std::merge.
//
// The nodes are always ordered from worst to best, so the best one is at the
// back and is removed in O(1). To insert the k successors of an expansion, they
// are sorted on their own, in O(k log k), and merged with the n nodes already in
// the list, in O(n + k).
//
// Order: lower f first. Among nodes with equal f, higher g first, since they are
// estimated to be closer to the goal.
//
// A hash table records the best cost with which each state has been added. A node
// that does not improve on it is not added, which keeps the list, and therefore
// every merge, much shorter. This suits searches with a consistent heuristic,
// where a state never needs to be expanded twice.
#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "nodo.hpp"
// MergeOpenList: A*'s open list as a vector kept sorted with std::merge.
// It is a template over State so it can be reused for other search problems.
template <class State>
class MergeOpenList {
public:
    // Adds the nodes that improve on the best cost known for their state.
    void insert(const std::vector<Node<State>>& nodes) {
        incoming_.clear();
        // Keep only the successors that improve on the best known cost.
        for (const Node<State>& node : nodes) {
            if (improves(node)) incoming_.push_back(node);
        }
        if (incoming_.empty()) return;
        // Sort the new batch with the same order as the list: O(k log k).
        std::sort(incoming_.begin(), incoming_.end(), worse);

        // std::merge needs a separate destination. Its memory is kept between
        // calls, so it is rarely allocated again.
        merged_.clear();
        merged_.reserve(nodes_.size() + incoming_.size());
        std::merge(nodes_.begin(), nodes_.end(), incoming_.begin(), incoming_.end(),
                   std::back_inserter(merged_), worse);
        // Swap the vectors in O(1): the merged list becomes the open list and
        // the old one is reused as the next merge destination.
        nodes_.swap(merged_);
    }

    // Removes and returns the best node.
    // Throws std::logic_error if the list is empty.
    Node<State> pop() {
        if (empty()) throw std::logic_error("the open list is empty");
        // The best node (lowest f) is at the back, so it is removed in O(1).
        const Node<State> node = nodes_.back();
        nodes_.pop_back();
        return node;
    }
    // True if no node is waiting to be expanded.
    bool empty() const { return nodes_.empty(); }
    // Empties the list so it can be reused for another search.
    void clear() {
        nodes_.clear();
        best_g_.clear();
    }

private:
    // True if a must be placed before b, that is, if a is expanded after b.
    static bool worse(const Node<State>& a, const Node<State>& b) {
        // Higher f is worse; with equal f, lower g is worse (tie-breaking).
        if (a.f() != b.f()) return a.f() > b.f();
        return a.g() < b.g();
    }

    // True if the node is the cheapest seen for its state, which is recorded.
    bool improves(const Node<State>& node) {
        const auto best = best_g_.find(node.state());
        // The multimap is kept with one entry per state.
        if (best == best_g_.end()) {
            best_g_.emplace(node.state(), node.g());
            return true;
        }
        if (best->second <= node.g()) return false;
        best->second = node.g();
        return true;
    }
    // Members:
    // best_g_   -> best cost g with which each state has been added
    // nodes_    -> the open list itself, sorted from worst to best
    // incoming_ -> successors of the current expansion, sorted before merging
    // merged_   -> reusable buffer that receives the result of std::merge
    std::unordered_multimap<State, std::int64_t> best_g_;
    std::vector<Node<State>> nodes_;     // the open list, from worst to best
    std::vector<Node<State>> incoming_;  // the batch being inserted, sorted
    std::vector<Node<State>> merged_;    // destination of the merge
};
