#pragma once

#include <stdexcept>
#include <vector>

namespace tle::ds {

/// Manually implemented linked-node FIFO Queue (used for upcoming mathematics questions).
template <typename T>
class Queue {
public:
    struct Node {
        T data;
        Node* next = nullptr;

        explicit Node(const T& val) : data(val) {}
    };

    Queue() = default;
    ~Queue() { Clear(); }

    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void Enqueue(const T& value) {
        Node* newNode = new Node(value);
        if (rear_ == nullptr) {
            front_ = newNode;
            rear_ = newNode;
        } else {
            rear_->next = newNode;
            rear_ = newNode;
        }
        ++size_;
    }

    bool Dequeue(T& outValue) {
        if (front_ == nullptr) {
            return false;
        }
        Node* oldFront = front_;
        outValue = oldFront->data;
        front_ = oldFront->next;
        if (front_ == nullptr) {
            rear_ = nullptr;
        }
        delete oldFront;
        --size_;
        return true;
    }

    const T& Front() const {
        if (front_ == nullptr) {
            throw std::out_of_range("Queue::Front called on empty queue");
        }
        return front_->data;
    }

    const T& Rear() const {
        if (rear_ == nullptr) {
            throw std::out_of_range("Queue::Rear called on empty queue");
        }
        return rear_->data;
    }

    bool IsEmpty() const noexcept { return front_ == nullptr; }
    int Size() const noexcept { return size_; }

    std::vector<T> ToVector() const {
        std::vector<T> out;
        out.reserve(static_cast<std::size_t>(size_));
        const Node* curr = front_;
        while (curr != nullptr) {
            out.push_back(curr->data);
            curr = curr->next;
        }
        return out;
    }

    void Clear() noexcept {
        Node* curr = front_;
        while (curr != nullptr) {
            Node* nxt = curr->next;
            delete curr;
            curr = nxt;
        }
        front_ = nullptr;
        rear_ = nullptr;
        size_ = 0;
    }

private:
    Node* front_ = nullptr;
    Node* rear_ = nullptr;
    int size_ = 0;
};

} // namespace tle::ds
