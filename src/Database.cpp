#include "Database.h"

#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <regex>
#include <sstream>
#include <utility>

using std::cout;
using std::string;

namespace {
const char* NOT_FOUND = "FAILED => NOT FOUND\n";
}

Database::Database(string path) : path_(std::move(path)) {}

// ============================ Helpers ============================

string Database::trim(const string& s) {
    // Remove leading and trailing whitespace (including '\r' from Windows line endings)
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

bool Database::is7digits(const string& s) {
    if (s.size() != 7) return false;
    for (char c : s)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    return true;
}

bool Database::parseGpa(const string& s, double& out) {
    // Accept only a complete number in [0, MAX_GPA]
    try {
        size_t used = 0;
        double v = std::stod(s, &used);
        if (used != s.size() || v < 0.0 || v > MAX_GPA) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

string Database::gpaToStr(double x) {
    // At most 2 decimals, trailing zeros removed: 16.750 -> "16.75", 18.00 -> "18"
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << x;
    string t = oss.str();
    while (!t.empty() && t.back() == '0') t.pop_back();
    if (!t.empty() && t.back() == '.') t.pop_back();
    return t.empty() ? "0" : t;
}

void Database::printRecord(int stuId, const Student& s) {
    cout << "ID: " << s.nat_id << " ,\n"
         << "NAME: " << s.name << " ,\n"
         << "FAMILY: " << s.family << " ,\n"
         << "STU_ID: " << stuId << " ,\n"
         << "GPA: " << gpaToStr(s.gpa) << "\n";
}

std::size_t Database::size() const { return byNatId_.size(); }

// ============================ Student-ID allocation ============================

int Database::allocStuId() {
    // Reuse the smallest freed ID first, otherwise take the next new one.
    // IDs that are already taken (e.g. chosen manually with CHANGE ... ID) are skipped.
    while (!freeIds_.empty()) {
        int id = freeIds_.top();
        freeIds_.pop();
        if (!tree_.search(id)) return id;
    }
    while (tree_.search(nextId_)) ++nextId_;
    return nextId_++;
}

void Database::freeStuId(int sid) {
    if (sid >= FIRST_ID && sid < nextId_) freeIds_.push(sid);
}

// ============================ Persistence ============================
//
// File format:
//   NEXT <next_id>
//   FREE <k> <id_1> ... <id_k>
//   N <n>
//   <stu_id>|<name>|<family>|<nat_id>|<gpa>      (n lines)

void Database::save() const {
    std::ofstream out(path_);
    if (!out) {
        std::cerr << "Warning: could not write " << path_ << "\n";
        return;
    }

    out << "NEXT " << nextId_ << "\n";

    std::vector<int> freeList;
    auto heap = freeIds_;                 // copy, so the real heap is not emptied
    while (!heap.empty()) { freeList.push_back(heap.top()); heap.pop(); }
    out << "FREE " << freeList.size();
    for (int id : freeList) out << " " << id;
    out << "\n";

    out << "N " << size() << "\n";
    out << std::setprecision(15);
    tree_.inorder([&](const RBTree::Node* n) {
        out << n->stu_id << "|" << n->s.name << "|" << n->s.family << "|"
            << n->s.nat_id << "|" << n->s.gpa << "\n";
    });
}

void Database::load() {
    std::ifstream in(path_);
    if (!in) return;                      // no file yet: start with an empty database

    tree_.clearAll();
    byNatId_.clear();
    freeIds_ = {};
    nextId_ = FIRST_ID;

    string tag;
    if (in >> tag && tag == "NEXT") in >> nextId_;

    if (in >> tag && tag == "FREE") {
        size_t k = 0;
        in >> k;
        for (size_t i = 0; i < k; ++i) {
            int id;
            if (in >> id) freeIds_.push(id);
        }
    }

    if (in >> tag && tag == "N") {
        size_t n = 0;
        in >> n;
        string line;
        std::getline(in, line);           // rest of the "N" line
        for (size_t i = 0; i < n && std::getline(in, line); ++i) {
            // Split "stu_id|name|family|nat_id|gpa"
            std::vector<string> parts;
            std::stringstream ss(trim(line));
            string field;
            while (std::getline(ss, field, '|')) parts.push_back(field);
            if (parts.size() != 5) continue;            // skip malformed lines

            try {
                int sid = std::stoi(parts[0]);
                Student s{parts[1], parts[2], parts[3], std::stod(parts[4])};
                if (tree_.insert(sid, s)) byNatId_[s.nat_id] = sid;
            } catch (...) {
                continue;                               // skip lines with bad numbers
            }
        }
    }

    if (nextId_ < FIRST_ID) nextId_ = FIRST_ID;         // guard against a corrupted file
}

// ============================ Commands ============================

void Database::findByStuId(const string& sidStr) const {
    const RBTree::Node* n = is7digits(sidStr) ? tree_.search(std::stoi(sidStr)) : nullptr;
    if (!n) { cout << NOT_FOUND; return; }
    printRecord(n->stu_id, n->s);
}

void Database::findBestGpa() const {
    // GPA is not the tree key, so this is a full O(n) scan. Ties go to the smallest STU_ID.
    const RBTree::Node* best = nullptr;
    tree_.inorder([&](const RBTree::Node* n) {
        if (!best || n->s.gpa > best->s.gpa) best = n;
    });
    if (!best) { cout << NOT_FOUND; return; }
    printRecord(best->stu_id, best->s);
}

void Database::findGpaAtLeast(const string& xStr) const {
    double x;
    if (!parseGpa(trim(xStr), x)) { cout << "FAILED => INVALID GPA\n"; return; }

    std::vector<const RBTree::Node*> result;
    tree_.inorder([&](const RBTree::Node* n) {
        if (n->s.gpa >= x) result.push_back(n);
    });
    if (result.empty()) { cout << NOT_FOUND; return; }

    for (size_t i = 0; i < result.size(); ++i) {
        printRecord(result[i]->stu_id, result[i]->s);
        if (i + 1 < result.size()) cout << "------------------------\n";
    }
}

void Database::registerStudent(const string& line) {
    // REGISTER NAME: <name>, FAMILY: <family>, ID: <national id>, GPA: <gpa>
    static const std::regex pattern(
        R"(REGISTER\s+NAME\s*:\s*([^,]+),\s*FAMILY\s*:\s*([^,]+),\s*ID\s*:\s*([^,]+),\s*GPA\s*:\s*([^\s,]+)\s*)",
        std::regex::icase);

    std::smatch m;
    if (!std::regex_match(line, m, pattern)) { cout << "FAILED => BAD FORMAT\n"; return; }

    Student s;
    s.name = trim(m[1].str());
    s.family = trim(m[2].str());
    s.nat_id = trim(m[3].str());
    if (!parseGpa(trim(m[4].str()), s.gpa)) { cout << "FAILED => INVALID GPA\n"; return; }

    if (byNatId_.count(s.nat_id)) { cout << "FAILED => RECORD EXISTS\n"; return; }

    int sid = allocStuId();
    tree_.insert(sid, s);
    byNatId_[s.nat_id] = sid;
    cout << "SUCCESS => STU_ID: " << sid << "\n";
}

void Database::eraseByStuId(const string& sidStr) {
    RBTree::Node* n = is7digits(sidStr) ? tree_.search(std::stoi(sidStr)) : nullptr;
    if (!n) { cout << NOT_FOUND; return; }

    int sid = n->stu_id;
    byNatId_.erase(n->s.nat_id);
    tree_.erase(sid);
    freeStuId(sid);
    cout << "SUCCESS\n";
}

void Database::eraseSuspended() {
    // Collect first, then delete: the tree must not change while it is being traversed
    std::vector<std::pair<int, Student>> suspended;
    tree_.inorder([&](const RBTree::Node* n) {
        if (n->s.gpa < SUSPENDED_GPA) suspended.push_back({n->stu_id, n->s});
    });
    if (suspended.empty()) { cout << NOT_FOUND; return; }

    cout << "SUCCESS, DELETED RECORDS:\n";
    for (const auto& [sid, s] : suspended) {
        cout << "NAME: " << s.name << " , FAMILY: " << s.family
             << " , ID: " << s.nat_id << " , GPA: " << gpaToStr(s.gpa) << "\n";
        byNatId_.erase(s.nat_id);
        tree_.erase(sid);
        freeStuId(sid);
    }
}

void Database::change(const string& sidStr, const string& attr, const string& value) {
    RBTree::Node* n = is7digits(sidStr) ? tree_.search(std::stoi(sidStr)) : nullptr;
    if (!n) { cout << NOT_FOUND; return; }

    const string v = trim(value);

    if (attr == "NAME") {
        n->s.name = v;
    } else if (attr == "FAMILY") {
        n->s.family = v;
    } else if (attr == "GPA") {
        double gpa;
        if (!parseGpa(v, gpa)) { cout << "FAILED => INVALID GPA\n"; return; }
        n->s.gpa = gpa;
    } else if (attr == "ID") {
        // Change the STUDENT ID. The tree is keyed by it, so the record is re-inserted.
        if (!is7digits(v)) { cout << "FAILED => INVALID STU_ID\n"; return; }
        int oldSid = n->stu_id;
        int newSid = std::stoi(v);
        if (tree_.search(newSid)) { cout << "FAILED => RECORD EXISTS\n"; return; }

        Student s = n->s;                 // copy before the node is deleted
        tree_.erase(oldSid);
        tree_.insert(newSid, s);
        byNatId_[s.nat_id] = newSid;
        freeStuId(oldSid);
    } else {
        cout << "FAILED => UNKNOWN FIELD\n";
        return;
    }
    cout << "SUCCESS\n";
}
