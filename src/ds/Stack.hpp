#pragma once

#include <stdexcept>
#include <vector>

namespace tle::ds {

/// Manually implemented linked-node LIFO Stack (used to track completed challenge stages).
template <typename T>
class Stack {
public:
    struct Node {
        T data;
        Node* next = nullptr;

        explicit Node(const T& val, Node* nxt = nullptr) : data(val), next(nxt) {}
    };

    Stack() = default;
    ~Stack() { Clear(); }

    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void Push(const T& value) {
        top_ = new Node(value, top_);
        ++size_;
    }

    bool Pop(T& outValue) {
        if (top_ == nullptr) {
            return false;
        }
        Node* oldTop = top_;
        outValue = oldTop->data;
        top_ = oldTop->next;
        delete oldTop;
        --size_;
        return true;
    }

    const T& Peek() const {
        if (top_ == nullptr) {
            throw std::out_of_range("Stack::Peek called on empty stack");
        }
        return top_->data;
    }

    bool IsEmpty() const noexcept { return top_ == nullptr; }
    int Size() const noexcept { return size_; }

    /// Returns elements from top to bottom (reverse completion order) without modifying the stack.
    std::vector<T> ToReverseOrderVector() const {
        std::vector<T> out;
        out.reserve(static_cast<std::size_t>(size_));
        const Node* curr = top_;
        while (curr != nullptr) {
            out.push_back(curr->data);
            curr = curr->next;
        }
        return out;
    }

    void Clear() noexcept {
        Node* curr = top_;
        while (curr != nullptr) {
            Node* nxt = curr->next;
            delete curr;
            curr = nxt;
        }
        top_ = nullptr;
        size_ = 0;
    }

private:
    Node* top_ = nullptr;
    int size_ = 0;
};

} // namespace tle::ds
