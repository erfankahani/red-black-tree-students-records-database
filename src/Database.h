#pragma once

#include <functional>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

#include "RBTree.h"

// Student database built on three data structures:
//   - RBTree         : STU_ID -> record, ordered        (search / insert / delete in O(log n))
//   - unordered_map  : national ID -> STU_ID            (duplicate check in O(1) on average)
//   - min-heap       : freed STU_IDs, reused smallest-first (O(log n))
//
// Every command prints its result to stdout. The database is loaded from and saved to a text file.
class Database {
public:
    static constexpr int FIRST_ID = 1000001;          // student IDs are 7-digit numbers
    static constexpr double SUSPENDED_GPA = 12.0;     // GPA below this = suspended (0-20 scale)
    static constexpr double MAX_GPA = 20.0;

    explicit Database(std::string path = "students.db");

    void load();
    void save() const;

    // ---- Commands ----
    void findByStuId(const std::string& sidStr) const;               // FIND <stu_id>
    void findBestGpa() const;                                        // FIND BESTGPA
    void findGpaAtLeast(const std::string& xStr) const;              // FIND_GE <gpa>
    void registerStudent(const std::string& line);                   // REGISTER NAME: .., FAMILY: .., ID: .., GPA: ..
    void eraseByStuId(const std::string& sidStr);                    // DELETE <stu_id>
    void eraseSuspended();                                           // DELETE SUSPENDED
    void change(const std::string& sidStr, const std::string& attr,  // CHANGE <stu_id> <NAME|FAMILY|GPA|ID> <value>
                const std::string& value);

    // ---- Helpers (public so main and tests can use them) ----
    static std::string trim(const std::string& s);
    static bool is7digits(const std::string& s);
    static bool parseGpa(const std::string& s, double& out);         // number within [0, MAX_GPA]
    static std::string gpaToStr(double x);                           // "16.75", "18", ...

    std::size_t size() const;

private:
    std::string path_;
    RBTree tree_;
    std::unordered_map<std::string, int> byNatId_;
    std::priority_queue<int, std::vector<int>, std::greater<int>> freeIds_;   // min-heap
    int nextId_ = FIRST_ID;

    int allocStuId();
    void freeStuId(int sid);
    static void printRecord(int stuId, const Student& s);
};
