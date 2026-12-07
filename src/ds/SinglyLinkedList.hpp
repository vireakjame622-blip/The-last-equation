#pragma once

#include <sstream>
#include <string>
#include <vector>

namespace tle::ds {

struct QuestionHistoryRecord {
    int stageNumber = 1;
    std::string question;
    std::string playerAnswer;
    std::string correctAnswer;
    bool isCorrect = false;
};

/// Manually implemented Singly Linked List for mathematics question & answer history.
class QuestionHistory {
public:
    struct Node {
        QuestionHistoryRecord data;
        Node* next = nullptr;

        explicit Node(const QuestionHistoryRecord& rec, Node* nxt = nullptr)
            : data(rec), next(nxt) {}
    };

    QuestionHistory() = default;
    ~QuestionHistory() { Clear(); }

    QuestionHistory(const QuestionHistory&) = delete;
    QuestionHistory& operator=(const QuestionHistory&) = delete;

    void InsertAtBeginning(const QuestionHistoryRecord& record) {
        Node* newNode = new Node(record, head_);
        head_ = newNode;
        if (tail_ == nullptr) {
            tail_ = newNode;
        }
        ++size_;
    }

    void InsertAtEnd(const QuestionHistoryRecord& record) {
        Node* newNode = new Node(record, nullptr);
        if (tail_ == nullptr) {
            head_ = newNode;
            tail_ = newNode;
        } else {
            tail_->next = newNode;
            tail_ = newNode;
        }
        ++size_;
    }

    bool DeleteByStage(int stageNumber) {
        Node* prev = nullptr;
        Node* curr = head_;
        while (curr != nullptr) {
            if (curr->data.stageNumber == stageNumber) {
                if (prev == nullptr) {
                    head_ = curr->next;
                } else {
                    prev->next = curr->next;
                }
                if (curr == tail_) {
                    tail_ = prev;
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

    bool UpdateByStage(int stageNumber, const std::string& newPlayerAnswer, bool newIsCorrect) {
        Node* found = SearchNode(stageNumber);
        if (found == nullptr) {
            return false;
        }
        found->data.playerAnswer = newPlayerAnswer;
        found->data.isCorrect = newIsCorrect;
        return true;
    }

    const QuestionHistoryRecord* Search(int stageNumber) const {
        const Node* curr = head_;
        while (curr != nullptr) {
            if (curr->data.stageNumber == stageNumber) {
                return &curr->data;
            }
            curr = curr->next;
        }
        return nullptr;
    }

    std::vector<QuestionHistoryRecord> ToVector() const {
        std::vector<QuestionHistoryRecord> out;
        out.reserve(static_cast<std::size_t>(size_));
        const Node* curr = head_;
        while (curr != nullptr) {
            out.push_back(curr->data);
            curr = curr->next;
        }
        return out;
    }

    std::string Display() const {
        if (head_ == nullptr) {
            return "(No question history recorded)";
        }
        std::ostringstream oss;
        const Node* curr = head_;
        while (curr != nullptr) {
            oss << "Stage " << curr->data.stageNumber << ": " << curr->data.question
                << " | You: " << curr->data.playerAnswer
                << " | Ans: " << curr->data.correctAnswer
                << " [" << (curr->data.isCorrect ? "CORRECT" : "WRONG") << "]\n";
            curr = curr->next;
        }
        return oss.str();
    }

    void Clear() noexcept {
        Node* curr = head_;
        while (curr != nullptr) {
            Node* nxt = curr->next;
            delete curr;
            curr = nxt;
        }
        head_ = nullptr;
        tail_ = nullptr;
        size_ = 0;
    }

    bool IsEmpty() const noexcept { return size_ == 0; }
    int Size() const noexcept { return size_; }

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    int size_ = 0;

    Node* SearchNode(int stageNumber) const noexcept {
        Node* curr = head_;
        while (curr != nullptr) {
            if (curr->data.stageNumber == stageNumber) {
                return curr;
            }
            curr = curr->next;
        }
        return nullptr;
    }
};

} // namespace tle::ds
