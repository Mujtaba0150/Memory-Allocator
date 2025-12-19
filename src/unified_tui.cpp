#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <iomanip>
#include "../include/paging_manager.h"
#include "../include/memory_manager.h"
#include "../include/compaction_manager.h"

using namespace std;

void clearInputBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void displayMainMenu() {
    cout << "\n";
    cout << "╔════════════════════════════════════════════════════════════╗\n";
    cout << "║           UNIFIED MEMORY MANAGEMENT SYSTEM - TUI            ║\n";
    cout << "╠════════════════════════════════════════════════════════════╣\n";
    cout << "║ SELECT SUBSYSTEM:                                          ║\n";
    cout << "║                                                            ║\n";
    cout << "║  1. PAGING SYSTEM                                          ║\n";
    cout << "║     (Virtual memory management with page replacement)      ║\n";
    cout << "║                                                            ║\n";
    cout << "║  2. MEMORY MANAGEMENT SYSTEM                               ║\n";
    cout << "║     (Contiguous allocation with fragmentation)             ║\n";
    cout << "║                                                            ║\n";
    cout << "║  3. COMPACTION SYSTEM                                      ║\n";
    cout << "║     (Memory compaction and fragmentation analysis)         ║\n";
    cout << "║                                                            ║\n";
    cout << "║  4. SYSTEM INFORMATION & HELP                              ║\n";
    cout << "║  0. EXIT                                                   ║\n";
    cout << "╚════════════════════════════════════════════════════════════╝\n";
}

void displaySystemInfo() {
    cout << "\n╔════════════════════════════════════════════════════════════╗\n";
    cout << "║              UNIFIED MEMORY MANAGEMENT SYSTEM              ║\n";
    cout << "╠════════════════════════════════════════════════════════════╣\n";
    cout << "║ SUBSYSTEMS:                                                ║\n";
    cout << "║                                                            ║\n";
    cout << "║ 1. PAGING SYSTEM                                           ║\n";
    cout << "║    • Uses virtual memory with fixed-size pages and frames  ║\n";
    cout << "║    • Implements page replacement algorithms (FIFO, LRU)    ║\n";
    cout << "║    • Eliminates external fragmentation                     ║\n";
    cout << "║    • Handles page faults automatically                     ║\n";
    cout << "║                                                            ║\n";
    cout << "║ 2. MEMORY MANAGEMENT                                       ║\n";
    cout << "║    • Allocates contiguous memory blocks to processes       ║\n";
    cout << "║    • Supports multiple allocation strategies               ║\n";
    cout << "║    • Tracks memory fragmentation                           ║\n";
    cout << "║    • Merges free blocks automatically                      ║\n";
    cout << "║                                                            ║\n";
    cout << "║ 3. COMPACTION SYSTEM                                       ║\n";
    cout << "║    • Performs memory compaction to reduce fragmentation    ║\n";
    cout << "║    • Tracks process movement during compaction             ║\n";
    cout << "║    • Analyzes fragmentation statistics                     ║\n";
    cout << "║    • Works with the memory management system               ║\n";
    cout << "║                                                            ║\n";
    cout << "║ All systems support exporting statistics to files!         ║\n";
    cout << "╚════════════════════════════════════════════════════════════╝\n";
}

// ==================== PAGING SYSTEM ====================

void displayPagingMenu() {
    auto menuLine = [](const string& text) {
        cout << "║ " << left << setw(58) << text << "║\n";
        };

    cout << "\n";
    cout << "╔════════════════════════════════════════════════════════════╗\n";
    menuLine("PAGING SYSTEM - MENU");
    cout << "╠════════════════════════════════════════════════════════════╣\n";
    menuLine("PROCESS MANAGEMENT");
    menuLine(" 1. Create New Process");
    menuLine(" 2. Remove Process");
    menuLine(" 3. List All Processes");
    menuLine("");
    menuLine("MEMORY ACCESS");
    menuLine(" 4. Access Page (Single Address)");
    menuLine(" 5. Simulate Memory Access Sequence");
    menuLine(" 6. Translate Virtual to Physical Address");
    menuLine("");
    menuLine("DISPLAY & VISUALIZATION");
    menuLine(" 7. Display Page Table (Specific Process)");
    menuLine(" 8. Display All Page Tables");
    menuLine(" 9. Display Frame Table");
    menuLine("10. Visualize Memory Layout");
    menuLine("11. Display Statistics");
    menuLine("");
    menuLine("CONFIGURATION");
    menuLine("12. Change Page Replacement Algorithm");
    menuLine("13. Reset Statistics");
    menuLine("");
    menuLine("ANALYSIS");
    menuLine("14. Analyze Fragmentation");
    menuLine("15. Show Memory Utilization");
    menuLine("16. Export Statistics to File");
    menuLine("");
    menuLine(" 0. Return to Main Menu");
    cout << "╚════════════════════════════════════════════════════════════╝\n";
}

void displayPagingStatus(PagingManager& pm) {
    cout << "\n┌─────────────────── SYSTEM STATUS ──────────────────────┐\n";
    cout << "│ Free Frames: " << left << setw(3) << pm.getFreeFrames()
        << " | Memory Utilization: " << fixed << setprecision(1)
        << pm.getMemoryUtilization() << "%";
    if(pm.getPageFaults() + pm.getPageHits() > 0) {
        cout << " | Fault Rate: " << pm.getPageFaultRate() << "%";
    }
    cout << " │\n";
    cout << "└────────────────────────────────────────────────────────┘\n";
}

void pagingCreateProcess(PagingManager& pm) {
    cout << "\n=== CREATE NEW PROCESS ===\n";
    string process_name;
    int process_size;

    cout << "Enter process name: ";
    cin >> process_name;
    cout << "Enter process size (KB): ";
    cin >> process_size;

    if(cin.fail() || process_size <= 0) {
        cout << "Error: Invalid process size!\n";
        clearInputBuffer();
        return;
    }

    if(pm.createProcess(process_name, process_size)) {
        cout << "Process created successfully!\n";
    }
    else {
        cout << "Failed to create process.\n";
    }
}

void pagingRemoveProcess(PagingManager& pm) {
    cout << "\n=== REMOVE PROCESS ===\n";
    string process_name;
    cout << "Enter process name to remove: ";
    cin >> process_name;

    if(pm.removeProcess(process_name)) {
        cout << "✓ Process removed successfully!\n";
    }
    else {
        cout << "✗ Failed to remove process.\n";
    }
}

void pagingAccessPage(PagingManager& pm) {
    cout << "\n=== ACCESS PAGE ===\n";
    string process_name;
    int virtual_address;
    char access_type;

    cout << "Enter process name: ";
    cin >> process_name;
    cout << "Enter virtual address (KB): ";
    cin >> virtual_address;

    if(cin.fail() || virtual_address < 0) {
        cout << "Error: Invalid address!\n";
        clearInputBuffer();
        return;
    }

    cout << "Access type (R for Read, W for Write): ";
    cin >> access_type;

    bool is_write = (access_type == 'W' || access_type == 'w');

    cout << "\n--- Performing " << (is_write ? "WRITE" : "READ")
        << " access to virtual address " << virtual_address << " ---\n";

    if(pm.accessPage(process_name, virtual_address, is_write)) {
        cout << "✓ Access successful!\n";
        int physical_addr = pm.translateAddress(process_name, virtual_address);
        if(physical_addr >= 0) {
            cout << "Physical Address: " << physical_addr << " KB\n";
        }
    }
    else {
        cout << "✗ Access failed!\n";
    }
}

void pagingSimulateAccess(PagingManager& pm) {
    cout << "\n=== SIMULATE MEMORY ACCESS SEQUENCE ===\n";
    string process_name;
    int num_accesses;

    cout << "Enter process name: ";
    cin >> process_name;
    cout << "Enter number of accesses: ";
    cin >> num_accesses;

    if(cin.fail() || num_accesses <= 0) {
        cout << "Error: Invalid number of accesses!\n";
        clearInputBuffer();
        return;
    }

    vector<int> addresses;
    vector<bool> write_flags;

    cout << "\nEnter access sequence (format: address type):\n";
    cout << "Type: R for Read, W for Write\n";
    cout << "Example: 0 R  (reads from address 0)\n\n";

    for(int i = 0; i < num_accesses; i++) {
        int addr;
        char type;

        cout << "Access #" << (i + 1) << ": ";
        cin >> addr >> type;

        if(cin.fail()) {
            cout << "Invalid input! Skipping...\n";
            clearInputBuffer();
            continue;
        }

        addresses.push_back(addr);
        write_flags.push_back(type == 'W' || type == 'w');
    }

    if(!addresses.empty()) {
        pm.simulateMemoryAccess(process_name, addresses, write_flags);
        cout << "✓ Simulation completed!\n";
    }
    else {
        cout << "No valid accesses to simulate.\n";
    }
}

void pagingTranslateAddress(PagingManager& pm) {
    cout << "\n=== TRANSLATE VIRTUAL TO PHYSICAL ADDRESS ===\n";
    string process_name;
    int virtual_address;

    cout << "Enter process name: ";
    cin >> process_name;
    cout << "Enter virtual address (KB): ";
    cin >> virtual_address;

    if(cin.fail() || virtual_address < 0) {
        cout << "Error: Invalid address!\n";
        clearInputBuffer();
        return;
    }

    int page_size = pm.getPageSize();
    int physical_address = pm.translateAddress(process_name, virtual_address);

    if(physical_address >= 0) {
        int page_num = virtual_address / page_size;
        int offset = virtual_address % page_size;
        int frame_num = physical_address / page_size;

        cout << "\n┌────────────── TRANSLATION RESULT ──────────────┐\n";
        cout << "│ Virtual Address:  " << setw(6) << virtual_address << " KB                    │\n";
        cout << "│ Physical Address: " << setw(6) << physical_address << " KB                    │\n";
        cout << "│ Page Number:      " << setw(6) << page_num << "                        │\n";
        cout << "│ Frame Number:     " << setw(6) << frame_num << "                        │\n";
        cout << "│ Offset:           " << setw(6) << offset << " KB                      │\n";
        cout << "└────────────────────────────────────────────────┘\n";
    }
    else {
        cout << "✗ Translation failed! Page not in memory or invalid address.\n";
    }
}

void pagingChangeAlgorithm(PagingManager& pm) {
    cout << "\n=== CHANGE PAGE REPLACEMENT ALGORITHM ===\n";
    cout << "1. FIFO (First In First Out)\n";
    cout << "2. LRU (Least Recently Used)\n";
    cout << "3. OPTIMAL (Optimal - requires future knowledge)\n";
    cout << "4. CLOCK (Clock/Second Chance)\n";
    cout << "\nSelect algorithm (1-4): ";

    int choice;
    cin >> choice;

    if(cin.fail() || choice < 1 || choice > 4) {
        cout << "Error: Invalid choice!\n";
        clearInputBuffer();
        return;
    }

    PageReplacementAlgorithm algo;
    switch(choice) {
        case 1: algo = FIFO; break;
        case 2: algo = LRU; break;
        case 3: algo = OPTIMAL; break;
        case 4: algo = CLOCK; break;
        default: return;
    }

    pm.setReplacementAlgorithm(algo);
    cout << "✓ Algorithm changed successfully!\n";
}

void pagingExportStats(PagingManager& pm) {
    cout << "\n=== EXPORT STATISTICS ===\n";
    string filename;
    cout << "Enter filename for export (default: paging_stats.txt): ";
    cin.ignore();
    getline(cin, filename);

    if(filename.empty()) {
        filename = "paging_stats.txt";
    }

    if(pm.exportStatistics(filename)) {
        cout << "✓ Statistics exported successfully to '" << filename << "'!\n";
    }
    else {
        cout << "✗ Failed to export statistics.\n";
    }
}

void runPagingSystem(PagingManager& pm) {
    int choice;
    bool running = true;

    while(running) {
        displayPagingStatus(pm);
        displayPagingMenu();
        cout << "\nEnter your choice: ";
        cin >> choice;

        if(cin.fail()) {
            cout << "\nError: Invalid input! Please enter a number.\n";
            clearInputBuffer();
            continue;
        }

        switch(choice) {
            case 0:
                running = false;
                break;
            case 1:
                pagingCreateProcess(pm);
                break;
            case 2:
                pagingRemoveProcess(pm);
                break;
            case 3:
                pm.displayAllPageTables();
                break;
            case 4:
                pagingAccessPage(pm);
                break;
            case 5:
                pagingSimulateAccess(pm);
                break;
            case 6:
                pagingTranslateAddress(pm);
                break;
            case 7: {
                cout << "\n=== DISPLAY PAGE TABLE ===\n";
                string proc_name;
                cout << "Enter process name: ";
                cin >> proc_name;
                pm.displayPageTable(proc_name);
                break;
            }
            case 8:
                pm.displayAllPageTables();
                break;
            case 9:
                pm.displayFrameTable();
                break;
            case 10:
                pm.visualizeMemory();
                break;
            case 11:
                pm.displayStatistics();
                break;
            case 12:
                pagingChangeAlgorithm(pm);
                break;
            case 13:
                pm.resetStatistics();
                cout << "✓ Statistics reset successfully!\n";
                break;
            case 14: {
                int internal = pm.getInternalFragmentation();
                int external = pm.getExternalFragmentation();
                cout << "\n┌─────────────────────────────────────────────────┐\n";
                cout << "│         FRAGMENTATION ANALYSIS                  │\n";
                cout << "├─────────────────────────────────────────────────┤\n";
                cout << "│ Internal Fragmentation: " << setw(4) << internal << " KB              │\n";
                cout << "│ External Fragmentation: " << setw(4) << external << " KB              │\n";
                cout << "└─────────────────────────────────────────────────┘\n";
                break;
            }
            case 15: {
                double util = pm.getMemoryUtilization();
                cout << "\n┌─────────────────────────────────────────────────┐\n";
                cout << "│    MEMORY UTILIZATION: " << fixed << setprecision(1) << setw(6) << util << "%                   │\n";
                cout << "└─────────────────────────────────────────────────┘\n";
                break;
            }
            case 16:
                pagingExportStats(pm);
                break;
            default:
                cout << "\n✗ Invalid choice! Please select 0-16.\n";
                break;
        }

        if(running && choice != 0) {
            cout << "\nPress Enter to continue...";
            clearInputBuffer();
            cin.get();
        }
    }
}

// ==================== MEMORY MANAGEMENT SYSTEM ====================

void displayMemoryMenu() {
    auto menuLine = [](const string& text) {
        cout << "║ " << left << setw(58) << text << "║\n";
        };

    cout << "\n";
    cout << "╔════════════════════════════════════════════════════════════╗\n";
    menuLine("MEMORY MANAGEMENT SYSTEM - MENU");
    cout << "╠════════════════════════════════════════════════════════════╣\n";
    menuLine("PROCESS MANAGEMENT");
    menuLine(" 1. Allocate Memory");
    menuLine(" 2. Deallocate Memory");
    menuLine(" 3. Display Memory State");
    menuLine("");
    menuLine("ALLOCATION STRATEGY");
    menuLine(" 4. Set First-Fit Strategy");
    menuLine(" 5. Set Best-Fit Strategy");
    menuLine(" 6. Set Worst-Fit Strategy");
    menuLine("");
    menuLine("DISPLAY & ANALYSIS");
    menuLine(" 7. Display Memory Layout");
    menuLine(" 8. Display Free List");
    menuLine(" 9. Show Memory Statistics");
    menuLine("10. Analyze Fragmentation");
    menuLine("");
    menuLine("EXPORT & REPORTS");
    menuLine("11. Export Statistics to File");
    menuLine("");
    menuLine(" 0. Return to Main Menu");
    cout << "╚════════════════════════════════════════════════════════════╝\n";
}

void memoryAllocate(MemoryManager& mm) {
    cout << "\n=== ALLOCATE MEMORY ===\n";
    string process_name;
    int size;

    cout << "Enter process name: ";
    cin >> process_name;
    cout << "Enter memory size (KB): ";
    cin >> size;

    if(cin.fail() || size <= 0) {
        cout << "Error: Invalid size!\n";
        clearInputBuffer();
        return;
    }

    if(mm.allocate(process_name, size)) {
        cout << "✓ Memory allocated successfully!\n";
    }
    else {
        cout << "✗ Failed to allocate memory.\n";
    }
}

void memoryDeallocate(MemoryManager& mm) {
    cout << "\n=== DEALLOCATE MEMORY ===\n";
    string process_name;
    cout << "Enter process name: ";
    cin >> process_name;

    if(mm.deallocate(process_name)) {
        cout << "✓ Memory deallocated successfully!\n";
    }
    else {
        cout << "✗ Failed to deallocate memory.\n";
    }
}

void memoryExportStats(MemoryManager& mm) {
    cout << "\n=== EXPORT STATISTICS ===\n";
    string filename;
    cout << "Enter filename for export (default: memory_stats.txt): ";
    cin.ignore();
    getline(cin, filename);

    if(filename.empty()) {
        filename = "memory_stats.txt";
    }

    if(mm.exportStatistics(filename)) {
        cout << "✓ Statistics exported successfully to '" << filename << "'!\n";
    }
    else {
        cout << "✗ Failed to export statistics.\n";
    }
}

void runMemorySystem(MemoryManager& mm) {
    int choice;
    bool running = true;

    while(running) {
        displayMemoryMenu();
        cout << "\nEnter your choice: ";
        cin >> choice;

        if(cin.fail()) {
            cout << "\nError: Invalid input! Please enter a number.\n";
            clearInputBuffer();
            continue;
        }

        switch(choice) {
            case 0:
                running = false;
                break;
            case 1:
                memoryAllocate(mm);
                break;
            case 2:
                memoryDeallocate(mm);
                break;
            case 3:
                mm.displayMemory();
                break;
            case 4:
                mm.setAllocationStrategy(FIRST_FIT);
                cout << "✓ Strategy set to FIRST_FIT\n";
                break;
            case 5:
                mm.setAllocationStrategy(BEST_FIT);
                cout << "✓ Strategy set to BEST_FIT\n";
                break;
            case 6:
                mm.setAllocationStrategy(WORST_FIT);
                cout << "✓ Strategy set to WORST_FIT\n";
                break;
            case 7:
                mm.displayMemory();
                break;
            case 8:
                mm.displayFreeList();
                break;
            case 9: {
                cout << "\n==================== MEMORY STATISTICS ====================\n";
                cout << "Total Memory: " << mm.getMemoryBlocks()[0].start_address +
                    mm.getMemoryBlocks().back().size << " KB\n";
                cout << "Free Memory: " << mm.getTotalFreeMemory() << " KB\n";
                cout << "Largest Free Block: " << mm.getLargestFreeBlock() << " KB\n";
                cout << "External Fragmentation: " << mm.getExternalFragmentation() << " KB\n";
                cout << "=========================================================\n";
                break;
            }
            case 10: {
                int total_free = mm.getTotalFreeMemory();
                int ext_frag = mm.getExternalFragmentation();
                cout << "\n┌─────────────────────────────────────────────────┐\n";
                cout << "│         FRAGMENTATION ANALYSIS                  │\n";
                cout << "├─────────────────────────────────────────────────┤\n";
                cout << "│ Total Free Memory: " << setw(4) << total_free << " KB              │\n";
                cout << "│ External Fragmentation: " << setw(4) << ext_frag << " KB          │\n";
                cout << "│ Largest Free Block: " << setw(4) << mm.getLargestFreeBlock() << " KB         │\n";
                cout << "└─────────────────────────────────────────────────┘\n";
                break;
            }
            case 11:
                memoryExportStats(mm);
                break;
            default:
                cout << "\n✗ Invalid choice! Please select 0-11.\n";
                break;
        }

        if(running && choice != 0) {
            cout << "\nPress Enter to continue...";
            clearInputBuffer();
            cin.get();
        }
    }
}

// ==================== COMPACTION SYSTEM ====================

void displayCompactionMenu() {
    auto menuLine = [](const string& text) {
        cout << "║ " << left << setw(58) << text << "║\n";
        };

    cout << "\n";
    cout << "╔════════════════════════════════════════════════════════════╗\n";
    menuLine("COMPACTION SYSTEM - MENU");
    cout << "╠════════════════════════════════════════════════════════════╣\n";
    menuLine("PROCESS MANAGEMENT");
    menuLine(" 1. Add Process to Tracking");
    menuLine(" 2. Remove Process from Tracking");
    menuLine(" 3. Display Process Table");
    menuLine("");
    menuLine("COMPACTION");
    menuLine(" 4. Perform Memory Compaction");
    menuLine("");
    menuLine("DISPLAY & ANALYSIS");
    menuLine(" 5. Display Fragmentation Statistics");
    menuLine(" 6. Visualize Memory Segments");
    menuLine(" 7. Display Memory State");
    menuLine("");
    menuLine("SIMULATIONS");
    menuLine(" 8. Simulate Internal Fragmentation");
    menuLine(" 9. Simulate External Fragmentation");
    menuLine("");
    menuLine("EXPORT & REPORTS");
    menuLine("10. Export Statistics to File");
    menuLine("");
    menuLine(" 0. Return to Main Menu");
    cout << "╚════════════════════════════════════════════════════════════╝\n";
}

void compactionAddProcess(CompactionManager& cm, MemoryManager& mm) {
    cout << "\n=== ADD PROCESS TO TRACKING ===\n";
    string process_name;
    int size;

    cout << "Enter process name: ";
    cin >> process_name;
    cout << "Enter process size (KB): ";
    cin >> size;

    if(cin.fail() || size <= 0) {
        cout << "Error: Invalid size!\n";
        clearInputBuffer();
        return;
    }

    if(mm.allocate(process_name, size)) {
        cm.addProcess(process_name, size, mm.getMemoryBlocks()[0].start_address);
        cout << "✓ Process added successfully!\n";
    }
    else {
        cout << "✗ Failed to add process.\n";
    }
}

void compactionRemoveProcess(CompactionManager& cm, MemoryManager& mm) {
    cout << "\n=== REMOVE PROCESS FROM TRACKING ===\n";
    string process_name;
    cout << "Enter process name: ";
    cin >> process_name;

    if(mm.deallocate(process_name)) {
        cm.removeProcess(process_name);
        cout << "✓ Process removed successfully!\n";
    }
    else {
        cout << "✗ Failed to remove process.\n";
    }
}

void compactionExportStats(CompactionManager& cm) {
    cout << "\n=== EXPORT STATISTICS ===\n";
    string filename;
    cout << "Enter filename for export (default: compaction_stats.txt): ";
    cin.ignore();
    getline(cin, filename);

    if(filename.empty()) {
        filename = "compaction_stats.txt";
    }

    if(cm.exportStatistics(filename)) {
        cout << "✓ Statistics exported successfully to '" << filename << "'!\n";
    }
    else {
        cout << "✗ Failed to export statistics.\n";
    }
}

void runCompactionSystem(CompactionManager& cm, MemoryManager& mm) {
    int choice;
    bool running = true;

    while(running) {
        displayCompactionMenu();
        cout << "\nEnter your choice: ";
        cin >> choice;

        if(cin.fail()) {
            cout << "\nError: Invalid input! Please enter a number.\n";
            clearInputBuffer();
            continue;
        }

        switch(choice) {
            case 0:
                running = false;
                break;
            case 1:
                compactionAddProcess(cm, mm);
                break;
            case 2:
                compactionRemoveProcess(cm, mm);
                break;
            case 3:
                cm.displayProcessTable();
                break;
            case 4:
                cm.performCompaction();
                break;
            case 5:
                cm.displayFragmentationStats();
                break;
            case 6:
                cm.visualizeMemorySegments();
                break;
            case 7:
                mm.displayMemory();
                break;
            case 8:
                cm.simulateInternalFragmentation();
                break;
            case 9:
                cm.simulateExternalFragmentation();
                break;
            case 10:
                compactionExportStats(cm);
                break;
            default:
                cout << "\n✗ Invalid choice! Please select 0-10.\n";
                break;
        }

        if(running && choice != 0) {
            cout << "\nPress Enter to continue...";
            clearInputBuffer();
            cin.get();
        }
    }
}

// ==================== MAIN PROGRAM ====================

int main() {
    cout << "\n";
    cout << "╔════════════════════════════════════════════════════════════╗\n";
    cout << "║   WELCOME TO UNIFIED MEMORY MANAGEMENT SYSTEM - TUI        ║\n";
    cout << "╚════════════════════════════════════════════════════════════╝\n";

    // Initialize paging system
    int memory_size_paging = 64;
    int page_size = 4;

    cout << "\n--- Initializing Paging System ---\n";
    cout << "Enter total physical memory size (KB) [default 64]: ";
    int input_mem;
    cin >> input_mem;
    if(!cin.fail() && input_mem > 0) {
        memory_size_paging = input_mem;
    }
    else {
        clearInputBuffer();
    }

    cout << "Enter page size (KB) [default 4]: ";
    int input_page;
    cin >> input_page;
    if(!cin.fail() && input_page > 0) {
        page_size = input_page;
    }
    else {
        clearInputBuffer();
    }

    if(memory_size_paging % page_size != 0) {
        int adjusted = (memory_size_paging / page_size) * page_size;
        if(adjusted <= 0) adjusted = page_size;
        cout << "Adjusting memory size to " << adjusted << " KB for alignment.\n";
        memory_size_paging = adjusted;
    }

    PagingManager pm(memory_size_paging, page_size);

    // Initialize memory management system
    int memory_size_mm = 128;

    cout << "\n--- Initializing Memory Management System ---\n";
    cout << "Enter total memory size (KB) [default 128]: ";
    cin >> input_mem;
    if(!cin.fail() && input_mem > 0) {
        memory_size_mm = input_mem;
    }
    else {
        clearInputBuffer();
    }

    MemoryManager mm(memory_size_mm);

    // Initialize compaction system
    CompactionManager cm(&mm);

    cout << "\nAll systems initialized successfully!\n";
    cout << "Type '4' in main menu for help or '0' to exit.\n";

    // Main loop
    int choice;
    bool running = true;

    while(running) {
        displayMainMenu();
        cout << "\nEnter your choice: ";
        cin >> choice;

        if(cin.fail()) {
            cout << "\nError: Invalid input! Please enter a number.\n";
            clearInputBuffer();
            continue;
        }

        switch(choice) {
            case 0:
                cout << "\n╔════════════════════════════════════════════════╗\n";
                cout << "║     Thank you for using the Memory System!     ║\n";
                cout << "╚════════════════════════════════════════════════╝\n\n";
                running = false;
                break;

            case 1:
                runPagingSystem(pm);
                break;

            case 2:
                runMemorySystem(mm);
                break;

            case 3:
                runCompactionSystem(cm, mm);
                break;

            case 4:
                displaySystemInfo();
                break;

            default:
                cout << "\n✗ Invalid choice! Please select 0-4.\n";
                break;
        }

        if(running && choice != 0 && choice >= 1 && choice <= 4) {
            cout << "\nPress Enter to continue...";
            clearInputBuffer();
            cin.get();
        }
    }

    return 0;
}
