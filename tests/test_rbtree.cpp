// Randomized test of the red-black tree and a check of the main database commands.
// Exits with code 0 when every check passes.

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>

#include "../src/Database.h"
#include "../src/RBTree.h"

static int failures = 0;

#define CHECK(cond)                                                           \
    do {                                                                      \
        if (!(cond)) {                                                        \
            std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n";     \
            ++failures;                                                       \
        }                                                                     \
    } while (0)

// Insert and erase thousands of random keys; after every step the tree must
// hold exactly the same keys as std::set and keep all red-black invariants.
void testRandomOperations() {
    RBTree tree;
    std::set<int> reference;
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> key(1, 2000), op(0, 2);

    for (int step = 0; step < 20000; ++step) {
        int k = key(rng);
        if (op(rng) < 2) {
            bool inserted = tree.insert(k, Student{"n", "f", std::to_string(k), 15.0});
            CHECK(inserted == reference.insert(k).second);
        } else {
            bool erased = tree.erase(k);
            CHECK(erased == (reference.erase(k) == 1));
        }
        if (step % 500 == 0) CHECK(tree.isValid());
    }
    CHECK(tree.isValid());

    std::vector<int> keys;
    tree.inorder([&](const RBTree::Node* n) { keys.push_back(n->stu_id); });
    CHECK(keys == std::vector<int>(reference.begin(), reference.end()));
    if (!reference.empty()) {
        CHECK(tree.minNode()->stu_id == *reference.begin());
        CHECK(tree.maxNode()->stu_id == *reference.rbegin());
    }
}

// Run a few commands and compare the printed output
std::string run(Database& db, void (*fn)(Database&)) {
    std::ostringstream captured;
    auto* old = std::cout.rdbuf(captured.rdbuf());
    fn(db);
    std::cout.rdbuf(old);
    return captured.str();
}

void testDatabase() {
    const char* path = "test_students.db";
    std::remove(path);
    {
        Database db(path);
        CHECK(run(db, [](Database& d) { d.registerStudent("REGISTER NAME: Ali, FAMILY: Ahmadi, ID: 111, GPA: 16.75"); })
              == "SUCCESS => STU_ID: 1000001\n");
        CHECK(run(db, [](Database& d) { d.registerStudent("REGISTER NAME: Sara, FAMILY: Karimi, ID: 222, GPA: 11"); })
              == "SUCCESS => STU_ID: 1000002\n");
        CHECK(run(db, [](Database& d) { d.registerStudent("REGISTER NAME: X, FAMILY: Y, ID: 111, GPA: 10"); })
              == "FAILED => RECORD EXISTS\n");
        CHECK(run(db, [](Database& d) { d.registerStudent("REGISTER NAME: X, FAMILY: Y, ID: 333, GPA: abc"); })
              == "FAILED => INVALID GPA\n");
        CHECK(run(db, [](Database& d) { d.change("1000001", "GPA", "oops"); }) == "FAILED => INVALID GPA\n");

        // Regression: moving a record onto the next free ID must not break later registrations
        CHECK(run(db, [](Database& d) { d.change("1000002", "ID", "1000003"); }) == "SUCCESS\n");
        std::string out = run(db, [](Database& d) { d.registerStudent("REGISTER NAME: Reza, FAMILY: Moradi, ID: 444, GPA: 19"); });
        CHECK(out.rfind("SUCCESS => STU_ID: ", 0) == 0);
        CHECK(db.size() == 3);

        CHECK(run(db, [](Database& d) { d.eraseSuspended(); }).find("Karimi") != std::string::npos);
        CHECK(db.size() == 2);
        db.save();
    }
    {
        Database reloaded(path);            // data must survive save + load
        reloaded.load();
        CHECK(reloaded.size() == 2);
        CHECK(run(reloaded, [](Database& d) { d.findBestGpa(); }).find("NAME: Reza") != std::string::npos);
    }
    std::remove(path);
}

int main() {
    testRandomOperations();
    testDatabase();
    if (failures == 0) std::cout << "All tests passed.\n";
    return failures == 0 ? 0 : 1;
}
