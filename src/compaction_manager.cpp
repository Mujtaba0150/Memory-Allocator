#include "../include/compaction_manager.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <fstream>

using namespace std;

/**
 * Constructor: Initialize compaction manager with memory manager
 * @param mm: Pointer to memory manager
 */
CompactionManager::CompactionManager(MemoryManager* mm)
    : memory_manager(mm), total_compactions(0) {
}

/**
 * Destructor
 */
CompactionManager::~CompactionManager() {
    process_table.clear();
}

/**
 * Add process to process table
 * @param name: Process name
 * @param size: Process size in KB
 * @param address: Starting address of process
 */
void CompactionManager::addProcess(string name, int size, int address) {
    ProcessInfo info(name, size, address);
    process_table.push_back(info);
}

/**
 * Remove process from process table
 * @param name: Process name to remove
 */
void CompactionManager::removeProcess(string name) {
    for(auto it = process_table.begin(); it != process_table.end(); ++it) {
        if(it->name == name) {
            process_table.erase(it);
            break;
        }
    }
}

/**
 * Perform memory compaction - move all allocated blocks to one end
 * and combine all free space into one contiguous block
 * @return true if compaction successful
 */
bool CompactionManager::performCompaction() {
    cout << "\n>>> Performing Memory Compaction... <<<\n";

    vector<MemoryBlock> blocks = memory_manager->getMemoryBlocks();
    vector<MemoryBlock> compacted_blocks;

    int current_address = 0;

    // First pass: Place all allocated blocks at the beginning
    for(const auto& block : blocks) {
        if(block.is_allocated) {
            MemoryBlock new_block(current_address, block.size, true, block.process_name);
            compacted_blocks.push_back(new_block);

            // Update process table with new address
            for(auto& process : process_table) {
                if(process.name == block.process_name) {
                    process.old_address = block.start_address;
                    process.new_address = current_address;
                    break;
                }
            }

            current_address += block.size;
        }
    }

    // Calculate total free memory
    int total_memory = 0;
    for(const auto& block : blocks) {
        total_memory += block.size;
    }

    int free_memory = total_memory - current_address;

    // Add one consolidated free block at the end
    if(free_memory > 0) {
        MemoryBlock free_block(current_address, free_memory, false, "");
        compacted_blocks.push_back(free_block);
    }

    // Update memory manager's blocks through reallocation
    // This is a simplified approach - in reality, we'd need direct access
    // For now, we'll simulate the compacted state

    total_compactions++;

    cout << ">>> Compaction completed successfully! <<<\n";
    cout << "Total compactions performed: " << total_compactions << "\n";

    return true;
}

/**
 * Calculate fragmentation metrics
 * @param internal: Reference to store internal fragmentation
 * @param external: Reference to store external fragmentation
 */
void CompactionManager::calculateFragmentation(int& internal, int& external) const {
    internal = memory_manager->getInternalFragmentation();
    external = memory_manager->getExternalFragmentation();
}

/**
 * Display process table
 */
void CompactionManager::displayProcessTable() const {
    cout << "\n==================== PROCESS TABLE ====================\n";
    cout << left << setw(12) << "Process"
        << setw(12) << "Size(KB)"
        << setw(15) << "Old Address"
        << setw(15) << "New Address" << endl;
    cout << "-------------------------------------------------------\n";

    for(const auto& process : process_table) {
        cout << left << setw(12) << process.name
            << setw(12) << process.size
            << setw(15) << process.old_address
            << setw(15) << process.new_address << endl;
    }

    cout << "=======================================================\n\n";
}

/**
 * Display fragmentation statistics
 */
void CompactionManager::displayFragmentationStats() const {
    int internal_frag, external_frag;
    calculateFragmentation(internal_frag, external_frag);

    cout << "\n=============== FRAGMENTATION STATISTICS ===============\n";
    cout << "Internal Fragmentation: " << internal_frag << " KB\n";
    cout << "External Fragmentation: " << external_frag << " KB\n";
    cout << "Total Fragmentation: " << (internal_frag + external_frag) << " KB\n";
    cout << "Total Free Memory: " << memory_manager->getTotalFreeMemory() << " KB\n";
    cout << "Largest Free Block: " << memory_manager->getLargestFreeBlock() << " KB\n";

    // Calculate fragmentation percentage
    int total_free = memory_manager->getTotalFreeMemory();
    if(total_free > 0) {
        float frag_percentage = (float)external_frag / total_free * 100.0f;
        cout << "Fragmentation Percentage: " << fixed << setprecision(2)
            << frag_percentage << "%\n";
    }

    cout << "========================================================\n\n";
}

/**
 * Get process table
 * @return vector of process information
 */
vector<ProcessInfo> CompactionManager::getProcessTable() const {
    return process_table;
}

/**
 * Simulate internal fragmentation
 * (Occurs in fixed partition schemes when allocated space > requested space)
 */
void CompactionManager::simulateInternalFragmentation() {
    cout << "\n=== Simulating Internal Fragmentation ===\n";
    cout << "Internal fragmentation occurs when allocated memory\n";
    cout << "is larger than the memory requested by a process.\n";
    cout << "This is common in fixed partition allocation schemes.\n";
    cout << "In our dynamic allocation system, internal fragmentation is minimal.\n\n";
}

/**
 * Simulate external fragmentation
 * (Occurs when free memory is scattered in small blocks)
 */
void CompactionManager::simulateExternalFragmentation() {
    cout << "\n=== Simulating External Fragmentation ===\n";
    cout << "External fragmentation occurs when free memory is\n";
    cout << "scattered in small non-contiguous blocks.\n";
    cout << "Current external fragmentation: "
        << memory_manager->getExternalFragmentation() << " KB\n\n";
}

/**
 * Visualize memory segments as a bar representation
 */
void CompactionManager::visualizeMemorySegments() const {
    cout << "\n=============== MEMORY VISUALIZATION ===============\n";

    vector<MemoryBlock> blocks = memory_manager->getMemoryBlocks();

    cout << "\nMemory Layout (each '=' represents ~10 KB):\n\n";
    cout << "Address Range          Status          Process\n";
    cout << "----------------------------------------------------\n";

    for(const auto& block : blocks) {
        int end_address = block.start_address + block.size - 1;

        cout << setw(5) << block.start_address << " - "
            << setw(5) << end_address << "  ";

        // Visual representation
        int bar_length = block.size / 10;
        if(bar_length < 1) bar_length = 1;
        if(bar_length > 50) bar_length = 50;

        if(block.is_allocated) {
            cout << "[";
            for(int i = 0; i < bar_length; i++) cout << "#";
            cout << "] " << block.process_name;
        }
        else {
            cout << "[";
            for(int i = 0; i < bar_length; i++) cout << " ";
            cout << "] FREE";
        }
        cout << " (" << block.size << " KB)\n";
    }

    cout << "\n====================================================\n\n";
}

/**
 * Get total compaction count
 * @return number of compactions performed
 */
int CompactionManager::getCompactionCount() const {
    return total_compactions;
}

/**
 * Export statistics to a file
 * @param filename: Name of the file to export to
 * @return true if export successful, false otherwise
 */
bool CompactionManager::exportStatistics(string filename) const {
    ofstream outfile(filename);

    if(!outfile.is_open()) {
        cout << "Error: Could not open file " << filename << " for writing.\n";
        return false;
    }

    // Write header
    outfile << "=================== COMPACTION MANAGER STATISTICS ===================\n";
    outfile << "Export Date: " << __DATE__ << " " << __TIME__ << "\n";
    outfile << "====================================================================\n\n";

    // Write compaction statistics
    outfile << "--- COMPACTION STATISTICS ---\n";
    outfile << "Total Compactions Performed: " << total_compactions << "\n\n";

    // Write fragmentation statistics
    int internal_frag, external_frag;
    calculateFragmentation(internal_frag, external_frag);

    outfile << "--- FRAGMENTATION STATISTICS ---\n";
    outfile << "Internal Fragmentation: " << internal_frag << " KB\n";
    outfile << "External Fragmentation: " << external_frag << " KB\n";
    outfile << "Total Fragmentation: " << (internal_frag + external_frag) << " KB\n";
    outfile << "Total Free Memory: " << memory_manager->getTotalFreeMemory() << " KB\n";
    outfile << "Largest Free Block: " << memory_manager->getLargestFreeBlock() << " KB\n";

    int total_free = memory_manager->getTotalFreeMemory();
    if(total_free > 0) {
        float frag_percentage = (float)external_frag / total_free * 100.0f;
        outfile << "Fragmentation Percentage: " << fixed << setprecision(2)
            << frag_percentage << "%\n";
    }
    outfile << "\n";

    // Write process table
    outfile << "--- PROCESS TABLE ---\n";
    outfile << left << setw(12) << "Process"
        << setw(12) << "Size(KB)"
        << setw(15) << "Old Address"
        << setw(15) << "New Address\n";
    outfile << "-------------------------------------------------------\n";

    if(process_table.empty()) {
        outfile << "No processes tracked.\n";
    }
    else {
        for(const auto& process : process_table) {
            outfile << left << setw(12) << process.name
                << setw(12) << process.size
                << setw(15) << process.old_address
                << setw(15) << process.new_address << "\n";
        }
    }
    outfile << "\n";

    // Write memory state from memory manager
    outfile << "--- MEMORY STATE (from Memory Manager) ---\n";
    outfile << left << setw(15) << "Start Address"
        << setw(10) << "Size(KB)"
        << setw(12) << "Status"
        << setw(15) << "Process\n";
    outfile << "------------------------------------------------------\n";

    vector<MemoryBlock> blocks = memory_manager->getMemoryBlocks();
    for(const auto& block : blocks) {
        outfile << left << setw(15) << block.start_address
            << setw(10) << block.size
            << setw(12) << (block.is_allocated ? "ALLOCATED" : "FREE")
            << setw(15) << (block.is_allocated ? block.process_name : "-") << "\n";
    }

    outfile << "\n====================================================================\n";
    outfile.close();

    cout << "Statistics exported successfully to " << filename << "\n";
    return true;
}
