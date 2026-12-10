#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

#include "structures/hash_table.h"

template <typename V, typename H = string_hash>
class graph {
public:
    struct edge {
        V to;
        std::size_t weight;
    };

    struct visit {
        V vertex;
        std::size_t distance;
    };

    void add_vertex(const V& v) {
        if (!adjacency.contains(v))
            adjacency.insert(v, {});
    }

    void add_edge(const V& a, const V& b, std::size_t weight = 1) {
        if (a == b)
            return;
        add_vertex(a);
        add_vertex(b);
        if (!increase(a, b, weight)) {
            adjacency.find(a)->push_back(edge{b, weight});
            adjacency.find(b)->push_back(edge{a, weight});
            ++edges;
        } else {
            increase(b, a, weight);
        }
    }

    const std::vector<edge>* neighbors(const V& v) const { return adjacency.find(v); }
    bool contains(const V& v) const { return adjacency.contains(v); }

    std::size_t vertex_count() const { return adjacency.size(); }
    std::size_t edge_count() const { return edges; }

    template <typename F>
    void for_each_vertex(F f) const {
        adjacency.for_each([&](const V& v, const std::vector<edge>&) { f(v); });
    }

    std::vector<visit> bfs(const V& start, std::size_t max_depth) const {
        std::vector<visit> order;
        if (!contains(start))
            return order;

        hash_table<V, bool, H> seen;
        seen.insert(start, true);
        order.push_back(visit{start, 0});

        for (std::size_t head = 0; head < order.size(); ++head) {
            const visit current = order[head];
            if (current.distance == max_depth)
                continue;
            for (const edge& e : *neighbors(current.vertex)) {
                if (seen.insert(e.to, true))
                    order.push_back(visit{e.to, current.distance + 1});
            }
        }
        return order;
    }

    std::vector<V> shortest_path(const V& from, const V& to) const {
        std::vector<V> path;
        if (!contains(from) || !contains(to))
            return path;

        hash_table<V, V, H> parent;
        parent.insert(from, from);
        std::vector<V> queue{from};

        for (std::size_t head = 0; head < queue.size() && !parent.contains(to); ++head) {
            const V current = queue[head];
            for (const edge& e : *neighbors(current)) {
                if (!parent.contains(e.to)) {
                    parent.insert(e.to, current);
                    queue.push_back(e.to);
                }
            }
        }

        if (!parent.contains(to))
            return path;

        for (V v = to; !(v == from); v = *parent.find(v))
            path.push_back(v);
        path.push_back(from);
        std::reverse(path.begin(), path.end());
        return path;
    }

    std::vector<std::size_t> component_sizes() const {
        std::vector<std::size_t> sizes;
        hash_table<V, bool, H> seen;

        adjacency.for_each([&](const V& v, const std::vector<edge>&) {
            if (seen.contains(v))
                return;
            const std::vector<visit> reached = bfs(v, static_cast<std::size_t>(-1));
            for (const visit& r : reached)
                seen.insert(r.vertex, true);
            sizes.push_back(reached.size());
        });

        std::sort(sizes.rbegin(), sizes.rend());
        return sizes;
    }

    void clear() {
        adjacency.clear();
        edges = 0;
    }

private:
    hash_table<V, std::vector<edge>, H> adjacency;
    std::size_t edges = 0;

    bool increase(const V& a, const V& b, std::size_t weight) {
        for (edge& e : *adjacency.find(a)) {
            if (e.to == b) {
                e.weight += weight;
                return true;
            }
        }
        return false;
    }
};
