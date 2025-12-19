#include "../include/memory_manager.h"
#include <iostream>
#include <vector>

using namespace std;

static void banner(const string& title) {
    cout << "\n================ " << title << " ================\n";
}

int main() {
    banner("MemoryManager Simulation");

    // FIRST_FIT scenario
    banner("FIRST_FIT allocate/deallocate");
    MemoryManager mm1(100);
    mm1.displayMemory();
    mm1.allocate("P1", 30);
    mm1.allocate("P2", 20);
    mm1.displayMemory();
    mm1.deallocate("P1");
    mm1.displayMemory();
    mm1.deallocate("P2");
    mm1.displayFreeList();

    // BEST_FIT scenario
    banner("BEST_FIT selection");
    MemoryManager mm2(100);
    mm2.setAllocationStrategy(BEST_FIT);
    mm2.allocate("A", 30); // [A30][F70]
    mm2.allocate("B", 20); // [A30][B20][F50]
    mm2.allocate("C", 10); // [A30][B20][C10][F40]
    mm2.deallocate("B");    // create holes
    mm2.deallocate("C");
    mm2.displayMemory();
    mm2.allocate("D", 9);   // should choose smallest adequate hole
    mm2.allocate("E", 15);
    mm2.displayMemory();

    // WORST_FIT scenario
    banner("WORST_FIT selection");
    MemoryManager mm3(100);
    mm3.allocate("A", 25);
    mm3.allocate("B", 10);
    mm3.allocate("C", 15);
    mm3.deallocate("B");
    mm3.deallocate("C");
    mm3.setAllocationStrategy(WORST_FIT);
    mm3.allocate("D", 12); // uses largest free block
    mm3.displayMemory();

    // Fragmentation metrics demo
    banner("Fragmentation metrics");
    MemoryManager mm4(64);
    mm4.allocate("P", 20);
    mm4.displayMemory();
    mm4.allocate("Q", 10);
    mm4.displayMemory();

    banner("Simulation Complete");

    // Export statistics
    banner("Exporting Statistics");
    mm1.exportStatistics("memory_sim_firstfit_stats.txt");
    mm2.exportStatistics("memory_sim_bestfit_stats.txt");
    mm3.exportStatistics("memory_sim_worstfit_stats.txt");
    mm4.exportStatistics("memory_sim_fragmentation_stats.txt");

    return 0;
}
