#include "../include/memory_manager.h"
#include "../include/compaction_manager.h"
#include <iostream>

using namespace std;

static void banner(const string& title) {
    cout << "\n================ " << title << " ================\n";
}

int main() {
    banner("CompactionManager Simulation");

    MemoryManager mm(100);
    CompactionManager cm(&mm);

    banner("Setup allocations and process table");
    mm.allocate("P1", 20); cm.addProcess("P1", 20, 0);
    mm.allocate("P2", 30); cm.addProcess("P2", 30, 20);
    mm.allocate("P3", 10); cm.addProcess("P3", 10, 50);
    mm.displayMemory();
    cm.displayProcessTable();

    banner("Create fragmentation and visualize");
    mm.deallocate("P1");
    mm.deallocate("P3");
    mm.displayMemory();
    cm.visualizeMemorySegments();

    banner("Fragmentation stats");
    cm.displayFragmentationStats();

    banner("Perform compaction");
    cm.performCompaction();
    cm.displayProcessTable();

    banner("Simulate fragmentation types");
    cm.simulateInternalFragmentation();
    cm.simulateExternalFragmentation();

    banner("Cleanup");
    cm.removeProcess("P1");
    cm.removeProcess("P3");
    cm.displayProcessTable();

    banner("Simulation Complete");

    // Export statistics
    banner("Exporting Statistics");
    mm.exportStatistics("compaction_sim_memory_stats.txt");
    cm.exportStatistics("compaction_sim_stats.txt");

    return 0;
}
