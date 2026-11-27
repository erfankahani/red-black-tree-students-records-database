# Student Database with a Red-Black Tree (C++)

**Data Structures course project · Erfan Kahani**

A command-line **student records database** written in C++17. At its core is a **red-black tree implemented from scratch**. Records are stored by student ID, and every lookup, insert and delete takes **O(log n)** time. The database supports registration, search, updates and deletion, and is saved to a text file between runs.

## Data Structures

| Structure | Used for | Complexity |
|---|---|---|
| **Red-black tree** (hand-written) | Main index: `STU_ID → record`, kept in sorted order | search / insert / delete **O(log n)** |
| **Hash map** (`std::unordered_map`) | `national ID → STU_ID`, to block duplicate students | O(1) on average |
| **Min-heap** (`std::priority_queue`) | Freed student IDs, reused smallest first | O(log n) |

The red-black tree supports the classic CLRS operations: rotations, the 3-case insert fix-up, the 4-case delete fix-up, and a shared black `NIL` sentinel. An `isValid()` method checks every red-black property and is used by the tests.

## Commands

The program reads one command per line from standard input:

| Command | Description |
|---|---|
| `REGISTER NAME: <name>, FAMILY: <family>, ID: <national id>, GPA: <gpa>` | Add a student. Prints the assigned 7-digit `STU_ID` |
| `FIND <stu_id>` | Show one student |
| `FIND BESTGPA` | Show the student with the highest GPA |
| `FIND_GE <gpa>` | Show every student with GPA ≥ the given value |
| `CHANGE <stu_id> NAME\|FAMILY\|GPA <value>` | Update a field |
| `CHANGE <stu_id> ID <new_stu_id>` | Move a record to a new student ID |
| `DELETE <stu_id>` | Delete one student |
| `DELETE SUSPENDED` | Delete every student with GPA < 12 |
| `END` | Save and exit |

GPA is on a **0–20 scale**. A command that fails prints `FAILED => <reason>`, for example `NOT FOUND`, `RECORD EXISTS`, `BAD FORMAT` or `INVALID GPA`.

### Example

```text
> REGISTER NAME: Ali, FAMILY: Ahmadi, ID: 0012345678, GPA: 16.75
SUCCESS => STU_ID: 1000001
> FIND 1000001
ID: 0012345678 ,
NAME: Ali ,
FAMILY: Ahmadi ,
STU_ID: 1000001 ,
GPA: 16.75
> DELETE SUSPENDED
FAILED => NOT FOUND
```

A longer demo is in [`examples/sample_commands.txt`](examples/sample_commands.txt).

## Build and Run

**With g++ (Linux / macOS / Windows with MinGW):**
```bash
g++ -std=c++17 -O2 src/*.cpp -o student_db
./student_db < examples/sample_commands.txt
```

**With CMake:**
```bash
cmake -B build
cmake --build build
./build/student_db                     # interactive; type END to save and quit
```

The data is saved to `students.db` in the current folder. To use a different file, pass its name: `./student_db my_data.db`.

## Tests

`tests/test_rbtree.cpp` does two things:
- It runs **20,000 random inserts and deletes**, compares the tree with `std::set` after each one, and checks every red-black property along the way.
- It tests the database commands: registration, duplicate detection, invalid GPA, ID changes, deleting suspended students, and saving and loading.

```bash
g++ -std=c++17 tests/test_rbtree.cpp src/RBTree.cpp src/Database.cpp -o run_tests && ./run_tests
# or: cd build && ctest
```

## Project Structure

```
├── src/
│   ├── Student.h        # Student record
│   ├── RBTree.h/.cpp    # Red-black tree
│   ├── Database.h/.cpp  # Database logic, ID allocation, save and load
│   └── main.cpp         # Command-line interface
├── tests/
│   └── test_rbtree.cpp
├── examples/
│   └── sample_commands.txt
├── CMakeLists.txt
└── README.md
```

## Database File Format

```text
NEXT 1000005                     # next new student ID
FREE 1 1000004                   # freed IDs waiting to be reused
N 3                              # number of records
1000001|Ali|Ahmadi|0012345678|17.5
...
```
