#pragma once

#include <string>

// One student record. The student ID (STU_ID) is not stored here:
// it is the key of the red-black tree node that holds the record.
struct Student {
    std::string name;
    std::string family;
    std::string nat_id;   // national ID, unique per student
    double gpa = 0.0;     // on a 0-20 scale
};
