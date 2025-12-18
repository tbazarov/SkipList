#pragma once

#include <vector>
#include <memory>
#include <random>
#include <functional>
#include <utility>
#include <stdexcept>
#include <cstddef>
#include <iterator>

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
        std::vector<size_type> forward;
        int level;
        bool alive = true;

        template<typename... Args>
        Node(int lvl, Args&&... args)
            : data(std::forward<Args>(args)...), forward(lvl + 1, end_index()), level(lvl) {}

        static constexpr size_type end_index() noexcept {
            return static_cast<size_type>(-1);
        }
    };

    Compare comp_;
    std::vector<std::unique_ptr<Node>> nodes_;
    size_type header_index_;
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

    size_type emplace_node(int level, const value_type& val) {
        size_type idx = nodes_.size();
        nodes_.emplace_back(std::make_unique<Node>(level, val));
        return idx;
    }

public:
    class const_iterator {
        const skip_list* list_;
        size_type index_;

        friend class skip_list;

    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = skip_list::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = const value_type&;

        const_iterator() : list_(nullptr), index_(Node::end_index()) {}
        const_iterator(const skip_list* l, size_type idx) : list_(l), index_(idx) {}

        reference operator*() const {
            if (!list_ || index_ == Node::end_index() || index_ >= list_->nodes_.size())
                throw std::logic_error("Разыменование недействительного итератора");
            const auto& node = list_->nodes_[index_];
            if (!node || !node->alive)
                throw std::logic_error("Разыменование недействительного итератора");
            return node->data;
        }

        pointer operator->() const {
            return &(**this);
        }

        const_iterator& operator++() {
            if (!list_ || index_ == Node::end_index() || index_ >= list_->nodes_.size()) {
                index_ = Node::end_index();
                return *this;
            }
            const auto& node = list_->nodes_[index_];
            if (node && node->alive) {
                index_ = node->forward[0];
            } else {
                index_ = Node::end_index();
            }
            return *this;
        }

        const_iterator operator++(int) {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const const_iterator& other) const {
            return index_ == other.index_;
        }

        bool operator!=(const const_iterator& other) const {
            return !(*this == other);
        }
    };

    using iterator = const_iterator;

    explicit skip_list(const Compare& comp = Compare())
        : comp_(comp)
        , current_level_(0)
        , size_(0)
        , rng_(std::random_device{}())
    {
        header_index_ = emplace_node(MAX_LEVEL, value_type{});
        auto& header = nodes_[header_index_];
        for (int i = 0; i <= MAX_LEVEL; ++i) {
            header->forward[i] = Node::end_index();
        }
    }

    skip_list(const skip_list& other)
        : comp_(other.comp_)
        , current_level_(0)
        , size_(0)
        , rng_(std::random_device{}())
    {
        header_index_ = emplace_node(MAX_LEVEL, value_type{});
        auto& header = nodes_[header_index_];
        for (int i = 0; i <= MAX_LEVEL; ++i) {
            header->forward[i] = Node::end_index();
        }

        for (const auto& kv : other) {
            insert(kv);
        }
    }

    ~skip_list() = default;

    skip_list& operator=(const skip_list& other) {
        if (this != &other) {
            skip_list tmp(other);
            swap(tmp);
        }
        return *this;
    }

    iterator begin() {
        return iterator(this, nodes_[header_index_]->forward[0]);
    }
    const_iterator begin() const {
        return const_iterator(this, nodes_[header_index_]->forward[0]);
    }
    iterator end() { return iterator(this, Node::end_index()); }
    const_iterator end() const { return const_iterator(this, Node::end_index()); }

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
        std::vector<size_type> update(MAX_LEVEL + 1, header_index_);
        size_type curr_idx = header_index_;

        for (int i = current_level_; i >= 0; --i) {
            size_type next_idx = nodes_[curr_idx]->forward[i];
            while (next_idx != Node::end_index() &&
                   comp_(nodes_[next_idx]->data.first, value.first)) {
                curr_idx = next_idx;
                next_idx = nodes_[curr_idx]->forward[i];
            }
            update[i] = curr_idx;
        }

        size_type next0 = nodes_[curr_idx]->forward[0];
        if (next0 != Node::end_index()) {
            const auto& next_node = nodes_[next0];
            if (!comp_(value.first, next_node->data.first) &&
                !comp_(next_node->data.first, value.first)) {
                return {iterator(this, next0), false};
            }
        }

        int new_level = randomLevel();
        if (new_level > current_level_) {
            for (int i = current_level_ + 1; i <= new_level; ++i) {
                update[i] = header_index_;
            }
            current_level_ = new_level;
        }

        size_type new_idx = emplace_node(new_level, value);
        auto& new_node = nodes_[new_idx];

        for (int i = 0; i <= new_level; ++i) {
            size_type upd_idx = update[i];
            new_node->forward[i] = nodes_[upd_idx]->forward[i];
            nodes_[upd_idx]->forward[i] = new_idx;
        }

        ++size_;
        return {iterator(this, new_idx), true};
    }

    void erase(iterator pos) {
        if (pos != end()) {
            if (pos.index_ < nodes_.size()) {
                const auto& n = nodes_[pos.index_];
                if (n && n->alive) {
                    erase(n->data.first);
                }
            }
        }
    }

    size_type erase(const key_type& key) {
        std::vector<size_type> update(MAX_LEVEL + 1, Node::end_index());
        size_type curr_idx = header_index_;

        for (int i = current_level_; i >= 0; --i) {
            size_type next_idx = nodes_[curr_idx]->forward[i];
            while (next_idx != Node::end_index() &&
                   comp_(nodes_[next_idx]->data.first, key)) {
                curr_idx = next_idx;
                next_idx = nodes_[curr_idx]->forward[i];
            }
            update[i] = curr_idx;
        }

        size_type next0 = nodes_[curr_idx]->forward[0];
        if (next0 == Node::end_index()) return 0;

        const auto& target = nodes_[next0];
        if (comp_(key, target->data.first) || comp_(target->data.first, key)) {
            return 0;
        }

        nodes_[next0]->alive = false;

        for (int i = 0; i <= current_level_; ++i) {
            size_type upd_idx = update[i];
            if (nodes_[upd_idx]->forward[i] != next0) break;
            nodes_[upd_idx]->forward[i] = target->forward[i];
        }

        --size_;

        while (current_level_ > 0 && nodes_[header_index_]->forward[current_level_] == Node::end_index()) {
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
        size_type curr_idx = header_index_;

        for (int i = current_level_; i >= 0; --i) {
            size_type next_idx = nodes_[curr_idx]->forward[i];
            while (next_idx != Node::end_index() &&
                   comp_(nodes_[next_idx]->data.first, key)) {
                curr_idx = next_idx;
                next_idx = nodes_[curr_idx]->forward[i];
            }
        }

        size_type next0 = nodes_[curr_idx]->forward[0];
        if (next0 != Node::end_index()) {
            const auto& n = nodes_[next0];
            if (!comp_(key, n->data.first) && !comp_(n->data.first, key)) {
                return iterator(this, next0);
            }
        }
        return end();
    }

    const_iterator find(const key_type& key) const {
        size_type curr_idx = header_index_;

        for (int i = current_level_; i >= 0; --i) {
            size_type next_idx = nodes_[curr_idx]->forward[i];
            while (next_idx != Node::end_index() &&
                   comp_(nodes_[next_idx]->data.first, key)) {
                curr_idx = next_idx;
                next_idx = nodes_[curr_idx]->forward[i];
            }
        }

        size_type next0 = nodes_[curr_idx]->forward[0];
        if (next0 != Node::end_index()) {
            const auto& n = nodes_[next0];
            if (!comp_(key, n->data.first) && !comp_(n->data.first, key)) {
                return const_iterator(this, next0);
            }
        }
        return end();
    }

    void clear() {
        *this = skip_list(comp_);
    }

    void swap(skip_list& other) {
        std::swap(comp_, other.comp_);
        nodes_.swap(other.nodes_);
        std::swap(header_index_, other.header_index_);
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
