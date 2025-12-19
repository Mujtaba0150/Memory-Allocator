#include "test_utils.h"
#include "../include/memory_manager.h"
#include "../include/compaction_manager.h"

int main() {
    TestRunner runner;
    runner.section("CompactionManager: add/remove and compaction");

    MemoryManager mm(100);
    CompactionManager cm(&mm);

    // Create some allocations and corresponding process table entries
    ASSERT_TRUE(mm.allocate("P1", 20)); // [P1 20][F80]
    cm.addProcess("P1", 20, 0);
    ASSERT_TRUE(mm.allocate("P2", 30)); // [P1 20][P2 30][F50]
    cm.addProcess("P2", 30, 20);

    // Deallocate P1 to create a hole at start
    ASSERT_TRUE(mm.deallocate("P1"));   // [F20][P2 30][F50]

    // Perform compaction should move P2 to address 0
    ASSERT_TRUE(cm.performCompaction());

    auto table = cm.getProcessTable();
    bool foundP2 = false;
    for(const auto& p : table) {
        if(p.name == "P2") {
            foundP2 = true;
            ASSERT_EQ(p.old_address, 20);
            ASSERT_EQ(p.new_address, 0);
        }
    }
    ASSERT_TRUE(foundP2);

    // Compaction count increments
    ASSERT_EQ(cm.getCompactionCount(), 1);

    // Remove process entry
    cm.removeProcess("P1");
    table = cm.getProcessTable();
    bool hasP1 = false;
    for(const auto& p : table) if(p.name == "P1") hasP1 = true;
    ASSERT_FALSE(hasP1);

    runner.section("CompactionManager: fragmentation stats & visualization");
    CoutCapture cap1; cm.displayFragmentationStats();
    ASSERT_TRUE(cap1.str().find("FRAGMENTATION STATISTICS") != std::string::npos);

    CoutCapture cap2; cm.visualizeMemorySegments();
    ASSERT_TRUE(cap2.str().find("MEMORY VISUALIZATION") != std::string::npos);

    // Simulations (output only)
    CoutCapture cap3; cm.simulateInternalFragmentation();
    ASSERT_TRUE(cap3.str().find("Internal fragmentation") != std::string::npos);
    CoutCapture cap4; cm.simulateExternalFragmentation();
    ASSERT_TRUE(cap4.str().find("External fragmentation") != std::string::npos);

    // Display process table
    CoutCapture cap5; cm.displayProcessTable();
    ASSERT_TRUE(cap5.str().find("PROCESS TABLE") != std::string::npos);

    runner.summary();
    return runner.failed == 0 ? 0 : 1;
}
