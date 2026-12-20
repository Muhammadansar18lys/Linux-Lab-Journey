/*
 * ============================================================================
 *   helper.cpp  -  separate program started by the toolkit through exec()
 * ----------------------------------------------------------------------------
 *   Build : g++ -Wall -Extra -std=c++17 -o helper helper.cpp
 *   Usage : ./helper                 -> prints a greeting
 *           ./helper <student file>  -> prints a report of the student records
 *
 *   Its PID is the SAME as the child that called exec(): exec() does not create
 *   a new process, it only replaces the program running inside it.
 * ============================================================================
 */
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>

int main(int argc, char* argv[]) {
    std::cout << "Hello from the executed program!" << std::endl;
    std::cout << "  [helper] running with PID " << getpid() << " (parent PID " << getppid() << ")" << std::endl;

    if (argc < 2) return 0;                       // nothing else to do

    std::ifstream in(argv[1]);
    if (!in) {
        std::cerr << "  [helper] Error: cannot open '" << argv[1] << "'" << std::endl;
        return 2;                                 // non-zero exit status = failure
    }

    std::cout << "  [helper] Student report for: " << argv[1] << std::endl;
    std::cout << "  ---------------------------------------------------------" << std::endl;
    std::string line;
    int records = 0, totalMarks = 0;
    bool header = true;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;      // skip comments
        if (header) { header = false; continue; }           // skip CSV header
        std::stringstream ss(line);
        std::string roll, name, course, marks;
        std::getline(ss, roll, ',');
        std::getline(ss, name, ',');
        std::getline(ss, course, ',');
        std::getline(ss, marks, ',');
        std::cout << "  " << roll << "  " << name;
        for (size_t i = name.size(); i < 16; ++i) std::cout << ' ';
        std::cout << course << "  " << marks << std::endl;
        ++records;
        totalMarks += std::stoi(marks);
    }
    std::cout << "  ---------------------------------------------------------" << std::endl;
    std::cout << "  [helper] Records: " << records;
    if (records > 0) std::cout << "   Average marks: " << (totalMarks / records);
    std::cout << std::endl;
    return 0;
}
