// Temporary check of the bucket queue (not part of the submission).
// Usage: ./probar_abierta <directory with the CSV files> [number of pairs]
#include <exception>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "abierta.hpp"
#include "abierta_prueba.hpp"
#include "busqueda.hpp"
#include "estado.hpp"
#include "grafo.hpp"

namespace {

int failures = 0;

void check(bool passed, const std::string& description) {
    std::cout << (passed ? "ok    " : "FAIL  ") << description << '\n';
    if (!passed) ++failures;
}

Node<State> node(int airport, std::int64_t g) { return Node<State>(State{airport}, g); }

template <class Action>
bool throws(Action action) {
    try {
        action();
    } catch (const std::logic_error&) {  // includes std::invalid_argument
        return true;
    }
    return false;
}

// Checks on a small queue: width 10 and largest cost 100, so 12 buckets.
void checkQueue() {
    BucketOpenList<State> open(10, 100);
    check(open.bucketCount() == 12 && open.empty(), "starts empty with 12 buckets");
    check(throws([&] { open.pop(); }), "popping an empty list throws");
    check(throws([] { BucketOpenList<State> bad(0, 100); }), "a zero cost is rejected");

    open.insert({node(0, 0)});
    open.pop();
    open.insert({node(1, 35), node(2, 12)});
    check(open.pop().g() == 12 && open.pop().g() == 35 && open.empty(),
          "lower buckets come first");

    open.clear();
    open.insert({node(1, 12), node(1, 15)});
    check(open.pop().g() == 12 && open.empty(), "same bucket: a costlier repeat is ignored");

    open.clear();
    open.insert({node(1, 15), node(1, 12)});
    check(open.pop().g() == 12 && open.empty(), "same bucket: a cheaper repeat replaces");

    open.clear();
    open.insert({node(0, 0)});
    bool ordered = true;
    for (std::int64_t g = 0; g < 5000; g += 100) {
        ordered = ordered && open.pop().g() == g;
        open.insert({node(1, g + 100)});
    }
    check(ordered, "buckets are reused circularly");
    check(throws([&] {
              open.pop();
              open.insert({node(2, 5001)});
          }),
          "a cost below the minimum is detected");
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Graph graph = Graph::load(argc > 1 ? argv[1] : ".");
        State::init(graph);
        checkQueue();

        const BucketOpenList<State> buckets(State::minCost(), State::maxCost());
        std::cout << "width " << State::minCost() << " m, " << buckets.bucketCount()
                  << " buckets\n";

        const int pairs = argc > 2 ? std::stoi(argv[2]) : 5000;
        std::mt19937 random(2026);
        const auto airports = static_cast<unsigned>(graph.airportCount());

        int different = 0, no_route = 0;
        double bucket_seconds = 0, heap_seconds = 0;
        std::size_t bucket_expanded = 0, heap_expanded = 0;
        for (int i = 0; i < pairs; ++i) {
            const State start{static_cast<int>(random() % airports)};
            const State goal{static_cast<int>(random() % airports)};

            Solver<State, BucketOpenList<State>> dial(start, goal, true, buckets);
            Solver<State, PriorityOpenList<State>> heap(start, goal, true);
            const auto a = dial.solve();
            const auto b = heap.solve();

            bool same = a.has_value() == b.has_value();
            if (same && a) {
                std::int64_t sum = 0;  // the path must add up to the reported cost
                for (std::size_t j = 1; j < a->path.size(); ++j) {
                    sum += a->path[j].applied()->distance_m;
                }
                same = a->cost == b->cost && sum == a->cost;
            }
            if (!same) ++different;
            if (!a) ++no_route;
            bucket_seconds += dial.seconds();
            heap_seconds += heap.seconds();
            bucket_expanded += dial.expanded();
            heap_expanded += heap.expanded();
        }
        check(different == 0, std::to_string(pairs) + " random pairs, same costs (" +
                                  std::to_string(no_route) + " without route)");

        std::cout << "                  buckets   priority_queue\n"
                  << "mean time (us):   " << 1e6 * bucket_seconds / pairs << "   "
                  << 1e6 * heap_seconds / pairs << '\n'
                  << "mean expanded:    "
                  << static_cast<double>(bucket_expanded) / pairs << "   "
                  << static_cast<double>(heap_expanded) / pairs << '\n';
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return failures == 0 ? 0 : 1;
}
