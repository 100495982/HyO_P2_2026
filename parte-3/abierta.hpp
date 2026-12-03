// abierta.hpp - Open list for Dijkstra's algorithm: Dial's bucket queue.
//
// Bucket k holds the nodes whose cost f lies in [k*w, (k+1)*w), where the width w
// is the smallest operator cost. Expanding a node of the lowest bucket can only
// create nodes in later buckets, so the states in that bucket cannot get any
// cheaper and may be expanded in any order, without sorting.
//
// One state can still have several nodes, possibly in the same bucket, and then
// only the cheapest one may be expanded. A hash table records the best cost of
// each state in the list; costlier nodes are never returned.
//
// With largest operator cost C, pending nodes span at most C/w + 2 buckets, so
// that many are enough when used circularly.
//
// Valid only for h = 0: with a heuristic, f may grow by less than w.
#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "nodo.hpp"

// BucketOpenList: Dijkstra's open list (h = 0) implemented as Dial's bucket queue.
// It is a template over State so it can be reused for other search problems.
template <class State>
class BucketOpenList {
public:
    // Smallest and largest cost of any operator. Costs must be positive.
    // Throws std::invalid_argument if they are not a valid range.
    BucketOpenList(std::int64_t min_cost, std::int64_t max_cost) {
        if (min_cost <= 0 || max_cost < min_cost) {
            throw std::invalid_argument("operator costs must satisfy 0 < min <= max");
        }
        // Bucket width = smallest operator cost (4,616 m in part 1).
        width_ = min_cost;
        // Number of buckets: C/w + 2, enough when they are traversed circularly.
        buckets_.resize(static_cast<std::size_t>(max_cost / min_cost + 2));
    }

    // Adds the nodes that improve on what the list holds for their state.
    void insert(const std::vector<Node<State>>& nodes) {
        for (const Node<State>& node : nodes) insertNode(node);
    }

    // Removes and returns the cheapest node of a state in the lowest bucket.
    // Throws std::logic_error if the list is empty.
    Node<State> pop() {
        if (empty()) throw std::logic_error("the open list is empty");
        while (true) {
            // Look at the current bucket; if it is empty, move on to the next one.
            std::vector<Node<State>>& bucket = bucketAt(current_);
            if (bucket.empty()) {
                ++current_;
                continue;
            }
            // Take the last node of the bucket in O(1), without sorting: every
            // state in the lowest bucket already has its optimal cost.
            const Node<State> node = bucket.back();
            bucket.pop_back();

            // Skip nodes that were replaced by a cheaper one of the same state.
            const auto best = best_g_.find(node.state());
            if (best != best_g_.end() && best->second == node.g()) {
                // This is the best node of its state: it stops being pending and is returned.
                best_g_.erase(best);
                popped_ = true;
                return node;
            }
            // Otherwise it is an outdated node (a cheaper one exists) and is discarded.            
        }
    }

    // True if no state is waiting to be expanded.
    bool empty() const { return best_g_.empty(); }
    // Empties the list so it can be reused for another search.
    void clear() {
        for (std::vector<Node<State>>& bucket : buckets_) bucket.clear();
        best_g_.clear();
        current_ = 0;
        popped_ = false;
    }
    // Number of buckets allocated (useful for the part 4 analysis).
    std::size_t bucketCount() const { return buckets_.size(); }

private:
    // Inserts a node only if it improves on the best known cost of its state.
    void insertNode(const Node<State>& node) {
        const auto best = best_g_.find(node.state());
        // If an equal or cheaper node already exists for this state, ignore this one.
        if (best != best_g_.end() && best->second <= node.g()) return;

        // After a pop, new nodes must fall strictly after the current bucket.
        const std::int64_t index = node.f() / width_;
        const std::int64_t lowest = popped_ ? current_ + 1 : current_;
        const std::int64_t end = current_ + static_cast<std::int64_t>(buckets_.size());
        // [lowest, end) is the valid bucket window: outside it, the circular index
        // would overlap buckets that still hold pending nodes.
        if (index < lowest || index >= end) {
            throw std::logic_error("node cost outside the range of the buckets");
        }

        // The multimap is kept with one entry per state.
        if (best == best_g_.end()) {
            best_g_.emplace(node.state(), node.g());
        } else {
            best->second = node.g();
        }
        bucketAt(index).push_back(node);
    }

    // Maps an absolute bucket index to its position in the circular vector (modulo).
    std::vector<Node<State>>& bucketAt(std::int64_t index) {
        return buckets_[static_cast<std::size_t>(index) % buckets_.size()];
    }

    // Members:
    // width_   -> width of each bucket (smallest operator cost)
    // buckets_ -> circular vector of buckets; each bucket is a vector of nodes
    // best_g_  -> best cost g of each pending state, used to discard duplicates
    std::int64_t width_ = 1;
    std::vector<std::vector<Node<State>>> buckets_;
    std::unordered_multimap<State, std::int64_t> best_g_;  // states in the list
    std::int64_t current_ = 0;  // index of the lowest bucket that may hold nodes
    bool popped_ = false;       // whether any node has been popped
};
