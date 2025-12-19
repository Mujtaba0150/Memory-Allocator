#include "test_utils.h"
#include "../include/paging_manager.h"

static void fill_process_pages(PagingManager& pm, const std::string& name, int pages, int page_size) {
    for(int i = 0; i < pages; ++i) {
        pm.accessPage(name, i * page_size); // read access to page i
    }
}

int main() {
    TestRunner runner;

    // Initialization and process creation
    runner.section("PagingManager: init and process creation");
    PagingManager pm1(64, 4); // 16 frames of 4KB
    ASSERT_TRUE(pm1.createProcess("P", 10)); // 3 pages
    auto pt = pm1.getPageTable("P");
    ASSERT_TRUE(pt != nullptr);
    ASSERT_EQ(pt->num_pages, 3);

    // Page access and hits/faults
    runner.section("PagingManager: accessPage + translateAddress");
    ASSERT_TRUE(pm1.accessPage("P", 0));    // page 0 -> fault
    ASSERT_TRUE(pm1.accessPage("P", 4));    // page 1 -> fault
    ASSERT_TRUE(pm1.accessPage("P", 8));    // page 2 -> fault
    int hits_faults_total = pm1.getPageFaults() + pm1.getPageHits();
    ASSERT_EQ(pm1.getPageFaults(), 3);

    // Subsequent hits
    ASSERT_TRUE(pm1.accessPage("P", 0));
    ASSERT_TRUE(pm1.accessPage("P", 4));
    ASSERT_TRUE(pm1.accessPage("P", 8));
    ASSERT_TRUE(pm1.getPageHits() >= 3);

    // Translate valid address
    int phys0 = pm1.translateAddress("P", 0);
    ASSERT_NE(phys0, -1);

    // Statistics and visualization
    runner.section("PagingManager: stats and tables");
    CoutCapture cap1; pm1.displayPageTable("P");
    ASSERT_TRUE(cap1.str().find("PAGE TABLE") != std::string::npos);
    CoutCapture cap2; pm1.displayFrameTable();
    ASSERT_TRUE(cap2.str().find("FRAME TABLE") != std::string::npos);
    CoutCapture cap3; pm1.displayStatistics();
    ASSERT_TRUE(cap3.str().find("STATISTICS") != std::string::npos);
    CoutCapture cap4; pm1.visualizeMemory();
    ASSERT_TRUE(cap4.str().find("MEMORY VISUALIZATION") != std::string::npos);

    // Internal fragmentation should account for unused in last page
    int internal = pm1.getInternalFragmentation();
    ASSERT_TRUE(internal >= 0);

    // Replacement algorithms behavior on small memory
    runner.section("PagingManager: FIFO replacement");
    PagingManager pm2(8, 4); // 2 frames total
    pm2.setReplacementAlgorithm(FIFO);
    ASSERT_TRUE(pm2.createProcess("A", 12)); // 3 pages
    // Load pages 0 and 1 (fill frames)
    ASSERT_TRUE(pm2.accessPage("A", 0));
    ASSERT_TRUE(pm2.accessPage("A", 4));
    int faults_before = pm2.getPageFaults();
    // Access page 2 triggers replacement; one of 0 or 1 evicted
    ASSERT_TRUE(pm2.accessPage("A", 8));
    ASSERT_TRUE(pm2.getPageFaults() == faults_before + 1);

    runner.section("PagingManager: LRU replacement");
    PagingManager pm3(8, 4); // 2 frames
    pm3.setReplacementAlgorithm(LRU);
    ASSERT_TRUE(pm3.createProcess("B", 12));
    // Access pages 0 and 1
    ASSERT_TRUE(pm3.accessPage("B", 0));
    ASSERT_TRUE(pm3.accessPage("B", 4));
    // Make page 1 most recent
    ASSERT_TRUE(pm3.accessPage("B", 4));
    int faults_b = pm3.getPageFaults();
    // Access page 2 should evict least recently used (page 0)
    ASSERT_TRUE(pm3.accessPage("B", 8));
    ASSERT_TRUE(pm3.getPageFaults() == faults_b + 1);

    runner.section("PagingManager: CLOCK replacement");
    PagingManager pm4(8, 4); // 2 frames
    pm4.setReplacementAlgorithm(CLOCK);
    ASSERT_TRUE(pm4.createProcess("C", 12));
    ASSERT_TRUE(pm4.accessPage("C", 0));
    ASSERT_TRUE(pm4.accessPage("C", 4));
    // Access one page to set referenced bit true for it
    ASSERT_TRUE(pm4.accessPage("C", 4));
    int faults_c = pm4.getPageFaults();
    // Next access to third page should clear referenced on one pass and then evict
    ASSERT_TRUE(pm4.accessPage("C", 8));
    ASSERT_TRUE(pm4.getPageFaults() == faults_c + 1);

    runner.section("PagingManager: OPTIMAL placeholder");
    PagingManager pm5(8, 4); // 2 frames
    pm5.setReplacementAlgorithm(OPTIMAL);
    ASSERT_TRUE(pm5.createProcess("D", 12));
    ASSERT_TRUE(pm5.accessPage("D", 0));
    ASSERT_TRUE(pm5.accessPage("D", 4));
    int faults_d = pm5.getPageFaults();
    // Access another page to force a replacement using default victim
    ASSERT_TRUE(pm5.accessPage("D", 8));
    ASSERT_TRUE(pm5.getPageFaults() == faults_d + 1);

    // Process removal
    runner.section("PagingManager: removeProcess");
    ASSERT_TRUE(pm1.removeProcess("P"));
    ASSERT_TRUE(pm1.getPageTable("P") == nullptr);

    runner.summary();
    return runner.failed == 0 ? 0 : 1;
}
