#pragma once

#include <string>
#include <vector>

namespace tle::ds {

struct SessionRecord {
    int sessionId = 1;
    std::string playerName = "Player";
    int stagesCompleted = 0;
    float elapsedTimeSeconds = 0.0f;
    bool escaped = false;
    int score = 0;
};

/// Manually implemented Doubly Linked List for navigating previous gameplay sessions.
class DoublyLinkedList {
public:
    struct Node {
        SessionRecord data;
        Node* prev = nullptr;
        Node* next = nullptr;

        explicit Node(const SessionRecord& rec) : data(rec) {}
    };

    DoublyLinkedList() = default;
    ~DoublyLinkedList() { Clear(); }

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    void InsertAtBeginning(const SessionRecord& record) {
        Node* newNode = new Node(record);
        newNode->next = head_;
        if (head_ != nullptr) {
            head_->prev = newNode;
        } else {
            tail_ = newNode;
        }
        head_ = newNode;
        if (cursor_ == nullptr) {
            cursor_ = head_;
        }
        ++size_;
    }

    void InsertAtEnd(const SessionRecord& record) {
        Node* newNode = new Node(record);
        newNode->prev = tail_;
        if (tail_ != nullptr) {
            tail_->next = newNode;
        } else {
            head_ = newNode;
        }
        tail_ = newNode;
        if (cursor_ == nullptr) {
            cursor_ = tail_;
        }
        ++size_;
    }

    bool DeleteById(int sessionId) {
        Node* curr = head_;
        while (curr != nullptr) {
            if (curr->data.sessionId == sessionId) {
                if (curr->prev != nullptr) {
                    curr->prev->next = curr->next;
                } else {
                    head_ = curr->next;
                }
                if (curr->next != nullptr) {
                    curr->next->prev = curr->prev;
                } else {
                    tail_ = curr->prev;
                }
                if (cursor_ == curr) {
                    cursor_ = (curr->next != nullptr) ? curr->next : curr->prev;
                }
                delete curr;
                --size_;
                return true;
            }
            curr = curr->next;
        }
        return false;
    }

    bool UpdateById(int sessionId, const SessionRecord& updated) {
        Node* curr = head_;
        while (curr != nullptr) {
            if (curr->data.sessionId == sessionId) {
                curr->data = updated;
                curr->data.sessionId = sessionId;
                return true;
            }
            curr = curr->next;
        }
        return false;
    }

    const SessionRecord* SearchById(int sessionId) const noexcept {
        const Node* curr = head_;
        while (curr != nullptr) {
            if (curr->data.sessionId == sessionId) {
                return &curr->data;
            }
            curr = curr->next;
        }
        return nullptr;
    }

    std::vector<SessionRecord> TraverseForward() const {
        std::vector<SessionRecord> out;
        out.reserve(static_cast<std::size_t>(size_));
        const Node* curr = head_;
        while (curr != nullptr) {
            out.push_back(curr->data);
            curr = curr->next;
        }
        return out;
    }

    std::vector<SessionRecord> TraverseBackward() const {
        std::vector<SessionRecord> out;
        out.reserve(static_cast<std::size_t>(size_));
        const Node* curr = tail_;
        while (curr != nullptr) {
            out.push_back(curr->data);
            curr = curr->prev;
        }
        return out;
    }

    // Cursor navigation helpers for the Game History menu
    void ResetCursorToLast() noexcept { cursor_ = tail_; }
    void ResetCursorToFirst() noexcept { cursor_ = head_; }

    const SessionRecord* Current() const noexcept {
        return (cursor_ != nullptr) ? &cursor_->data : nullptr;
    }

    bool MoveNext() noexcept {
        if (cursor_ != nullptr && cursor_->next != nullptr) {
            cursor_ = cursor_->next;
            return true;
        }
        return false;
    }

    bool MovePrev() noexcept {
        if (cursor_ != nullptr && cursor_->prev != nullptr) {
            cursor_ = cursor_->prev;
            return true;
        }
        return false;
    }

    bool HasNext() const noexcept { return cursor_ != nullptr && cursor_->next != nullptr; }
    bool HasPrev() const noexcept { return cursor_ != nullptr && cursor_->prev != nullptr; }

    void Clear() noexcept {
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
