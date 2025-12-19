#pragma once
#include <iostream>
#include <sstream>
#include <string>

class TestRunner {
public:
    int passed = 0;
    int failed = 0;

    void section(const std::string& name) {
        std::cout << "\n[TEST] " << name << "\n";
    }

    void record(bool cond, const char* expr, const char* file, int line, const std::string& msg = "") {
        if(cond) {
            passed++;
        }
        else {
            failed++;
            std::cout << "  FAIL: (" << expr << ") at " << file << ":" << line;
            if(!msg.empty()) std::cout << " — " << msg;
            std::cout << "\n";
        }
    }

    template <typename A, typename B>
    void eq(const A& a, const B& b, const char* expr, const char* file, int line) {
        record(a == b, expr, file, line, "expected equality");
    }

    template <typename A, typename B>
    void ne(const A& a, const B& b, const char* expr, const char* file, int line) {
        record(a != b, expr, file, line, "expected inequality");
    }

    void summary() {
        std::cout << "\n==> Passed: " << passed << ", Failed: " << failed << "\n";
    }
};

#define ASSERT_TRUE(cond)    runner.record((cond), #cond, __FILE__, __LINE__)
#define ASSERT_FALSE(cond)   runner.record(!(cond), #cond, __FILE__, __LINE__)
#define ASSERT_EQ(a,b)       runner.eq((a),(b), #a " == " #b, __FILE__, __LINE__)
#define ASSERT_NE(a,b)       runner.ne((a),(b), #a " != " #b, __FILE__, __LINE__)

// Utility to capture std::cout output produced by functions
struct CoutCapture {
    std::streambuf* old_buf;
    std::ostringstream oss;
    CoutCapture() : old_buf(std::cout.rdbuf()) { std::cout.rdbuf(oss.rdbuf()); }
    ~CoutCapture() { std::cout.rdbuf(old_buf); }
    std::string str() const { return oss.str(); }
};
