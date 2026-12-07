#pragma once

#include "core/Question.hpp"

#include <string>
#include <vector>

namespace tle::ds {

/// Manually implemented Circular Linked List for Practice Mode questions (tail->next == head).
class CircularLinkedList {
public:
    struct Node {
        Question data;
        Node* next = nullptr;

        explicit Node(const Question& q) : data(q) {}
    };

    CircularLinkedList() = default;
    ~CircularLinkedList() { Clear(); }

    CircularLinkedList(const CircularLinkedList&) = delete;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;

    void Insert(const Question& question) {
        Node* newNode = new Node(question);
        if (head_ == nullptr) {
            head_ = newNode;
            tail_ = newNode;
            newNode->next = head_; // Single node points to itself
            cursor_ = head_;
        } else {
            tail_->next = newNode;
            tail_ = newNode;
            tail_->next = head_;   // Last node always points back to first node
        }
        ++size_;
    }

    bool DeleteByPrompt(const std::string& prompt) {
        if (head_ == nullptr) {
            return false;
        }
        Node* curr = head_;
        Node* prev = tail_;
        for (int i = 0; i < size_; ++i) {
            if (curr->data.prompt == prompt) {
                if (size_ == 1) {
                    delete curr;
                    head_ = nullptr;
                    tail_ = nullptr;
                    cursor_ = nullptr;
                    size_ = 0;
                    return true;
                }
                if (curr == head_) {
                    head_ = curr->next;
                    tail_->next = head_;
                } else if (curr == tail_) {
                    tail_ = prev;
                    tail_->next = head_;
                } else {
                    prev->next = curr->next;
                }
                if (cursor_ == curr) {
                    cursor_ = curr->next;
                }
                delete curr;
                --size_;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    bool UpdateByPrompt(const std::string& prompt, const Question& updated) {
        if (head_ == nullptr) {
            return false;
        }
        Node* curr = head_;
        for (int i = 0; i < size_; ++i) {
            if (curr->data.prompt == prompt) {
                curr->data = updated;
                return true;
            }
            curr = curr->next;
        }
        return false;
    }

    const Question* SearchByPrompt(const std::string& prompt) const noexcept {
        if (head_ == nullptr) {
            return nullptr;
        }
        const Node* curr = head_;
        for (int i = 0; i < size_; ++i) {
            if (curr->data.prompt == prompt) {
                return &curr->data;
            }
            curr = curr->next;
        }
        return nullptr;
    }

    std::vector<Question> TraverseCircular(int steps) const {
        std::vector<Question> out;
        if (head_ == nullptr || steps <= 0) {
            return out;
        }
        out.reserve(static_cast<std::size_t>(steps));
        const Node* curr = head_;
        for (int i = 0; i < steps; ++i) {
            out.push_back(curr->data);
            curr = curr->next;
        }
        return out;
    }

    const Question* Current() const noexcept {
        return (cursor_ != nullptr) ? &cursor_->data : nullptr;
    }

    const Question* AdvanceNext() noexcept {
        if (cursor_ == nullptr) {
            return nullptr;
        }
        cursor_ = cursor_->next;
        return &cursor_->data;
    }

    bool IsCircularLinkValid() const noexcept {
        if (head_ == nullptr) return tail_ == nullptr;
        return tail_ != nullptr && tail_->next == head_;
    }

    void Clear() noexcept {
        if (head_ == nullptr) {
            return;
        }
        tail_->next = nullptr; // Break circle before linear deletion
        Node* curr = head_;
        while (curr != nullptr) {
            Node* nxt = curr->next;
            delete curr;
            curr = nxt;
        }
        head_ = nullptr;
        tail_ = nullptr;
        cursor_ = nullptr;
        size_ = 0;
    }

    bool IsEmpty() const noexcept { return size_ == 0; }
    int Size() const noexcept { return size_; }

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    Node* cursor_ = nullptr;
    int size_ = 0;
};

} // namespace tle::ds
