#include "../include/paging_manager.h"
#include <iostream>
#include <vector>

using namespace std;

static void banner(const string& title) {
    cout << "\n================ " << title << " ================\n";
}

static void access_sequence(PagingManager& pm, const string& proc, const vector<int>& addrs, const vector<bool>& writes = {}) {
    cout << "\nAccess sequence for " << proc << ":" << endl;
    pm.simulateMemoryAccess(proc, addrs, writes);
    pm.displayPageTable(proc);
    pm.displayFrameTable();
    pm.displayStatistics();
}

int main() {
    banner("PagingManager Simulation");

    // Init
    PagingManager pm1(64, 4); // 16 frames
    pm1.createProcess("P", 10); // 3 pages

    banner("Initial accesses and translations");
    access_sequence(pm1, "P", {0,4,8,0,4,8});
    int phys = pm1.translateAddress("P", 0);
    cout << "Translated VA 0 -> PA " << phys << "\n";
    pm1.visualizeMemory();

    banner("Internal fragmentation");
    cout << "Internal fragmentation: " << pm1.getInternalFragmentation() << " KB\n";

    banner("FIFO replacement on small memory");
    PagingManager pm2(8, 4); // 2 frames
    pm2.setReplacementAlgorithm(FIFO);
    pm2.createProcess("A", 12); // 3 pages
    access_sequence(pm2, "A", {0,4,8});

    banner("LRU replacement on small memory");
    PagingManager pm3(8, 4);
    pm3.setReplacementAlgorithm(LRU);
    pm3.createProcess("B", 12);
    access_sequence(pm3, "B", {0,4,4,8});

    banner("CLOCK replacement on small memory");
    PagingManager pm4(8, 4);
    pm4.setReplacementAlgorithm(CLOCK);
    pm4.createProcess("C", 12);
    access_sequence(pm4, "C", {0,4,4,8});

    banner("OPTIMAL placeholder behavior");
    PagingManager pm5(8, 4);
    pm5.setReplacementAlgorithm(OPTIMAL);
    pm5.createProcess("D", 12);
    access_sequence(pm5, "D", {0,4,8});

    banner("Process removal");
    pm1.removeProcess("P");
    pm1.displayAllPageTables();

    banner("Simulation Complete");

    // Export statistics
    banner("Exporting Statistics");
    pm1.exportStatistics("paging_sim_stats.txt");
    pm2.exportStatistics("paging_sim_fifo_stats.txt");
    pm3.exportStatistics("paging_sim_lru_stats.txt");
    pm4.exportStatistics("paging_sim_clock_stats.txt");

    return 0;
}
