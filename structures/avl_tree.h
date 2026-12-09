#pragma once

#include <algorithm>
#include <cstddef>

template <typename K, typename V>
class avl_tree {
public:
    avl_tree() = default;
    ~avl_tree() { clear(); }

    avl_tree(const avl_tree&) = delete;
    avl_tree& operator=(const avl_tree&) = delete;

    bool insert(const K& key, const V& value) {
        bool inserted = false;
        root = insert(root, key, value, inserted);
        if (inserted)
            ++count;
        return inserted;
    }

    bool erase(const K& key) {
        bool erased = false;
        root = erase(root, key, erased);
        if (erased)
            --count;
        return erased;
    }

    V* find(const K& key) {
        node* n = root;
        while (n) {
            if (key < n->key)
                n = n->left;
            else if (n->key < key)
                n = n->right;
            else
                return &n->value;
        }
        return nullptr;
    }

    const V* find(const K& key) const {
        return const_cast<avl_tree*>(this)->find(key);
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    template <typename F>
    void for_each(F f) const {
        in_order(root, f);
    }

    template <typename F>
    void range(const K& lo, const K& hi, F f) const {
        range(root, lo, hi, f);
    }

    void clear() {
        destroy(root);
        root = nullptr;
        count = 0;
    }

    std::size_t size() const { return count; }
    bool empty() const { return count == 0; }
    int height() const { return height_of(root); }

    bool is_balanced() const { return check_balanced(root); }

private:
    struct node {
        K key;
        V value;
        node* left = nullptr;
        node* right = nullptr;
        int height = 1;
    };

    node* root = nullptr;
    std::size_t count = 0;

    static int height_of(const node* n) { return n ? n->height : 0; }

    static int balance_of(const node* n) {
        return n ? height_of(n->left) - height_of(n->right) : 0;
    }

    static void update_height(node* n) {
        n->height = 1 + std::max(height_of(n->left), height_of(n->right));
    }

    static node* rotate_right(node* y) {
        node* x = y->left;
        y->left = x->right;
        x->right = y;
        update_height(y);
        update_height(x);
        return x;
    }

    static node* rotate_left(node* x) {
        node* y = x->right;
        x->right = y->left;
        y->left = x;
        update_height(x);
        update_height(y);
        return y;
    }

    static node* rebalance(node* n) {
        update_height(n);
        int balance = balance_of(n);

        if (balance > 1) {
            if (balance_of(n->left) < 0)
                n->left = rotate_left(n->left);
            return rotate_right(n);
        }
        if (balance < -1) {
            if (balance_of(n->right) > 0)
                n->right = rotate_right(n->right);
            return rotate_left(n);
        }
        return n;
    }

    static node* insert(node* n, const K& key, const V& value, bool& inserted) {
        if (!n) {
            inserted = true;
            return new node{key, value};
        }

        if (key < n->key)
            n->left = insert(n->left, key, value, inserted);
        else if (n->key < key)
            n->right = insert(n->right, key, value, inserted);
        else {
            n->value = value;
            return n;
        }
        return rebalance(n);
    }

    static node* detach_min(node* n, node*& min) {
        if (!n->left) {
            min = n;
            return n->right;
        }
        n->left = detach_min(n->left, min);
        return rebalance(n);
    }

    static node* erase(node* n, const K& key, bool& erased) {
        if (!n)
            return nullptr;

        if (key < n->key) {
            n->left = erase(n->left, key, erased);
        } else if (n->key < key) {
            n->right = erase(n->right, key, erased);
        } else {
            erased = true;
            node* left = n->left;
            node* right = n->right;
            delete n;

            if (!left)
                return right;
            if (!right)
                return left;

            node* successor = nullptr;
            node* new_right = detach_min(right, successor);
            successor->left = left;
            successor->right = new_right;
            return rebalance(successor);
        }
        return rebalance(n);
    }

    template <typename F>
    static void in_order(const node* n, F& f) {
        if (!n)
            return;
        in_order(n->left, f);
        f(n->key, n->value);
        in_order(n->right, f);
    }

    template <typename F>
    static void range(const node* n, const K& lo, const K& hi, F& f) {
        if (!n)
            return;
        if (lo < n->key)
            range(n->left, lo, hi, f);
        if (!(n->key < lo) && !(hi < n->key))
            f(n->key, n->value);
        if (n->key < hi)
            range(n->right, lo, hi, f);
    }

    static bool check_balanced(const node* n) {
        if (!n)
            return true;
        int expected = 1 + std::max(height_of(n->left), height_of(n->right));
        int balance = balance_of(n);
        return n->height == expected && balance >= -1 && balance <= 1 &&
               check_balanced(n->left) && check_balanced(n->right);
    }

    static void destroy(node* n) {
        if (!n)
            return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
};
