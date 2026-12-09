#pragma once

#include <cstddef>
#include <utility>
#include <vector>

template <typename P, typename V>
class min_heap {
public:
    struct entry {
        P priority;
        V value;
    };

    min_heap() = default;

    explicit min_heap(std::vector<entry> entries) : items(std::move(entries)) {
        for (std::size_t i = items.size() / 2; i-- > 0;)
            sift_down(i);
    }

    void push(const P& priority, const V& value) {
        items.push_back(entry{priority, value});
        sift_up(items.size() - 1);
    }

    const entry& top() const { return items.front(); }

    entry pop() {
        entry result = std::move(items.front());
        if (items.size() > 1)
            items.front() = std::move(items.back());
        items.pop_back();
        if (!items.empty())
            sift_down(0);
        return result;
    }

    std::size_t size() const { return items.size(); }
    bool empty() const { return items.empty(); }
    void clear() { items.clear(); }

    bool is_valid() const {
        for (std::size_t i = 1; i < items.size(); ++i)
            if (items[i].priority < items[parent(i)].priority)
                return false;
        return true;
    }

private:
    std::vector<entry> items;

    static std::size_t parent(std::size_t i) { return (i - 1) / 2; }
    static std::size_t left(std::size_t i) { return 2 * i + 1; }
    static std::size_t right(std::size_t i) { return 2 * i + 2; }

    void sift_up(std::size_t i) {
        while (i > 0 && items[i].priority < items[parent(i)].priority) {
            std::swap(items[i], items[parent(i)]);
            i = parent(i);
        }
    }

    void sift_down(std::size_t i) {
        while (true) {
            std::size_t smallest = i;
            if (left(i) < items.size() && items[left(i)].priority < items[smallest].priority)
                smallest = left(i);
            if (right(i) < items.size() && items[right(i)].priority < items[smallest].priority)
                smallest = right(i);
            if (smallest == i)
                return;
            std::swap(items[i], items[smallest]);
            i = smallest;
        }
    }
};
