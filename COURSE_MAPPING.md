# COURSE_MAPPING.md — Data Structures & C++ Concepts in *The Last Equation*

This document maps all university **C++ Programming** and **Data Structures & Algorithms (DSA)** concepts implemented in **The Last Equation** to their exact source files, game purpose, complexity analysis, and presentation Q&A.

---

## 1. Summary Table

| Concept | Game Purpose | Source File | Time Complexity (Core Ops) | Space |
| --- | --- | --- | --- | --- |
| **Singly Linked List (SLL)** | Question & answer history (`QuestionHistory`) | `src/ds/SinglyLinkedList.hpp` | Insert head/tail: $O(1)$, Search/Delete/Update: $O(n)$ | $O(n)$ |
| **Doubly Linked List (DLL)** | Previous session navigation (`Game History` menu) | `src/ds/DoublyLinkedList.hpp` | Insert head/tail: $O(1)$, Next/Prev: $O(1)$, Search/Delete: $O(n)$ | $O(n)$ |
| **Circular Linked List (CLL)** | Infinite question loop in `Practice Mode` | `src/ds/CircularLinkedList.hpp` | Insert: $O(1)$, AdvanceNext: $O(1)$, Search/Delete: $O(n)$ | $O(n)$ |
| **Stack (LIFO)** | Reverse-order completed stage history | `src/ds/Stack.hpp` | Push: $O(1)$, Pop: $O(1)$, Peek: $O(1)$ | $O(n)$ |
| **Queue (FIFO)** | Upcoming challenge question progression | `src/ds/Queue.hpp` | Enqueue: $O(1)$, Dequeue: $O(1)$, Front/Rear: $O(1)$ | $O(n)$ |
| **Bubble / Selection / Insertion Sort** | Leaderboard ranking (Stages+Time, Time, Score) | `src/ds/SortingAlgorithms.hpp` | $O(n^2)$ worst/avg; Insertion best: $O(n)$ | $O(1)$ |
| **Binary Search Tree (BST)** | Leaderboard search, Min/Max, & traversals | `src/ds/BinarySearchTree.hpp` | Avg Insert/Search/Delete: $O(\log n)$, Worst: $O(n)$ | $O(n)$ |

---

## 2. Detailed Data Structure Breakdown

### A. Singly Linked List — `QuestionHistory`
- **File:** [SinglyLinkedList.hpp](file:///c:/Users/CADT/OneDrive%20-%20Cambodia%20Academy%20of%20Digital%20Technology/PREPARE-Y2/The%20last%20equation/src/ds/SinglyLinkedList.hpp)
- **Purpose:** Records every stage question attempted by the player (`stageNumber`, `question`, `playerAnswer`, `correctAnswer`, `isCorrect`) during a run and displays it on the Game Over / Victory screens.
- **Diagram:**
  ```text
  head_ -> [Stage 1 | next] -> [Stage 2 | next] -> [Stage 3 | nullptr] <- tail_
  ```
- **Operations:** `InsertAtBeginning`, `InsertAtEnd`, `DeleteByStage`, `UpdateByStage`, `Search`, `Display`, `Clear`.

### B. Doubly Linked List — `DoublyLinkedList`
- **File:** [DoublyLinkedList.hpp](file:///c:/Users/CADT/OneDrive%20-%20Cambodia%20Academy%20of%20Digital%20Technology/PREPARE-Y2/The%20last%20equation/src/ds/DoublyLinkedList.hpp)
- **Purpose:** Stores past gameplay sessions (`history.txt`) and powers the **Game History** menu with `<< PREVIOUS` (`MovePrev()`) and `NEXT >>` (`MoveNext()`) cursor navigation.
- **Diagram:**
  ```text
  nullptr <- [Session 1] <-> [Session 2] <-> [Session 3] -> nullptr
               ^                                 ^
             head_                             tail_
  ```
- **Operations:** `InsertAtBeginning`, `InsertAtEnd`, `DeleteById`, `UpdateById`, `SearchById`, `TraverseForward`, `TraverseBackward`, `Clear`.

### C. Circular Linked List — `CircularLinkedList`
- **File:** [CircularLinkedList.hpp](file:///c:/Users/CADT/OneDrive%20-%20Cambodia%20Academy%20of%20Digital%20Technology/PREPARE-Y2/The%20last%20equation/src/ds/CircularLinkedList.hpp)
- **Purpose:** Powers **Practice Mode** (no ghosts), allowing players to answer or skip mathematics questions in an endless loop (`tail_->next == head_`).
- **Diagram:**
  ```text
  +--> [Q1 | next] -> [Q2 | next] -> [Q3 | next] --+
  |                                                |
  +------------------------------------------------+
  ```
- **Operations:** `Insert`, `DeleteByPrompt`, `UpdateByPrompt`, `SearchByPrompt`, `TraverseCircular`, `AdvanceNext`, `Clear` (breaks `tail_->next = nullptr` before deleting nodes to prevent infinite loops).

### D. Stack (LIFO) — `Stack<int>`
- **File:** [Stack.hpp](file:///c:/Users/CADT/OneDrive%20-%20Cambodia%20Academy%20of%20Digital%20Technology/PREPARE-Y2/The%20last%20equation/src/ds/Stack.hpp)
- **Purpose:** Pushes each completed stage number (`1, 2, ...`) in `LevelManager` and displays completed-stage history in **reverse order** (`S10 -> S9 -> ... -> S1`) without mutating actual progress.
- **Operations:** `Push`, `Pop`, `Peek`, `IsEmpty`, `Size`, `ToReverseOrderVector`, `Clear`.

### E. Queue (FIFO) — `Queue<Question>`
- **File:** [Queue.hpp](file:///c:/Users/CADT/OneDrive%20-%20Cambodia%20Academy%20of%20Digital%20Technology/PREPARE-Y2/The%20last%20equation/src/ds/Queue.hpp)
- **Purpose:** Enqueues all 10 stage questions at `LevelManager::StartNewGame()`. `CurrentQuestion()` reads `Front()`, and `Dequeue()` only executes after the player physically walks through the correct door. Reset cleanly on restart.
- **Operations:** `Enqueue`, `Dequeue`, `Front`, `Rear`, `IsEmpty`, `Size`, `Clear`.

### F. Manual Sorting Algorithms — `BubbleSort`, `SelectionSort`, `InsertionSort`
- **File:** [SortingAlgorithms.hpp](file:///c:/Users/CADT/OneDrive%20-%20Cambodia%20Academy of Digital Technology/PREPARE-Y2/The last equation/src/ds/SortingAlgorithms.hpp)
- **Purpose:** Ranks `LeaderboardEntry` records in the **Leaderboard** menu by `Stages + Fastest Time`, `Fastest Time`, or `Highest Score`. All three manual algorithms use the shared `ComesBefore()` comparator and produce identical sorted output.

### G. Binary Search Tree — `BinarySearchTree`
- **File:** [BinarySearchTree.hpp](file:///c:/Users/CADT/OneDrive%20-%20Cambodia%20Academy%20of%20Digital%20Technology/PREPARE-Y2/The%20last%20equation/src/ds/BinarySearchTree.hpp)
- **Purpose:** Indexes `LeaderboardEntry` records by `score`. Duplicate scores are placed in the right subtree (`entry.score >= node->data.score`) so no player record is lost, and `SearchAll(score)` retrieves every matching player. The Leaderboard screen lets users inspect **Inorder** (sorted ascending by score), **Preorder**, and **Postorder** traversals as well as **FindMinimum** and **FindMaximum**.
- **Deletion Cases Handled:** Leaf node, 1-child node, and 2-children node (replaced by inorder successor from right subtree).

---

## 3. Core C++ & OOP Concepts

- **Abstraction & Inheritance & Polymorphism:**
  - `Entity` (`src/core/Entity.hpp`) is an abstract base class with pure virtual `Update(float dt)` overridden by `Player` and `Ghost`.
  - `QuestionSource` (`src/core/Question.hpp`) is an abstract interface overridden by `QuestionManager` and `ProceduralQuestionSource`.
- **Memory Management:** Every linked list, stack, queue, and tree manually allocates nodes with `new` and frees them in `Clear()` and `~Destructor()`, with copy constructors/assignment operators deleted (`= delete`) to prevent double deletion or dangling pointers.
- **File I/O:** `assets/questions.txt`, `savegame.txt`, `history.txt`, and `leaderboard.txt` store plain-text data (never raw pointers) and reconstruct the DLL and BST on startup.

---

## 4. Possible Lecturer Questions & Answers

1. **Q: Why did you use a Queue for questions instead of just an array index?**  
   **A:** A FIFO Queue enforces strict sequential progression: `Front()` always gives the current stage's question, and `Dequeue()` only advances when the player physically enters the correct door. Restarting calls `Clear()` and re-enqueues all stages.
2. **Q: How do you prevent an infinite loop when deleting your Circular Linked List?**  
   **A:** In `CircularLinkedList::Clear()`, we first set `tail_->next = nullptr` to break the cycle, then traverse and `delete` nodes until `nullptr`.
3. **Q: How does your Binary Search Tree handle duplicate scores?**  
   **A:** Scores strictly less than the node go left (`<`), while equal or greater scores go right (`>=`). `SearchAll(score)` traverses both equal matches and the right subtree so duplicate records are never lost.
4. **Q: Why did you delete copy constructors on your linked structures?**  
   **A:** Because each class manages raw heap-allocated `Node*` pointers. Deleting copy construction/assignment prevents shallow copies that would cause double-free bugs.
5. **Q: What is the difference between Bubble, Selection, and Insertion Sort in your Leaderboard?**  
   **A:** All three are $O(n^2)$ worst-case and $O(1)$ space and produce identical rankings via `ComesBefore()`, but Selection Sort minimizes swaps ($O(n)$ swaps), while Insertion Sort runs in $O(n)$ when the leaderboard is nearly sorted.
