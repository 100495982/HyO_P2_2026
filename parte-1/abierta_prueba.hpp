// abierta_prueba.hpp - TEMPORARY open list based on std::priority_queue, used to
// test the solver and later to check abierta.hpp. Not part of the submission.
#pragma once

#include <queue>
#include <vector>

#include "nodo.hpp"

template <class State>
class PriorityOpenList {
public:
    void insert(const std::vector<Node<State>>& nodes) {
        for (const Node<State>& node : nodes) queue_.push(node);
    }

    Node<State> pop() {
        const Node<State> node = queue_.top();
        queue_.pop();
        return node;
    }

    bool empty() const { return queue_.empty(); }
    void clear() { queue_ = {}; }

private:
    // std::priority_queue returns the "largest" element, so the order is reversed.
    struct HigherF {
        bool operator()(const Node<State>& a, const Node<State>& b) const {
            return a.f() > b.f();
        }
    };

    std::priority_queue<Node<State>, std::vector<Node<State>>, HigherF> queue_;
};
