#pragma once

#include "ds/SortingAlgorithms.hpp"

#include <vector>

namespace tle::ds {

/// Manually implemented Binary Search Tree keyed by `score` (supports duplicate scores without loss).
class BinarySearchTree {
public:
    struct Node {
        LeaderboardEntry data;
        Node* left = nullptr;
        Node* right = nullptr;

        explicit Node(const LeaderboardEntry& entry) : data(entry) {}
    };

    BinarySearchTree() = default;
    ~BinarySearchTree() { Clear(); }

    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;

    void Insert(const LeaderboardEntry& entry) {
        root_ = InsertRec(root_, entry);
        ++size_;
    }

    /// Searches for the first node matching `score`.
    const LeaderboardEntry* Search(int score) const noexcept {
        const Node* curr = root_;
        while (curr != nullptr) {
            if (score == curr->data.score) {
                return &curr->data;
            }
            if (score < curr->data.score) {
                curr = curr->left;
            } else {
                curr = curr->right;
            }
        }
        return nullptr;
    }

    /// Returns all records matching `score` (handles duplicate scores).
    std::vector<LeaderboardEntry> SearchAll(int score) const {
        std::vector<LeaderboardEntry> out;
        SearchAllRec(root_, score, out);
        return out;
    }

    /// Deletes one record matching `score` (supports leaf, 1-child, and 2-children cases).
    bool Delete(int score) {
        bool deleted = false;
        root_ = DeleteRec(root_, score, deleted);
        if (deleted) {
            --size_;
        }
        return deleted;
    }

    const LeaderboardEntry* FindMinimum() const noexcept {
        const Node* minNode = FindMinNode(root_);
        return (minNode != nullptr) ? &minNode->data : nullptr;
    }

    const LeaderboardEntry* FindMaximum() const noexcept {
        if (root_ == nullptr) return nullptr;
        const Node* curr = root_;
        while (curr->right != nullptr) {
            curr = curr->right;
        }
        return &curr->data;
    }

    std::vector<LeaderboardEntry> InorderTraversal() const {
        std::vector<LeaderboardEntry> out;
        out.reserve(static_cast<std::size_t>(size_));
        InorderRec(root_, out);
        return out;
    }

    std::vector<LeaderboardEntry> PreorderTraversal() const {
        std::vector<LeaderboardEntry> out;
        out.reserve(static_cast<std::size_t>(size_));
        PreorderRec(root_, out);
        return out;
    }

    std::vector<LeaderboardEntry> PostorderTraversal() const {
        std::vector<LeaderboardEntry> out;
        out.reserve(static_cast<std::size_t>(size_));
        PostorderRec(root_, out);
        return out;
    }

    void Clear() noexcept {
        ClearRec(root_);
        root_ = nullptr;
        size_ = 0;
    }

    bool IsEmpty() const noexcept { return root_ == nullptr; }
    int Size() const noexcept { return size_; }

private:
    Node* root_ = nullptr;
    int size_ = 0;

    static Node* InsertRec(Node* node, const LeaderboardEntry& entry) {
        if (node == nullptr) {
            return new Node(entry);
        }
        // Duplicate scores go to the right subtree so no player record is ever lost.
        if (entry.score < node->data.score) {
            node->left = InsertRec(node->left, entry);
        } else {
            node->right = InsertRec(node->right, entry);
        }
        return node;
    }

    static void SearchAllRec(const Node* node, int score, std::vector<LeaderboardEntry>& out) {
        if (node == nullptr) return;
        if (score < node->data.score) {
            SearchAllRec(node->left, score, out);
        } else {
            if (node->data.score == score) {
                out.push_back(node->data);
            }
            SearchAllRec(node->right, score, out);
        }
    }

    static Node* FindMinNode(Node* node) noexcept {
        Node* curr = node;
        while (curr != nullptr && curr->left != nullptr) {
            curr = curr->left;
        }
        return curr;
    }

    static Node* DeleteRec(Node* node, int score, bool& deleted) {
        if (node == nullptr) {
            return nullptr;
        }
        if (score < node->data.score) {
            node->left = DeleteRec(node->left, score, deleted);
        } else if (score > node->data.score) {
            node->right = DeleteRec(node->right, score, deleted);
        } else {
            deleted = true;
            // Case 1 & 2: Leaf or single child
            if (node->left == nullptr) {
                Node* rightChild = node->right;
                delete node;
                return rightChild;
            }
            if (node->right == nullptr) {
                Node* leftChild = node->left;
                delete node;
                return leftChild;
            }
            // Case 3: Two children — replace with inorder successor (min in right subtree)
            Node* succ = FindMinNode(node->right);
            node->data = succ->data;
            bool dummy = false;
            node->right = DeleteRec(node->right, succ->data.score, dummy);
        }
        return node;
    }

    static void InorderRec(const Node* node, std::vector<LeaderboardEntry>& out) {
        if (node == nullptr) return;
        InorderRec(node->left, out);
        out.push_back(node->data);
        InorderRec(node->right, out);
    }

    static void PreorderRec(const Node* node, std::vector<LeaderboardEntry>& out) {
        if (node == nullptr) return;
        out.push_back(node->data);
        PreorderRec(node->left, out);
        PreorderRec(node->right, out);
    }

    static void PostorderRec(const Node* node, std::vector<LeaderboardEntry>& out) {
        if (node == nullptr) return;
        PostorderRec(node->left, out);
        PostorderRec(node->right, out);
        out.push_back(node->data);
    }

    static void ClearRec(Node* node) noexcept {
        if (node == nullptr) return;
        ClearRec(node->left);
        ClearRec(node->right);
        delete node;
    }
};

} // namespace tle::ds
