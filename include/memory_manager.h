#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <fstream>

using namespace std;

// Represents a memory block (allocated or free)
struct MemoryBlock {
    int start_address;      // Starting address of the block
    int size;              // Size of the block in KB
    bool is_allocated;     // True if allocated, false if free
    string process_name;   // Name of the process using this block (empty if free)

    MemoryBlock(int start, int sz, bool allocated = false, string name = "")
        : start_address(start), size(sz), is_allocated(allocated), process_name(name) {
    }
};

// Allocation strategies
enum AllocationStrategy {
    FIRST_FIT,
    BEST_FIT,
    WORST_FIT
};

// Memory Manager class
class MemoryManager {
private:
    int total_memory;                    // Total memory size in KB
    vector<MemoryBlock> memory_blocks;   // List of all memory blocks
    AllocationStrategy strategy;          // Current allocation strategy

    // Helper function to merge adjacent free blocks
    void mergeFreeBlocks();

public:
    // Constructor
    MemoryManager(int memory_size);

    // Destructor
    ~MemoryManager();

    // Set allocation strategy
    void setAllocationStrategy(AllocationStrategy strat);

    // Allocate memory for a process using current strategy
    bool allocate(string process_name, int size);

    // Free memory occupied by a process
    bool deallocate(string process_name);

    // First-fit allocation
    bool allocateFirstFit(string process_name, int size);

    // Best-fit allocation
    bool allocateBestFit(string process_name, int size);

    // Worst-fit allocation
    bool allocateWorstFit(string process_name, int size);

    // Get all memory blocks
    vector<MemoryBlock> getMemoryBlocks() const;

    // Calculate external fragmentation
    int getExternalFragmentation() const;

    // Calculate internal fragmentation (returns 0 for contiguous allocation)
    int getInternalFragmentation() const;

    // Get total free memory
    int getTotalFreeMemory() const;

    // Get largest free block
    int getLargestFreeBlock() const;

    // Display memory state
    void displayMemory() const;

    // Display free list
    void displayFreeList() const;

    // Export statistics to file
    bool exportStatistics(string filename) const;
};

// ===================== IMPLEMENTATION ===================== //

inline MemoryManager::MemoryManager(int memory_size)
    : total_memory(memory_size), strategy(FIRST_FIT) {
    memory_blocks.push_back(MemoryBlock(0, memory_size, false, ""));
}

inline MemoryManager::~MemoryManager() {
    memory_blocks.clear();
}

inline void MemoryManager::setAllocationStrategy(AllocationStrategy strat) {
    strategy = strat;
}

inline void MemoryManager::mergeFreeBlocks() {
    if(memory_blocks.size() <= 1) return;

    vector<MemoryBlock> merged;
    merged.push_back(memory_blocks[0]);

    for(size_t i = 1; i < memory_blocks.size(); i++) {
        MemoryBlock& last = merged.back();
        MemoryBlock& current = memory_blocks[i];

        if(!last.is_allocated && !current.is_allocated) {
            last.size += current.size;
        }
        else {
            merged.push_back(current);
        }
    }

    memory_blocks = merged;
}

inline bool MemoryManager::allocate(string process_name, int size) {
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

inline bool MemoryManager::allocateFirstFit(string process_name, int size) {
    for(size_t i = 0; i < memory_blocks.size(); i++) {
        if(!memory_blocks[i].is_allocated && memory_blocks[i].size >= size) {
            int remaining_size = memory_blocks[i].size - size;

            memory_blocks[i].size = size;
            memory_blocks[i].is_allocated = true;
            memory_blocks[i].process_name = process_name;

            if(remaining_size > 0) {
                MemoryBlock new_block(memory_blocks[i].start_address + size,
                    remaining_size, false, "");
                memory_blocks.insert(memory_blocks.begin() + i + 1, new_block);
            }

            return true;
        }
    }
    return false;
}

inline bool MemoryManager::allocateBestFit(string process_name, int size) {
    int best_idx = -1;
    int min_leftover = total_memory + 1;

    for(size_t i = 0; i < memory_blocks.size(); i++) {
        if(!memory_blocks[i].is_allocated && memory_blocks[i].size >= size) {
            int leftover = memory_blocks[i].size - size;
            if(leftover < min_leftover) {
                min_leftover = leftover;
                best_idx = i;
            }
        }
    }

    if(best_idx == -1) return false;

    int remaining_size = memory_blocks[best_idx].size - size;

    memory_blocks[best_idx].size = size;
    memory_blocks[best_idx].is_allocated = true;
    memory_blocks[best_idx].process_name = process_name;

    if(remaining_size > 0) {
        MemoryBlock new_block(memory_blocks[best_idx].start_address + size,
            remaining_size, false, "");
        memory_blocks.insert(memory_blocks.begin() + best_idx + 1, new_block);
    }

    return true;
}

inline bool MemoryManager::allocateWorstFit(string process_name, int size) {
    int worst_idx = -1;
    int max_size = -1;

    for(size_t i = 0; i < memory_blocks.size(); i++) {
        if(!memory_blocks[i].is_allocated && memory_blocks[i].size >= size) {
            if(memory_blocks[i].size > max_size) {
                max_size = memory_blocks[i].size;
                worst_idx = i;
            }
        }
    }

    if(worst_idx == -1) return false;

    int remaining_size = memory_blocks[worst_idx].size - size;

    memory_blocks[worst_idx].size = size;
    memory_blocks[worst_idx].is_allocated = true;
    memory_blocks[worst_idx].process_name = process_name;

    if(remaining_size > 0) {
        MemoryBlock new_block(memory_blocks[worst_idx].start_address + size,
            remaining_size, false, "");
        memory_blocks.insert(memory_blocks.begin() + worst_idx + 1, new_block);
    }

    return true;
}

inline bool MemoryManager::deallocate(string process_name) {
    for(size_t i = 0; i < memory_blocks.size(); i++) {
        if(memory_blocks[i].is_allocated &&
            memory_blocks[i].process_name == process_name) {
            memory_blocks[i].is_allocated = false;
            memory_blocks[i].process_name = "";

            mergeFreeBlocks();

            return true;
        }
    }
    return false;
}

inline vector<MemoryBlock> MemoryManager::getMemoryBlocks() const {
    return memory_blocks;
}

inline int MemoryManager::getExternalFragmentation() const {
    int largest_free = getLargestFreeBlock();
    int total_free = getTotalFreeMemory();
    return total_free - largest_free;
}

inline int MemoryManager::getInternalFragmentation() const {
    return 0;
}

inline int MemoryManager::getTotalFreeMemory() const {
    int total = 0;
    for(const auto& block : memory_blocks) {
        if(!block.is_allocated) {
            total += block.size;
        }
    }
    return total;
}

inline int MemoryManager::getLargestFreeBlock() const {
    int max_size = 0;
    for(const auto& block : memory_blocks) {
        if(!block.is_allocated && block.size > max_size) {
            max_size = block.size;
        }
    }
    return max_size;
}

inline void MemoryManager::displayMemory() const {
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

inline void MemoryManager::displayFreeList() const {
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

inline bool MemoryManager::exportStatistics(string filename) const {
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

#endif // MEMORY_MANAGER_H
