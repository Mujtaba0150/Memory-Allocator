#include "test_utils.h"
#include "../include/memory_manager.h"

int main() {
    TestRunner runner;

    // Basic FIRST_FIT allocation/deallocation
    runner.section("MemoryManager: FIRST_FIT allocate/deallocate");
    MemoryManager mm1(100);
    ASSERT_EQ(mm1.getTotalFreeMemory(), 100);
    ASSERT_EQ(mm1.getLargestFreeBlock(), 100);

    ASSERT_TRUE(mm1.allocate("P1", 30));
    ASSERT_EQ(mm1.getTotalFreeMemory(), 70);
    ASSERT_EQ(mm1.getLargestFreeBlock(), 70);

    ASSERT_TRUE(mm1.allocate("P2", 20));
    ASSERT_EQ(mm1.getTotalFreeMemory(), 50);
    ASSERT_EQ(mm1.getLargestFreeBlock(), 50);

    ASSERT_TRUE(mm1.deallocate("P1"));
    ASSERT_EQ(mm1.getTotalFreeMemory(), 80);
    ASSERT_EQ(mm1.getLargestFreeBlock(), 50); // free blocks are 30 + 50, largest = 50

    ASSERT_TRUE(mm1.deallocate("P2"));
    ASSERT_EQ(mm1.getTotalFreeMemory(), 100);
    ASSERT_EQ(mm1.getLargestFreeBlock(), 100);

    // BEST_FIT behavior
    runner.section("MemoryManager: BEST_FIT selection");
    MemoryManager mm2(100);
    mm2.setAllocationStrategy(BEST_FIT);
    ASSERT_TRUE(mm2.allocate("A", 30)); // layout: [A30][F70]
    ASSERT_TRUE(mm2.allocate("B", 20)); // [A30][B20][F50]
    ASSERT_TRUE(mm2.allocate("C", 10)); // [A30][B20][C10][F40]
    ASSERT_TRUE(mm2.deallocate("B"));    // [A30][F20][C10][F40]
    ASSERT_TRUE(mm2.deallocate("C"));    // [A30][F30][F40] -> but free blocks stay split: [A30][F20][F10][F40]

    // Allocate size 9 should go into 10 (best fit smallest adequate)
    ASSERT_TRUE(mm2.allocate("D", 9));   // uses the 10 block, leaves 1 free
    // Allocate size 15 should go into 20 (next smallest adequate)
    ASSERT_TRUE(mm2.allocate("E", 15));

    // WORST_FIT behavior
    runner.section("MemoryManager: WORST_FIT selection");
    MemoryManager mm3(100);
    mm3.setAllocationStrategy(FIRST_FIT);
    ASSERT_TRUE(mm3.allocate("A", 25)); // [A25][F75]
    ASSERT_TRUE(mm3.allocate("B", 10)); // [A25][B10][F65]
    ASSERT_TRUE(mm3.allocate("C", 15)); // [A25][B10][C15][F50]
    ASSERT_TRUE(mm3.deallocate("B"));   // free 10 in middle
    ASSERT_TRUE(mm3.deallocate("C"));   // free 15 following B -> merge does not happen across allocated

    mm3.setAllocationStrategy(WORST_FIT);
    // Allocate 12 should select the largest free (which is 50 at the end)
    ASSERT_TRUE(mm3.allocate("D", 12));
    ASSERT_EQ(mm3.getLargestFreeBlock(), 53); // 65 became 12+53 after merging

    // Fragmentation metrics
    runner.section("MemoryManager: Fragmentation metrics");
    MemoryManager mm4(64);
    ASSERT_TRUE(mm4.allocate("P", 20)); // [P20][F44]
    ASSERT_EQ(mm4.getTotalFreeMemory(), 44);
    ASSERT_EQ(mm4.getLargestFreeBlock(), 44);
    ASSERT_EQ(mm4.getExternalFragmentation(), 0); // largest == total free

    ASSERT_TRUE(mm4.allocate("Q", 10)); // [P20][Q10][F34]
    ASSERT_EQ(mm4.getExternalFragmentation(), 0);

    // Display functions produce output
    runner.section("MemoryManager: display functions");
    CoutCapture cap1; mm4.displayMemory(); std::string out1 = cap1.str();
    ASSERT_TRUE(out1.find("MEMORY STATE") != std::string::npos);
    CoutCapture cap2; mm4.displayFreeList(); std::string out2 = cap2.str();
    ASSERT_TRUE(out2.find("FREE LIST") != std::string::npos);

    runner.summary();
    return runner.failed == 0 ? 0 : 1;
}
