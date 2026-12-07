#include "core/LevelManager.hpp"
#include "core/QuestionManager.hpp"
#include "core/SaveData.hpp"
#include "ds/BinarySearchTree.hpp"
#include "ds/CircularLinkedList.hpp"
#include "ds/DoublyLinkedList.hpp"
#include "ds/Queue.hpp"
#include "ds/SinglyLinkedList.hpp"
#include "ds/SortingAlgorithms.hpp"
#include "ds/Stack.hpp"

#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

using namespace tle;
using namespace tle::ds;

namespace {

void WalkToPoint(LevelManager& level, float targetX, float targetZ, int maxSteps = 240) {
    for (int i = 0; i < maxSteps; ++i) {
        const Vec3f pos = level.GetPlayer().Position();
        const float dx = targetX - pos.x;
        const float dz = targetZ - pos.z;
        if (std::sqrt(dx * dx + dz * dz) <= 0.35f) {
            break;
        }
        const float targetYaw = std::atan2(dx, -dz);
        PlayerInput in{};
        in.lookDeltaX = NormalizeAngle(targetYaw - level.GetPlayer().Yaw());
        in.moveForward = 1.0f;
        in.sprint = true;
        level.Step(in, false, 0.05f);
    }
}

void LookAtPoint(LevelManager& level, Vec3f target) {
    const Vec3f eye = level.GetPlayer().EyePosition();
    const float dx = target.x - eye.x;
    const float dz = target.z - eye.z;
    const float targetYaw = std::atan2(dx, -dz);
    PlayerInput turn{};
    turn.lookDeltaX = NormalizeAngle(targetYaw - level.GetPlayer().Yaw());
    level.Step(turn, false, 0.016f);
}

void TestSinglyLinkedListQuestionHistory() {
    QuestionHistory hist;
    assert(hist.IsEmpty() && hist.Size() == 0);
    assert(hist.Search(1) == nullptr);
    assert(!hist.DeleteByStage(1));

    // Single node insert & delete
    hist.InsertAtBeginning(QuestionHistoryRecord{1, "2+2=?", "4", "4", true});
    assert(hist.Size() == 1);
    assert(hist.Search(1) != nullptr);
    assert(hist.DeleteByStage(1));
    assert(hist.IsEmpty());

    // Multiple nodes: InsertAtBeginning, InsertAtEnd, Update, Search, Delete, Display, Clear
    hist.InsertAtEnd(QuestionHistoryRecord{2, "5-3=?", "2", "2", true});
    hist.InsertAtBeginning(QuestionHistoryRecord{1, "1+1=?", "3", "2", false});
    hist.InsertAtEnd(QuestionHistoryRecord{3, "3x4=?", "12", "12", true});
    assert(hist.Size() == 3);
    assert(hist.UpdateByStage(1, "2", true));
    assert(hist.Search(1)->isCorrect);
    assert(hist.DeleteByStage(2));
    assert(hist.Size() == 2);
    assert(!hist.Display().empty());
    hist.Clear();
    assert(hist.IsEmpty());
}

void TestDoublyLinkedListSessionHistory() {
    DoublyLinkedList dll;
    assert(dll.IsEmpty() && dll.Current() == nullptr);
    assert(!dll.DeleteById(1));

    dll.InsertAtBeginning(SessionRecord{1, "A", 3, 40.0f, false, 300});
    assert(dll.Size() == 1);
    assert(dll.SearchById(1) != nullptr);

    dll.InsertAtEnd(SessionRecord{2, "B", 10, 95.0f, true, 1405});
    dll.InsertAtEnd(SessionRecord{3, "C", 5, 50.0f, false, 500});
    assert(dll.Size() == 3);

    // Forward & backward traversal
    const auto fwd = dll.TraverseForward();
    const auto bwd = dll.TraverseBackward();
    assert(fwd.size() == 3 && bwd.size() == 3);
    assert(fwd[0].sessionId == 1 && fwd[2].sessionId == 3);
    assert(bwd[0].sessionId == 3 && bwd[2].sessionId == 1);

    // Update & cursor navigation
    assert(dll.UpdateById(2, SessionRecord{2, "B_Updated", 10, 80.0f, true, 1420}));
    assert(dll.SearchById(2)->playerName == "B_Updated");

    dll.ResetCursorToFirst();
    assert(dll.Current()->sessionId == 1);
    assert(dll.MoveNext() && dll.Current()->sessionId == 2);
    assert(dll.MovePrev() && dll.Current()->sessionId == 1);

    assert(dll.DeleteById(2));
    assert(dll.Size() == 2);
    dll.Clear();
    assert(dll.IsEmpty());
}

void TestCircularLinkedListPracticeMode() {
    CircularLinkedList cll;
    assert(cll.IsEmpty() && cll.IsCircularLinkValid());
    assert(cll.Current() == nullptr);

    Question q1{1, "1+1=?", "2", {"2", "3", "4"}, 0};
    Question q2{2, "5-2=?", "3", {"1", "3", "5"}, 1};
    Question q3{3, "4x2=?", "8", {"6", "8", "10"}, 1};

    // Single node circularity
    cll.Insert(q1);
    assert(cll.Size() == 1 && cll.IsCircularLinkValid());
    assert(cll.AdvanceNext()->prompt == "1+1=?");

    // Multi-node circular traversal
    cll.Insert(q2);
    cll.Insert(q3);
    assert(cll.Size() == 3 && cll.IsCircularLinkValid());
    const auto loop = cll.TraverseCircular(5);
    assert(loop.size() == 5);
    assert(loop[0].prompt == "1+1=?" && loop[3].prompt == "1+1=?" && loop[4].prompt == "5-2=?");

    // Search, Update, Delete
    assert(cll.SearchByPrompt("5-2=?") != nullptr);
    Question q2New{2, "5-2=?", "3", {"2", "3", "4"}, 1};
    assert(cll.UpdateByPrompt("5-2=?", q2New));
    assert(cll.DeleteByPrompt("5-2=?"));
    assert(cll.Size() == 2 && cll.IsCircularLinkValid());
    cll.Clear();
    assert(cll.IsEmpty());
}

void TestStackAndQueue() {
    Stack<int> st;
    assert(st.IsEmpty() && st.Size() == 0);
    int val = 0;
    assert(!st.Pop(val));

    st.Push(1);
    st.Push(2);
    st.Push(3);
    assert(st.Size() == 3 && st.Peek() == 3);
    const auto rev = st.ToReverseOrderVector();
    assert(rev.size() == 3 && rev[0] == 3 && rev[1] == 2 && rev[2] == 1);
    assert(st.Pop(val) && val == 3);
    assert(st.Pop(val) && val == 2);
    st.Clear();
    assert(st.IsEmpty());

    Queue<int> q;
    assert(q.IsEmpty() && q.Size() == 0);
    assert(!q.Dequeue(val));

    q.Enqueue(10);
    q.Enqueue(20);
    q.Enqueue(30);
    assert(q.Size() == 3 && q.Front() == 10 && q.Rear() == 30);
    assert(q.Dequeue(val) && val == 10);
    assert(q.Front() == 20 && q.Rear() == 30);
    q.Clear();
    assert(q.IsEmpty());
}

void TestSortingAlgorithmsEquivalence() {
    const std::vector<LeaderboardEntry> base = {
        {"Alice", 5, 60.0f, 500},
        {"Bob", 10, 120.0f, 1380},
        {"Cara", 10, 95.0f, 1405},
        {"Dan", 5, 45.0f, 500},
        {"Eve", 0, 12.0f, 0}
    };

    for (int c = 0; c < 3; ++c) {
        const auto crit = static_cast<SortCriteria>(c);
        auto b = base;
        auto s = base;
        auto i = base;
        BubbleSort(b, crit);
        SelectionSort(s, crit);
        InsertionSort(i, crit);
        assert(b.size() == base.size());
        for (std::size_t idx = 0; idx < base.size(); ++idx) {
            assert(b[idx].playerName == s[idx].playerName);
            assert(b[idx].playerName == i[idx].playerName);
        }
    }

    // Verify StagesAndTime ranking: Cara (10, 95s) before Bob (10, 120s) before Dan (5, 45s)
    auto ranked = base;
    InsertionSort(ranked, SortCriteria::StagesAndTime);
    assert(ranked[0].playerName == "Cara");
    assert(ranked[1].playerName == "Bob");
    assert(ranked[2].playerName == "Dan");
}

void TestBinarySearchTreeOperationsAndDuplicates() {
    BinarySearchTree bst;
    assert(bst.IsEmpty() && bst.FindMinimum() == nullptr && bst.FindMaximum() == nullptr);
    assert(!bst.Delete(100));

    // Insert including duplicate score (500)
    bst.Insert(LeaderboardEntry{"Root", 5, 50.0f, 500});
    bst.Insert(LeaderboardEntry{"Low", 2, 30.0f, 200});
    bst.Insert(LeaderboardEntry{"High", 10, 90.0f, 1410});
    bst.Insert(LeaderboardEntry{"Dup500", 5, 40.0f, 500});
    bst.Insert(LeaderboardEntry{"Mid", 7, 70.0f, 700});
    assert(bst.Size() == 5);

    assert(bst.FindMinimum()->score == 200);
    assert(bst.FindMaximum()->score == 1410);
    assert(bst.Search(700) != nullptr);
    assert(bst.SearchAll(500).size() == 2); // Both duplicate records preserved

    const auto in = bst.InorderTraversal();
    const auto pre = bst.PreorderTraversal();
    const auto post = bst.PostorderTraversal();
    assert(in.size() == 5 && pre.size() == 5 && post.size() == 5);
    assert(in[0].score == 200 && in[4].score == 1410);

    // Delete leaf (700), 1-child/2-child (500)
    assert(bst.Delete(700));
    assert(bst.Delete(500));
    assert(bst.Size() == 3);
    assert(bst.Search(500) != nullptr); // Duplicate still present!
    bst.Clear();
    assert(bst.IsEmpty());
}

void TestGameplayIntegrationWithDS() {
    LevelManager level;
    level.SetSeed(999u);
    assert(level.LoadQuestionsFromFile("assets/questions.txt") ||
           level.LoadQuestionsFromFile("../assets/questions.txt"));
    level.StartNewGame();

    assert(level.UpcomingQuestionsQueue().Size() == 5);
    assert(level.CompletedStagesStack().IsEmpty());
    assert(level.GetQuestionHistory().IsEmpty());

    // Clear all 5 stages (topics 6..10) via correct doors and verify Stack, Queue, and SLL update per stage
    for (int s = 0; s < LevelManager::kTotalStages; ++s) {
        const float zBase = -static_cast<float>(s) * 22.0f;
        WalkToPoint(level, 0.0f, zBase - 6.0f);

        int correctIdx = -1;
        for (int k = 0; k < 3; ++k) {
            const int idx = s * 3 + k;
            if (level.Doors()[static_cast<std::size_t>(idx)].IsCorrect()) {
                correctIdx = idx;
                break;
            }
        }
        assert(correctIdx >= 0);
        const Vec3f doorCenter = level.Doors()[static_cast<std::size_t>(correctIdx)].Center();
        WalkToPoint(level, doorCenter.x, doorCenter.z + 1.4f);
        LookAtPoint(level, doorCenter);
        level.Step(PlayerInput{}, true, 0.016f);

        for (int i = 0; i < 20; ++i) {
            level.Step(PlayerInput{}, false, 0.05f);
        }
        WalkToPoint(level, doorCenter.x, zBase - 17.5f);
        assert(level.CompletedStagesStack().Size() == s + 1);
        assert(level.UpcomingQuestionsQueue().Size() == 5 - (s + 1));
        assert(level.GetQuestionHistory().Size() == s + 1);

        WalkToPoint(level, 0.0f, zBase - 17.5f);
        WalkToPoint(level, 0.0f, zBase - 22.0f);
    }

    const Vec3f gate = level.EscapeGatePosition();
    WalkToPoint(level, gate.x, gate.z + 1.0f);
    assert(level.Outcome() == GameOutcome::Escaped);

    // Restart resets Queue, Stack, and SLL cleanly
    level.StartNewGame();
    assert(level.UpcomingQuestionsQueue().Size() == 5);
    assert(level.CompletedStagesStack().IsEmpty());
    assert(level.GetQuestionHistory().IsEmpty());
}

void TestWrongDoorHauntedRoomStillWorks() {
    LevelManager level;
    level.SetSeed(12345u);
    level.StartNewGame();
    WalkToPoint(level, 0.0f, -6.0f);

    int wrongIdx = -1;
    for (int i = 0; i < 3; ++i) {
        if (!level.Doors()[static_cast<std::size_t>(i)].IsCorrect()) {
            wrongIdx = i;
            break;
        }
    }
    const Door& wrongDoor = level.Doors()[static_cast<std::size_t>(wrongIdx)];
    WalkToPoint(level, wrongDoor.Center().x, wrongDoor.Center().z + 1.4f);
    LookAtPoint(level, wrongDoor.Center());
    level.Step(PlayerInput{}, true, 0.016f);
    assert(!level.GetGhost().IsVisible());

    for (int i = 0; i < 20; ++i) level.Step(PlayerInput{}, false, 0.05f);
    WalkToPoint(level, wrongDoor.Center().x, wrongDoor.Center().z - 2.0f, 60);
    assert(level.Outcome() == GameOutcome::TrappedInHauntedRoom);
    assert(level.GetGhost().IsVisible());
    assert(level.GetQuestionHistory().Size() == 1);
    assert(!level.GetQuestionHistory().Search(1)->isCorrect);

    for (int i = 0; i < 120; ++i) {
        level.Step(PlayerInput{}, false, 0.05f);
        if (level.Outcome() == GameOutcome::Caught) break;
    }
    assert(level.Outcome() == GameOutcome::Caught);
}

void TestHistoryAndLeaderboardFilePersistence() {
    const std::string histFile = "test_history_tmp.txt";
    const std::string lbFile = "test_lb_tmp.txt";

    DoublyLinkedList dll;
    dll.InsertAtEnd(SessionRecord{1, "Virak", 10, 82.0f, true, 1418});
    dll.InsertAtEnd(SessionRecord{2, "Bunheng", 4, 35.0f, false, 400});
    assert(SaveManager::SaveHistory(histFile, dll));

    DoublyLinkedList loadedDll;
    SaveManager::LoadHistory(histFile, loadedDll);
    assert(loadedDll.Size() == 2);
    assert(loadedDll.SearchById(1)->playerName == "Virak");

    std::vector<LeaderboardEntry> lb = {
        {"Virak", 10, 82.0f, 1418},
        {"Bunheng", 4, 35.0f, 400}
    };
    assert(SaveManager::SaveLeaderboard(lbFile, lb));
    BinarySearchTree bst;
    const auto loadedLb = SaveManager::LoadLeaderboard(lbFile, &bst);
    assert(loadedLb.size() == 2 && bst.Size() == 2);

    std::remove(histFile.c_str());
    std::remove(lbFile.c_str());
}

} // namespace

int main() {
    TestSinglyLinkedListQuestionHistory();
    TestDoublyLinkedListSessionHistory();
    TestCircularLinkedListPracticeMode();
    TestStackAndQueue();
    TestSortingAlgorithmsEquivalence();
    TestBinarySearchTreeOperationsAndDuplicates();
    TestGameplayIntegrationWithDS();
    TestWrongDoorHauntedRoomStillWorks();
    TestHistoryAndLeaderboardFilePersistence();
    std::cout << "All Data Structures & TheLastEquationTests passed!" << std::endl;
    return 0;
}
