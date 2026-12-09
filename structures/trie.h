#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

template <typename Id>
class trie {
public:
    trie() = default;
    ~trie() { clear(); }

    trie(const trie&) = delete;
    trie& operator=(const trie&) = delete;

    bool insert(const std::string& word, const Id& id) {
        if (word.empty())
            return false;

        node* n = &root;
        for (unsigned char c : word) {
            node* next = child(n, c);
            if (!next)
                next = add_child(n, c);
            n = next;
        }

        for (const Id& existing : n->ids)
            if (existing == id)
                return false;

        if (n->ids.empty())
            ++word_count;
        n->ids.push_back(id);
        return true;
    }

    bool erase(const std::string& word, const Id& id) {
        if (word.empty())
            return false;
        bool erased = false;
        erase(&root, word, 0, id, erased);
        return erased;
    }

    const std::vector<Id>* find(const std::string& word) const {
        const node* n = descend(word);
        return (n && !n->ids.empty()) ? &n->ids : nullptr;
    }

    bool contains(const std::string& word) const { return find(word) != nullptr; }

    template <typename F>
    void for_each_with_prefix(const std::string& prefix, F f) const {
        const node* n = descend(prefix);
        if (!n)
            return;
        std::string word = prefix;
        collect(n, word, f);
    }

    void clear() {
        for (auto& c : root.children)
            destroy(c.second);
        root.children.clear();
        root.ids.clear();
        word_count = 0;
    }

    std::size_t size() const { return word_count; }
    bool empty() const { return word_count == 0; }
    std::size_t node_count() const { return count_nodes(&root) - 1; }

private:
    struct node {
        std::vector<std::pair<unsigned char, node*>> children;
        std::vector<Id> ids;
    };

    node root;
    std::size_t word_count = 0;

    static node* child(const node* n, unsigned char c) {
        for (const auto& entry : n->children)
            if (entry.first == c)
                return entry.second;
        return nullptr;
    }

    static node* add_child(node* n, unsigned char c) {
        auto it = n->children.begin();
        while (it != n->children.end() && it->first < c)
            ++it;
        node* created = new node;
        n->children.insert(it, {c, created});
        return created;
    }

    const node* descend(const std::string& text) const {
        const node* n = &root;
        for (unsigned char c : text) {
            n = child(n, c);
            if (!n)
                return nullptr;
        }
        return n;
    }

    bool erase(node* n, const std::string& word, std::size_t depth, const Id& id, bool& erased) {
        if (depth == word.size()) {
            for (auto it = n->ids.begin(); it != n->ids.end(); ++it) {
                if (*it == id) {
                    n->ids.erase(it);
                    erased = true;
                    if (n->ids.empty())
                        --word_count;
                    break;
                }
            }
        } else {
            unsigned char c = static_cast<unsigned char>(word[depth]);
            for (auto it = n->children.begin(); it != n->children.end(); ++it) {
                if (it->first != c)
                    continue;
                if (erase(it->second, word, depth + 1, id, erased)) {
                    delete it->second;
                    n->children.erase(it);
                }
                break;
            }
        }
        return n != &root && n->ids.empty() && n->children.empty();
    }

    template <typename F>
    static void collect(const node* n, std::string& word, F& f) {
        if (!n->ids.empty())
            f(word, n->ids);
        for (const auto& entry : n->children) {
            word.push_back(static_cast<char>(entry.first));
            collect(entry.second, word, f);
            word.pop_back();
        }
    }

    static std::size_t count_nodes(const node* n) {
        std::size_t total = 1;
        for (const auto& entry : n->children)
            total += count_nodes(entry.second);
        return total;
    }

    static void destroy(node* n) {
        for (auto& c : n->children)
            destroy(c.second);
        delete n;
    }
};
