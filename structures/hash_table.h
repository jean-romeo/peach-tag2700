#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct string_hash {
    std::uint64_t operator()(const std::string& s) const {
        std::uint64_t h = 14695981039346656037ull;
        for (unsigned char c : s) {
            h ^= c;
            h *= 1099511628211ull;
        }
        return h;
    }
};

template <typename K, typename V, typename H = string_hash>
class hash_table {
public:
    explicit hash_table(std::size_t initial_capacity = 16)
        : buckets(initial_capacity > 0 ? initial_capacity : 1, nullptr) {}

    ~hash_table() { clear(); }

    hash_table(const hash_table&) = delete;
    hash_table& operator=(const hash_table&) = delete;

    bool insert(const K& key, const V& value) {
        if (V* existing = find(key)) {
            *existing = value;
            return false;
        }

        if (count + 1 > buckets.size() * max_load_factor)
            rehash(buckets.size() * 2);

        std::size_t i = index_of(key, buckets.size());
        buckets[i] = new node{key, value, buckets[i]};
        ++count;
        return true;
    }

    V* find(const K& key) {
        for (node* n = buckets[index_of(key, buckets.size())]; n; n = n->next)
            if (n->key == key)
                return &n->value;
        return nullptr;
    }

    const V* find(const K& key) const {
        return const_cast<hash_table*>(this)->find(key);
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    bool erase(const K& key) {
        node** link = &buckets[index_of(key, buckets.size())];
        while (*link) {
            if ((*link)->key == key) {
                node* dead = *link;
                *link = dead->next;
                delete dead;
                --count;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }

    void clear() {
        for (node*& head : buckets) {
            while (head) {
                node* next = head->next;
                delete head;
                head = next;
            }
        }
        count = 0;
    }

    template <typename F>
    void for_each(F f) {
        for (node* head : buckets)
            for (node* n = head; n; n = n->next)
                f(n->key, n->value);
    }

    template <typename F>
    void for_each(F f) const {
        for (const node* head : buckets)
            for (const node* n = head; n; n = n->next)
                f(n->key, n->value);
    }

    std::size_t size() const { return count; }
    bool empty() const { return count == 0; }
    std::size_t bucket_count() const { return buckets.size(); }
    double load_factor() const { return static_cast<double>(count) / buckets.size(); }

private:
    struct node {
        K key;
        V value;
        node* next;
    };

    static constexpr double max_load_factor = 0.75;

    std::vector<node*> buckets;
    std::size_t count = 0;
    H hasher;

    std::size_t index_of(const K& key, std::size_t capacity) const {
        return hasher(key) % capacity;
    }

    void rehash(std::size_t new_capacity) {
        std::vector<node*> new_buckets(new_capacity, nullptr);
        for (node* head : buckets) {
            while (head) {
                node* next = head->next;
                std::size_t i = index_of(head->key, new_capacity);
                head->next = new_buckets[i];
                new_buckets[i] = head;
                head = next;
            }
        }
        buckets.swap(new_buckets);
    }
};
