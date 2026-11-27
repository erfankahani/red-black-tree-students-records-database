// Student Database — command-line interface
//
// Reads one command per line from standard input until END (or end of input),
// then saves the database to disk.
//
// Usage:  student_db [database_file]          (default: students.db)

#include <iostream>
#include <sstream>
#include <string>

#include "Database.h"

namespace {

// Everything after the first word of the line, trimmed
std::string argumentsAfter(const std::string& line, const std::string& cmd) {
    return Database::trim(line.substr(cmd.size()));
}

}  // namespace

int main(int argc, char* argv[]) {
    Database db(argc > 1 ? argv[1] : "students.db");
    db.load();

    std::string raw;
    while (std::getline(std::cin, raw)) {
        const std::string line = Database::trim(raw);
        if (line.empty()) continue;

        std::string cmd;
        std::istringstream(line) >> cmd;            // first word = command

        if (cmd == "FIND") {
            const std::string arg = argumentsAfter(line, cmd);
            if (arg == "BESTGPA") db.findBestGpa();
            else                  db.findByStuId(arg);
        } else if (cmd == "FIND_GE") {
            db.findGpaAtLeast(argumentsAfter(line, cmd));
        } else if (cmd == "REGISTER") {
            db.registerStudent(line);
        } else if (cmd == "DELETE") {
            const std::string arg = argumentsAfter(line, cmd);
            if (arg == "SUSPENDED") db.eraseSuspended();
            else                    db.eraseByStuId(arg);
        } else if (cmd == "CHANGE") {
            // CHANGE <stu_id> <field> <new value...>
            std::istringstream ss(argumentsAfter(line, cmd));
            std::string sid, field, value;
            ss >> sid >> field;
            std::getline(ss, value);
            db.change(sid, field, value);
        } else if (cmd == "END") {
            break;
        } else {
            std::cout << "FAILED => UNKNOWN COMMAND\n";
        }
    }

    db.save();
    std::cout << "PROGRAM ENDED\n";
    return 0;
}
