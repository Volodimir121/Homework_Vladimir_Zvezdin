#include "persistent_list.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
using List = PersistentList;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

// Для небольших примеров удобно видеть и значения, и порядок.
std::string show(const List& list) {
    std::string text;
    for (List rest = list; !rest.empty(); rest = rest.tail()) {
        if (!text.empty()) text += ", ";
        text += std::to_string(*rest.head());
    }
    return text;
}

void test_versions() {
    const List empty;
    check(empty.empty() && empty.size() == 0 && !empty.head(), "empty head/size");
    check(empty.tail().empty(), "empty tail");
    {
        const List single = empty.prepend(0);
        check(single.size() == 1 && single.head() == 0 && single.tail().empty(), "singleton zero");
        check(single.filter([](int x) { return x == 0; }).same_chain(single), "singleton kept");
        check(single.filter([](int x) { return x != 0; }).empty(), "singleton removed");
        std::cout << "Empty head: none; singleton head: " << *single.head() << ".\n";
    }
    const auto start = List::created_nodes();
    List current;
    List halfway;
    for (int i = 1; i <= 100; ++i) {
        const List previous = current;
        current = current.prepend(i);
        check(current.tail().same_chain(previous), "tail was copied");
        if (i == 50) halfway = current;
    }
    const auto count = List::created_nodes() - start;
    check(count == 100 && current.size() == 100 && current.head() == 100, "100 prepends");
    check(halfway.size() == 50 && halfway.head() == 50, "old version changed");
    std::cout << "100 prepends: " << count << " nodes created; all tails shared. "
              << "Saved version still starts with " << *halfway.head() << ".\n";

    List copy;
    copy = halfway;
    List moved(std::move(copy));
    moved = moved; // Самоприсваивание не должно удалить последний доступный узел.
    List target = current;
    target = std::move(moved);
    check(target.same_chain(halfway) && target.size() == 50, "copy/move ownership");
    check(List::created_nodes() == start + 100, "copy allocated nodes");
}

void test_branches() {
    const auto start = List::created_nodes();
    const List base = List{}.prepend(2).prepend(1);
    const List left = base.prepend(10);
    List right;
    {
        const List middle = base.prepend(20);
        right = base.prepend(30);
        check(left.tail().same_chain(base) && middle.tail().same_chain(base)
              && right.tail().same_chain(base), "branch tails differ");
        check(middle.head() == 20, "middle branch");
    }
    check(List::live_nodes() == 4, "middle branch did not release exactly one node");
    check(show(left) == "10, 1, 2" && show(right) == "30, 1, 2", "surviving branches");
    check(List::created_nodes() - start == 5, "branches copied their base");
    std::cout << "Middle branch destroyed. Left: [" << show(left) << "]; right: ["
              << show(right) << "]. Nodes created: " << List::created_nodes() - start << ".\n";
}

void test_algorithms() {
    const List empty;
    check(empty.map([](int x) { return -x; }).empty(), "empty map");
    check(empty.filter([](int) { return true; }).empty(), "empty filter");
    check(empty.fold(7, [](int acc, int x) { return acc + x; }) == 7, "empty fold");
    const List xs = empty.prepend(4).prepend(3).prepend(2).prepend(1);
    const List mapped = xs.map([](int x) { return x * x; });
    const auto squares = show(mapped);
    check(squares == "1, 4, 9, 16", "map order");
    const int digits = xs.fold(0, [](int acc, int x) { return acc * 10 + x; });
    check(digits == 1234, "fold order");

    const auto before = List::created_nodes();
    const List filtered = xs.filter([](int x) { return x != 2; });
    check(show(filtered) == "1, 3, 4", "filtered values/order");
    check(filtered.tail().same_chain(xs.tail().tail()), "filter did not share suffix");
    check(List::created_nodes() - before == 1, "filter did not copy just the prefix");
    check(xs.filter([](int) { return true; }).same_chain(xs), "keep everything");
    check(xs.filter([](int) { return false; }).empty(), "remove everything");
    check(xs.filter([](int x) { return x > 1; }).same_chain(xs.tail()), "remove head");
    const List longer = xs.prepend(0).prepend(-1);
    const auto before_filter = List::created_nodes();
    const List kept = longer.filter([](int x) { return x != 0 && x != 2; });
    check(show(kept) == "-1, 1, 3, 4", "multiple removals");
    check(kept.tail().tail().same_chain(xs.tail().tail()), "suffix after last removal");
    check(List::created_nodes() - before_filter == 2, "only -1 and 1 need new nodes");
    check(show(longer) == "-1, 0, 1, 2, 3, 4", "filter changed original");
    check(show(xs) == "1, 2, 3, 4", "input changed");
    std::cout << "map: " << squares << "; filter: [" << show(filtered)
              << "]; suffix [3, 4] shared, one new node. Left fold: " << digits << ".\n";
}

void test_long_chain() {
    const auto start = List::created_nodes();
    {
        List chain;
        for (int i = 0; i < 100000; ++i) chain = chain.prepend(i);
        check(chain.size() == 100000 && List::live_nodes() == 100000, "long chain length");
    }
    check(List::created_nodes() - start == 100000 && List::live_nodes() == 0, "long chain cleanup");
    std::cout << "Long chain: 100000 nodes created and released; live nodes: "
              << List::live_nodes() << ".\n";
}
} // namespace

int main() {
    try {
        test_versions();
        check(List::live_nodes() == 0, "versions leaked");
        test_branches();
        check(List::live_nodes() == 0, "branches leaked");
        test_algorithms();
        check(List::live_nodes() == 0,
              "algorithm results leaked");
        test_long_chain();
        std::cout << "All checks passed.\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Check failed: " << ex.what() << '\n';
        return 1;
    }
}
