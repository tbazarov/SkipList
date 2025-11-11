#pragma once

#include <vector>
#include <random>
#include <functional>
#include <utility>
#include <stdexcept>
#include <cstddef>

template <
    typename Key,
    typename Value,
    typename Compare = std::less<Key>
>
class skip_list {
public:
    using key_type = Key;
    using mapped_type = Value;
    using value_type = std::pair<const Key, Value>;
    using size_type = std::size_t;
    using key_compare = Compare;

private:
    static constexpr int MAX_LEVEL = 16;
    static constexpr double P = 0.5;

    struct Node {
        value_type data;
        std::vector<Node*> forward;
        int level;

        template<typename... Args>
        Node(int lvl, Args&&... args)
            : data(std::forward<Args>(args)...), forward(lvl + 1, nullptr), level(lvl) {}
    };

    Compare comp_;
    Node* header_;
    int current_level_;
    size_type size_;
    mutable std::mt19937 rng_;

    int randomLevel() const {
        int lvl = 0;
        while (lvl < MAX_LEVEL && (rng_() % 100) < (P * 100)) {
            ++lvl;
        }
        return lvl;
    }

    void destroyAll() {
        Node* curr = header_->forward[0];
        while (curr) {
            Node* next = curr->forward[0];
            delete curr;
            curr = next;
        }
        for (int i = 0; i <= MAX_LEVEL; ++i) {
            header_->forward[i] = nullptr;
        }
        current_level_ = 0;
        size_ = 0;
    }

public:
    class const_iterator {
        Node* node_;
        explicit const_iterator(Node* n) : node_(n) {}
        friend class skip_list;
    public:
        const_iterator() : node_(nullptr) {}
        const value_type& operator*() const { return node_->data; }
        const value_type* operator->() const { return &node_->data; }
        const_iterator& operator++() {
            node_ = node_ ? node_->forward[0] : nullptr;
            return *this;
        }
        const_iterator operator++(int) {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }
        bool operator==(const const_iterator& other) const { return node_ == other.node_; }
        bool operator!=(const const_iterator& other) const { return !(*this == other); }
    };

    using iterator = const_iterator;

    explicit skip_list(const Compare& comp = Compare())
        : comp_(comp)
        , header_(new Node(MAX_LEVEL, key_type{}, mapped_type{}))
        , current_level_(0)
        , size_(0)
        , rng_(std::random_device{}())
    {
        for (int i = 0; i <= MAX_LEVEL; ++i) {
            header_->forward[i] = nullptr;
        }
    }

    skip_list(const skip_list& other)
        : comp_(other.comp_)
        , header_(new Node(MAX_LEVEL, key_type{}, mapped_type{}))
        , current_level_(0)
        , size_(0)
        , rng_(std::random_device{}())
    {
        for (int i = 0; i <= MAX_LEVEL; ++i) {
            header_->forward[i] = nullptr;
        }
        for (const auto& kv : other) {
            insert(kv);
        }
    }

    ~skip_list() {
        destroyAll();
        delete header_;
    }

    skip_list& operator=(const skip_list& other) {
        if (this != &other) {
            skip_list tmp(other);
            swap(tmp);
        }
        return *this;
    }

    iterator begin() { return iterator(header_->forward[0]); }
    const_iterator begin() const { return const_iterator(header_->forward[0]); }
    iterator end() { return iterator(nullptr); }
    const_iterator end() const { return const_iterator(nullptr); }

    bool empty() const { return size_ == 0; }
    size_type size() const { return size_; }

    mapped_type& operator[](const key_type& key) {
        iterator it = find(key);
        if (it != end()) {
            return const_cast<mapped_type&>(it->second);
        }
        auto res = insert(value_type(key, mapped_type{}));
        return const_cast<mapped_type&>(res.first->second);
    }

    mapped_type& at(const key_type& key) {
        iterator it = find(key);
        if (it == end()) throw std::out_of_range("skip_list::at");
        return const_cast<mapped_type&>(it->second);
    }

    const mapped_type& at(const key_type& key) const {
        const_iterator it = find(key);
        if (it == end()) throw std::out_of_range("skip_list::at");
        return it->second;
    }

    std::pair<iterator, bool> insert(const value_type& value) {
        std::vector<Node*> update(MAX_LEVEL + 1, header_);
        Node* curr = header_;

        for (int i = current_level_; i >= 0; --i) {
            while (curr->forward[i] && comp_(curr->forward[i]->data.first, value.first)) {
                curr = curr->forward[i];
            }
            update[i] = curr;
        }

        curr = curr->forward[0];
        if (curr && !comp_(value.first, curr->data.first) && !comp_(curr->data.first, value.first)) {
            return {iterator(curr), false};
        }

        int new_level = randomLevel();
        if (new_level > current_level_) {
            for (int i = current_level_ + 1; i <= new_level; ++i) {
                update[i] = header_;
            }
            current_level_ = new_level;
        }

        Node* new_node = new Node(new_level, value);
        for (int i = 0; i <= new_level; ++i) {
            new_node->forward[i] = update[i]->forward[i];
            update[i]->forward[i] = new_node;
        }

        ++size_;
        return {iterator(new_node), true};
    }

    void erase(iterator pos) {
        if (pos != end()) erase(pos->first);
    }

    size_type erase(const key_type& key) {
        std::vector<Node*> update(MAX_LEVEL + 1, nullptr);
        Node* curr = header_;

        for (int i = current_level_; i >= 0; --i) {
            while (curr->forward[i] && comp_(curr->forward[i]->data.first, key)) {
                curr = curr->forward[i];
            }
            update[i] = curr;
        }

        curr = curr->forward[0];
        if (!curr || comp_(key, curr->data.first) || comp_(curr->data.first, key)) {
            return 0;
        }

        for (int i = 0; i <= current_level_; ++i) {
            if (update[i]->forward[i] != curr) break;
            update[i]->forward[i] = curr->forward[i];
        }

        delete curr;
        --size_;

        while (current_level_ > 0 && header_->forward[current_level_] == nullptr) {
            --current_level_;
        }

        return 1;
    }

    void erase(iterator first, iterator last) {
        while (first != last) {
            iterator next = first;
            ++next;
            erase(first);
            first = next;
        }
    }

    iterator find(const key_type& key) {
        Node* curr = header_;
        for (int i = current_level_; i >= 0; --i) {
            while (curr->forward[i] && comp_(curr->forward[i]->data.first, key)) {
                curr = curr->forward[i];
            }
        }
        curr = curr->forward[0];
        if (curr && !comp_(key, curr->data.first) && !comp_(curr->data.first, key)) {
            return iterator(curr);
        }
        return end();
    }

    const_iterator find(const key_type& key) const {
        Node* curr = header_;
        for (int i = current_level_; i >= 0; --i) {
            while (curr->forward[i] && comp_(curr->forward[i]->data.first, key)) {
                curr = curr->forward[i];
            }
        }
        curr = curr->forward[0];
        if (curr && !comp_(key, curr->data.first) && !comp_(curr->data.first, key)) {
            return const_iterator(curr);
        }
        return end();
    }

    void clear() { destroyAll(); }
    void swap(skip_list& other) {
        std::swap(comp_, other.comp_);
        std::swap(header_, other.header_);
        std::swap(current_level_, other.current_level_);
        std::swap(size_, other.size_);
        std::swap(rng_, other.rng_);
    }
};

template <typename K, typename V, typename C>
bool operator==(const skip_list<K, V, C>& x, const skip_list<K, V, C>& y) {
    if (x.size() != y.size()) return false;
    auto it1 = x.begin(), it2 = y.begin();
    while (it1 != x.end()) {
        if (it1->first != it2->first || it1->second != it2->second)
            return false;
        ++it1;
        ++it2;
    }
    return true;
}

template <typename K, typename V, typename C>
bool operator!=(const skip_list<K, V, C>& x, const skip_list<K, V, C>& y) {
    return !(x == y);
}