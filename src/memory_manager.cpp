#include "../include/memory_manager.h"
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <fstream>

using namespace std;

/**
 * Constructor: Initialize memory manager with given total memory size
 * @param memory_size: Total memory size in KB
 */
MemoryManager::MemoryManager(int memory_size)
    : total_memory(memory_size), strategy(FIRST_FIT) {
    // Initially, entire memory is one free block
    memory_blocks.push_back(MemoryBlock(0, memory_size, false, ""));
}

/**
 * Destructor
 */
MemoryManager::~MemoryManager() {
    memory_blocks.clear();
}

/**
 * Set the allocation strategy
 * @param strat: The allocation strategy to use (FIRST_FIT, BEST_FIT, WORST_FIT)
 */
void MemoryManager::setAllocationStrategy(AllocationStrategy strat) {
    strategy = strat;
}

/**
 * Merge adjacent free blocks to reduce fragmentation
 */
void MemoryManager::mergeFreeBlocks() {
    if(memory_blocks.size() <= 1) return;

    vector<MemoryBlock> merged;
    merged.push_back(memory_blocks[0]);

    for(size_t i = 1; i < memory_blocks.size(); i++) {
        MemoryBlock& last = merged.back();
        MemoryBlock& current = memory_blocks[i];

        // If both adjacent blocks are free, merge them
        if(!last.is_allocated && !current.is_allocated) {
            last.size += current.size;
        }
        else {
            merged.push_back(current);
        }
    }

    memory_blocks = merged;
}

/**
 * Allocate memory using the current allocation strategy
 * @param process_name: Name of the process requesting memory
 * @param size: Size of memory requested in KB
 * @return true if allocation successful, false otherwise
 */
bool MemoryManager::allocate(string process_name, int size) {
    switch(strategy) {
        case FIRST_FIT:
            return allocateFirstFit(process_name, size);
        case BEST_FIT:
            return allocateBestFit(process_name, size);
        case WORST_FIT:
            return allocateWorstFit(process_name, size);
        default:
            return false;
    }
}

/**
 * First-fit allocation: Allocate the first free block that is large enough
 * @param process_name: Name of the process requesting memory
 * @param size: Size of memory requested in KB
 * @return true if allocation successful, false otherwise
 */
bool MemoryManager::allocateFirstFit(string process_name, int size) {
    for(size_t i = 0; i < memory_blocks.size(); i++) {
        if(!memory_blocks[i].is_allocated && memory_blocks[i].size >= size) {
            // Found a suitable block
            int remaining_size = memory_blocks[i].size - size;

            // Allocate the required portion
            memory_blocks[i].size = size;
            memory_blocks[i].is_allocated = true;
            memory_blocks[i].process_name = process_name;

            // If there's remaining space, create a new free block
            if(remaining_size > 0) {
                MemoryBlock new_block(memory_blocks[i].start_address + size,
                    remaining_size, false, "");
                memory_blocks.insert(memory_blocks.begin() + i + 1, new_block);
            }

            return true;
        }
    }
    return false; // No suitable block found
}

/**
 * Best-fit allocation: Allocate the smallest free block that is large enough
 * @param process_name: Name of the process requesting memory
 * @param size: Size of memory requested in KB
 * @return true if allocation successful, false otherwise
 */
bool MemoryManager::allocateBestFit(string process_name, int size) {
    int best_idx = -1;
    int min_leftover = total_memory + 1;

    // Find the best-fit block (smallest block that fits)
    for(size_t i = 0; i < memory_blocks.size(); i++) {
        if(!memory_blocks[i].is_allocated && memory_blocks[i].size >= size) {
            int leftover = memory_blocks[i].size - size;
            if(leftover < min_leftover) {
                min_leftover = leftover;
                best_idx = i;
            }
        }
    }

    if(best_idx == -1) return false; // No suitable block found

    // Allocate the best-fit block
    int remaining_size = memory_blocks[best_idx].size - size;

    memory_blocks[best_idx].size = size;
    memory_blocks[best_idx].is_allocated = true;
    memory_blocks[best_idx].process_name = process_name;

    // If there's remaining space, create a new free block
    if(remaining_size > 0) {
        MemoryBlock new_block(memory_blocks[best_idx].start_address + size,
            remaining_size, false, "");
        memory_blocks.insert(memory_blocks.begin() + best_idx + 1, new_block);
    }

    return true;
}

/**
 * Worst-fit allocation: Allocate the largest free block
 * @param process_name: Name of the process requesting memory
 * @param size: Size of memory requested in KB
 * @return true if allocation successful, false otherwise
 */
bool MemoryManager::allocateWorstFit(string process_name, int size) {
    int worst_idx = -1;
    int max_size = -1;

    // Find the worst-fit block (largest free block)
    for(size_t i = 0; i < memory_blocks.size(); i++) {
        if(!memory_blocks[i].is_allocated && memory_blocks[i].size >= size) {
            if(memory_blocks[i].size > max_size) {
                max_size = memory_blocks[i].size;
                worst_idx = i;
            }
        }
    }

    if(worst_idx == -1) return false; // No suitable block found

    // Allocate the worst-fit block
    int remaining_size = memory_blocks[worst_idx].size - size;

    memory_blocks[worst_idx].size = size;
    memory_blocks[worst_idx].is_allocated = true;
    memory_blocks[worst_idx].process_name = process_name;

    // If there's remaining space, create a new free block
    if(remaining_size > 0) {
        MemoryBlock new_block(memory_blocks[worst_idx].start_address + size,
            remaining_size, false, "");
        memory_blocks.insert(memory_blocks.begin() + worst_idx + 1, new_block);
    }

    return true;
}

/**
 * Deallocate memory occupied by a process
 * @param process_name: Name of the process to deallocate
 * @return true if deallocation successful, false if process not found
 */
bool MemoryManager::deallocate(string process_name) {
    for(size_t i = 0; i < memory_blocks.size(); i++) {
        if(memory_blocks[i].is_allocated &&
            memory_blocks[i].process_name == process_name) {
            // Free the block
            memory_blocks[i].is_allocated = false;
            memory_blocks[i].process_name = "";

            // Merge adjacent free blocks
            mergeFreeBlocks();

            return true;
        }
    }
    return false; // Process not found
}

/**
 * Get all memory blocks
 * @return vector of all memory blocks
 */
vector<MemoryBlock> MemoryManager::getMemoryBlocks() const {
    return memory_blocks;
}

/**
 * Calculate external fragmentation (total free memory in small scattered blocks)
 * @return external fragmentation in KB
 */
int MemoryManager::getExternalFragmentation() const {
    int largest_free = getLargestFreeBlock();
    int total_free = getTotalFreeMemory();
    return total_free - largest_free;
}

/**
 * Calculate internal fragmentation
 * For contiguous allocation, this is typically 0
 * @return internal fragmentation in KB
 */
int MemoryManager::getInternalFragmentation() const {
    // In contiguous allocation, internal fragmentation is typically 0
    // This would be relevant in fixed partition schemes
    return 0;
}

/**
 * Get total free memory
 * @return total free memory in KB
 */
int MemoryManager::getTotalFreeMemory() const {
    int total = 0;
    for(const auto& block : memory_blocks) {
        if(!block.is_allocated) {
            total += block.size;
        }
    }
    return total;
}

/**
 * Get size of the largest free block
 * @return size of largest free block in KB
 */
int MemoryManager::getLargestFreeBlock() const {
    int max_size = 0;
    for(const auto& block : memory_blocks) {
        if(!block.is_allocated && block.size > max_size) {
            max_size = block.size;
        }
    }
    return max_size;
}

/**
 * Display current memory state
 */
void MemoryManager::displayMemory() const {
    cout << "\n==================== MEMORY STATE ====================\n";
    cout << left << setw(15) << "Start Address"
        << setw(10) << "Size(KB)"
        << setw(12) << "Status"
        << setw(15) << "Process" << endl;
    cout << "------------------------------------------------------\n";

    for(const auto& block : memory_blocks) {
        cout << left << setw(15) << block.start_address
            << setw(10) << block.size
            << setw(12) << (block.is_allocated ? "ALLOCATED" : "FREE")
            << setw(15) << (block.is_allocated ? block.process_name : "-") << endl;
    }

    cout << "======================================================\n";
    cout << "Total Memory: " << total_memory << " KB\n";
    cout << "Free Memory: " << getTotalFreeMemory() << " KB\n";
    cout << "Allocated Memory: " << (total_memory - getTotalFreeMemory()) << " KB\n";
    cout << "Largest Free Block: " << getLargestFreeBlock() << " KB\n";
    cout << "External Fragmentation: " << getExternalFragmentation() << " KB\n";
    cout << "======================================================\n\n";
}

/**
 * Display free list
 */
void MemoryManager::displayFreeList() const {
    cout << "\n==================== FREE LIST ====================\n";
    cout << left << setw(15) << "Start Address"
        << setw(10) << "Size(KB)" << endl;
    cout << "---------------------------------------------------\n";

    bool has_free = false;
    for(const auto& block : memory_blocks) {
        if(!block.is_allocated) {
            cout << left << setw(15) << block.start_address
                << setw(10) << block.size << endl;
            has_free = true;
        }
    }

    if(!has_free) {
        cout << "No free blocks available.\n";
    }

    cout << "===================================================\n\n";
}

/**
 * Export statistics to a file
 * @param filename: Name of the file to export to
 * @return true if export successful, false otherwise
 */
bool MemoryManager::exportStatistics(string filename) const {
    ofstream outfile(filename);

    if(!outfile.is_open()) {
        cout << "Error: Could not open file " << filename << " for writing.\n";
        return false;
    }

    // Get allocation strategy name
    string strategy_name;
    switch(strategy) {
        case FIRST_FIT: strategy_name = "FIRST_FIT"; break;
        case BEST_FIT: strategy_name = "BEST_FIT"; break;
        case WORST_FIT: strategy_name = "WORST_FIT"; break;
        default: strategy_name = "UNKNOWN"; break;
    }

    // Write header
    outfile << "=================== MEMORY MANAGER STATISTICS ===================\n";
    outfile << "Export Date: " << __DATE__ << " " << __TIME__ << "\n";
    outfile << "==================================================================\n\n";

    // Write memory configuration
    outfile << "--- MEMORY CONFIGURATION ---\n";
    outfile << "Total Memory: " << total_memory << " KB\n";
    outfile << "Free Memory: " << getTotalFreeMemory() << " KB\n";
    outfile << "Allocated Memory: " << (total_memory - getTotalFreeMemory()) << " KB\n";
    outfile << "Largest Free Block: " << getLargestFreeBlock() << " KB\n\n";

    // Write allocation strategy
    outfile << "--- ALLOCATION STRATEGY ---\n";
    outfile << "Strategy: " << strategy_name << "\n\n";

    // Write fragmentation statistics
    outfile << "--- FRAGMENTATION STATISTICS ---\n";
    outfile << "Internal Fragmentation: " << getInternalFragmentation() << " KB\n";
    outfile << "External Fragmentation: " << getExternalFragmentation() << " KB\n";
    outfile << "Total Fragmentation: " << (getInternalFragmentation() + getExternalFragmentation()) << " KB\n";

    int total_free = getTotalFreeMemory();
    if(total_free > 0) {
        float frag_percentage = (float)getExternalFragmentation() / total_free * 100.0f;
        outfile << "Fragmentation Percentage: " << fixed << setprecision(2) << frag_percentage << "%\n";
    }
    outfile << "\n";

    // Write memory blocks
    outfile << "--- MEMORY STATE ---\n";
    outfile << left << setw(15) << "Start Address"
        << setw(10) << "Size(KB)"
        << setw(12) << "Status"
        << setw(15) << "Process\n";
    outfile << "------------------------------------------------------\n";

    for(const auto& block : memory_blocks) {
        outfile << left << setw(15) << block.start_address
            << setw(10) << block.size
            << setw(12) << (block.is_allocated ? "ALLOCATED" : "FREE")
            << setw(15) << (block.is_allocated ? block.process_name : "-") << "\n";
    }

    // Write free list
    outfile << "\n--- FREE LIST ---\n";
    outfile << left << setw(15) << "Start Address"
        << setw(10) << "Size(KB)\n";
    outfile << "---------------------------------------------------\n";

    bool has_free = false;
    for(const auto& block : memory_blocks) {
        if(!block.is_allocated) {
            outfile << left << setw(15) << block.start_address
                << setw(10) << block.size << "\n";
            has_free = true;
        }
    }

    if(!has_free) {
        outfile << "No free blocks available.\n";
    }

    outfile << "\n==================================================================\n";
    outfile.close();

    cout << "Statistics exported successfully to " << filename << "\n";
    return true;
}
