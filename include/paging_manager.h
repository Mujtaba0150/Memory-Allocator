#ifndef PAGING_MANAGER_H
#define PAGING_MANAGER_H

#include <vector>
#include <string>
#include <map>
#include <unordered_map>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <fstream>

using namespace std;

// Default page size in KB (can be overridden at runtime)
const int DEFAULT_PAGE_SIZE_KB = 4;

// Represents a page table entry
struct PageTableEntry {
    int page_number;        // Virtual page number
    int frame_number;       // Physical frame number (-1 if not in memory)
    bool valid;             // Valid bit (page is in memory)
    bool dirty;             // Dirty bit (page has been modified)
    bool referenced;        // Referenced bit (for page replacement)
    int access_count;       // Number of times accessed (for LRU)

    PageTableEntry(int page_num = -1, int frame_num = -1)
        : page_number(page_num), frame_number(frame_num), valid(false),
        dirty(false), referenced(false), access_count(0) {
    }
};

// Represents a physical memory frame
struct Frame {
    int frame_number;       // Frame number
    bool is_free;           // True if frame is available
    string process_name;    // Process using this frame
    int page_number;        // Virtual page number stored in this frame

    Frame(int frame_num)
        : frame_number(frame_num), is_free(true), process_name(""), page_number(-1) {
    }
};

// Page replacement algorithms
enum PageReplacementAlgorithm {
    FIFO,           // First In First Out
    LRU,            // Least Recently Used
    OPTIMAL,        // Optimal (requires future knowledge)
    CLOCK           // Clock algorithm (second chance)
};

// Process page table
struct ProcessPageTable {
    string process_name;
    int process_size;               // Total size in KB
    int num_pages;                  // Number of pages needed
    vector<PageTableEntry> pages;   // Page table entries

    ProcessPageTable(string name = "", int size = 0)
        : process_name(name), process_size(size), num_pages(0) {
    }
};

// Paging Manager class
class PagingManager {
private:
    int total_memory;                               // Total physical memory in KB
    int page_size;                                  // Page size in KB (user configurable)
    int num_frames;                                 // Total number of frames
    vector<Frame> frames;                           // Physical memory frames
    map<string, ProcessPageTable> page_tables;      // Page tables for each process
    PageReplacementAlgorithm replacement_algo;      // Current page replacement algorithm

    // Statistics
    int page_faults;
    int page_hits;
    int total_accesses;

    // FIFO queue for FIFO algorithm
    vector<int> fifo_queue;

    // Clock algorithm data
    int clock_hand;

    // Helper functions
    int findFreeFrame();
    int selectVictimFrame(const string& process_name);
    int selectVictimFIFO();
    int selectVictimLRU();
    int selectVictimClock();
    void updateAccessStatistics(PageTableEntry& entry);

public:
    // Constructor
    PagingManager(int memory_size, int page_size_kb = DEFAULT_PAGE_SIZE_KB);

    // Destructor
    ~PagingManager();

    // Set page replacement algorithm
    void setReplacementAlgorithm(PageReplacementAlgorithm algo);

    // Create a process with paging
    bool createProcess(string process_name, int process_size);

    // Remove a process and free its frames
    bool removeProcess(string process_name);

    // Access a page (for read/write operations)
    bool accessPage(string process_name, int virtual_address, bool is_write = false);

    // Translate virtual address to physical address
    int translateAddress(string process_name, int virtual_address);

    // Get page table for a process
    ProcessPageTable* getPageTable(string process_name);

    // Display functions
    void displayPageTable(string process_name) const;
    void displayAllPageTables() const;
    void displayFrameTable() const;
    void displayStatistics() const;
    void visualizeMemory() const;

    // Calculate internal fragmentation
    int getInternalFragmentation() const;

    // Calculate external fragmentation (should be 0 for paging)
    int getExternalFragmentation() const;

    // Get statistics
    int getPageFaults() const { return page_faults; }
    int getPageHits() const { return page_hits; }
    double getPageFaultRate() const;

    // Reset statistics
    void resetStatistics();

    // Simulate a sequence of memory accesses
    void simulateMemoryAccess(string process_name, vector<int> addresses, vector<bool> write_flags);

    // Get total free frames
    int getFreeFrames() const;

    // Get memory utilization percentage
    double getMemoryUtilization() const;

    // Get page size
    int getPageSize() const { return page_size; }

    // Export statistics to file
    bool exportStatistics(string filename) const;
};

// ===================== IMPLEMENTATION ===================== //

inline PagingManager::PagingManager(int memory_size, int page_size_kb)
    : total_memory(memory_size), page_size(page_size_kb), replacement_algo(FIFO),
    page_faults(0), page_hits(0), total_accesses(0), clock_hand(0) {

    // Calculate number of frames
    num_frames = memory_size / page_size;

    // Initialize frames
    for(int i = 0; i < num_frames; i++) {
        frames.push_back(Frame(i));
    }

    cout << "Paging Manager initialized with " << num_frames
        << " frames of " << page_size << " KB each.\n";
}

inline PagingManager::~PagingManager() {
    frames.clear();
    page_tables.clear();
}

inline void PagingManager::setReplacementAlgorithm(PageReplacementAlgorithm algo) {
    replacement_algo = algo;

    string algo_name;
    switch(algo) {
        case FIFO: algo_name = "FIFO"; break;
        case LRU: algo_name = "LRU"; break;
        case OPTIMAL: algo_name = "OPTIMAL"; break;
        case CLOCK: algo_name = "CLOCK"; break;
    }
    cout << "Page replacement algorithm set to: " << algo_name << "\n";
}

inline int PagingManager::findFreeFrame() {
    for(int i = 0; i < num_frames; i++) {
        if(frames[i].is_free) {
            return i;
        }
    }
    return -1; // No free frame
}

inline int PagingManager::selectVictimFIFO() {
    if(fifo_queue.empty()) return 0;

    int victim_frame = fifo_queue[0];
    fifo_queue.erase(fifo_queue.begin());
    return victim_frame;
}

inline int PagingManager::selectVictimLRU() {
    int min_access = total_accesses + 1;
    int victim_frame = 0;

    for(int i = 0; i < num_frames; i++) {
        if(!frames[i].is_free) {
            string proc_name = frames[i].process_name;
            int page_num = frames[i].page_number;

            if(page_tables.find(proc_name) != page_tables.end()) {
                ProcessPageTable& pt = page_tables[proc_name];
                if(page_num >= 0 && page_num < (int)pt.pages.size()) {
                    if(pt.pages[page_num].access_count < min_access) {
                        min_access = pt.pages[page_num].access_count;
                        victim_frame = i;
                    }
                }
            }
        }
    }

    return victim_frame;
}

inline int PagingManager::selectVictimClock() {
    while(true) {
        if(!frames[clock_hand].is_free) {
            string proc_name = frames[clock_hand].process_name;
            int page_num = frames[clock_hand].page_number;

            if(page_tables.find(proc_name) != page_tables.end()) {
                ProcessPageTable& pt = page_tables[proc_name];
                if(page_num >= 0 && page_num < (int)pt.pages.size()) {
                    if(pt.pages[page_num].referenced) {
                        pt.pages[page_num].referenced = false;
                    }
                    else {
                        int victim = clock_hand;
                        clock_hand = (clock_hand + 1) % num_frames;
                        return victim;
                    }
                }
            }
        }

        clock_hand = (clock_hand + 1) % num_frames;
    }
}

inline int PagingManager::selectVictimFrame(const string& process_name) {
    switch(replacement_algo) {
        case FIFO:
            return selectVictimFIFO();
        case LRU:
            return selectVictimLRU();
        case CLOCK:
            return selectVictimClock();
        default:
            return 0;
    }
}

inline void PagingManager::updateAccessStatistics(PageTableEntry& entry) {
    entry.referenced = true;
    entry.access_count = ++total_accesses;
}

inline bool PagingManager::createProcess(string process_name, int process_size) {
    if(page_tables.find(process_name) != page_tables.end()) {
        cout << "Error: Process " << process_name << " already exists.\n";
        return false;
    }

    int num_pages = (int)ceil((double)process_size / page_size);

    ProcessPageTable pt(process_name, process_size);
    pt.num_pages = num_pages;

    for(int i = 0; i < num_pages; i++) {
        pt.pages.push_back(PageTableEntry(i, -1));
    }

    page_tables[process_name] = pt;

    cout << "Process " << process_name << " created with " << num_pages
        << " pages (" << process_size << " KB).\n";

    return true;
}

inline bool PagingManager::removeProcess(string process_name) {
    if(page_tables.find(process_name) == page_tables.end()) {
        cout << "Error: Process " << process_name << " not found.\n";
        return false;
    }

    ProcessPageTable& pt = page_tables[process_name];

    for(auto& entry : pt.pages) {
        if(entry.valid && entry.frame_number >= 0) {
            frames[entry.frame_number].is_free = true;
            frames[entry.frame_number].process_name = "";
            frames[entry.frame_number].page_number = -1;

            if(replacement_algo == FIFO) {
                fifo_queue.erase(
                    remove(fifo_queue.begin(), fifo_queue.end(), entry.frame_number),
                    fifo_queue.end()
                );
            }
        }
    }

    page_tables.erase(process_name);

    cout << "Process " << process_name << " removed and frames freed.\n";
    return true;
}

inline bool PagingManager::accessPage(string process_name, int virtual_address, bool is_write) {
    if(page_tables.find(process_name) == page_tables.end()) {
        cout << "Error: Process " << process_name << " not found.\n";
        return false;
    }

    ProcessPageTable& pt = page_tables[process_name];

    int page_number = virtual_address / page_size;
    int offset = virtual_address % page_size;

    if(page_number < 0 || page_number >= pt.num_pages) {
        cout << "Error: Invalid virtual address " << virtual_address
            << " for process " << process_name << "\n";
        return false;
    }

    PageTableEntry& entry = pt.pages[page_number];

    if(entry.valid) {
        page_hits++;
        updateAccessStatistics(entry);

        if(is_write) {
            entry.dirty = true;
        }

        return true;
    }
    else {
        page_faults++;

        cout << "PAGE FAULT: Process " << process_name << ", Page " << page_number
            << " (Virtual Address: " << virtual_address << ")\n";

        int frame_num = findFreeFrame();

        if(frame_num == -1) {
            cout << "  No free frames available. Performing page replacement...\n";
            frame_num = selectVictimFrame(process_name);

            if(!frames[frame_num].is_free) {
                string victim_proc = frames[frame_num].process_name;
                int victim_page = frames[frame_num].page_number;

                if(page_tables.find(victim_proc) != page_tables.end()) {
                    ProcessPageTable& victim_pt = page_tables[victim_proc];
                    if(victim_page >= 0 && victim_page < (int)victim_pt.pages.size()) {
                        victim_pt.pages[victim_page].valid = false;
                        victim_pt.pages[victim_page].frame_number = -1;

                        cout << "  Evicted: Process " << victim_proc
                            << ", Page " << victim_page << " from Frame " << frame_num << "\n";
                    }
                }
            }
        }

        entry.frame_number = frame_num;
        entry.valid = true;
        updateAccessStatistics(entry);

        if(is_write) {
            entry.dirty = true;
        }

        frames[frame_num].is_free = false;
        frames[frame_num].process_name = process_name;
        frames[frame_num].page_number = page_number;

        if(replacement_algo == FIFO) {
            fifo_queue.push_back(frame_num);
        }

        cout << "  Loaded: Process " << process_name << ", Page " << page_number
            << " into Frame " << frame_num << "\n";

        return true;
    }
}

inline int PagingManager::translateAddress(string process_name, int virtual_address) {
    if(page_tables.find(process_name) == page_tables.end()) {
        return -1;
    }

    ProcessPageTable& pt = page_tables[process_name];
    int page_number = virtual_address / page_size;
    int offset = virtual_address % page_size;

    if(page_number < 0 || page_number >= pt.num_pages) {
        return -1;
    }

    PageTableEntry& entry = pt.pages[page_number];

    if(!entry.valid) {
        return -1;
    }

    int physical_address = entry.frame_number * page_size + offset;
    return physical_address;
}

inline ProcessPageTable* PagingManager::getPageTable(string process_name) {
    if(page_tables.find(process_name) == page_tables.end()) {
        return nullptr;
    }
    return &page_tables[process_name];
}

inline void PagingManager::displayPageTable(string process_name) const {
    auto it = page_tables.find(process_name);
    if(it == page_tables.end()) {
        cout << "Process " << process_name << " not found.\n";
        return;
    }

    const ProcessPageTable& pt = it->second;

    cout << "\n============ PAGE TABLE: " << process_name << " ============\n";
    cout << "Process Size: " << pt.process_size << " KB\n";
    cout << "Number of Pages: " << pt.num_pages << "\n\n";

    cout << left << setw(8) << "Page#"
        << setw(10) << "Frame#"
        << setw(8) << "Valid"
        << setw(8) << "Dirty"
        << setw(10) << "Referenced"
        << setw(12) << "AccessCount" << endl;
    cout << "--------------------------------------------------------------\n";

    for(const auto& entry : pt.pages) {
        cout << left << setw(8) << entry.page_number
            << setw(10) << (entry.valid ? to_string(entry.frame_number) : "-")
            << setw(8) << (entry.valid ? "Yes" : "No")
            << setw(8) << (entry.dirty ? "Yes" : "No")
            << setw(10) << (entry.referenced ? "Yes" : "No")
            << setw(12) << entry.access_count << endl;
    }

    cout << "==============================================================\n\n";
}

inline void PagingManager::displayAllPageTables() const {
    if(page_tables.empty()) {
        cout << "No processes in memory.\n";
        return;
    }

    for(const auto& pair : page_tables) {
        displayPageTable(pair.first);
    }
}

inline void PagingManager::displayFrameTable() const {
    cout << "\n================ FRAME TABLE ================\n";
    cout << left << setw(10) << "Frame#"
        << setw(10) << "Status"
        << setw(15) << "Process"
        << setw(8) << "Page#" << endl;
    cout << "---------------------------------------------\n";

    for(const auto& frame : frames) {
        cout << left << setw(10) << frame.frame_number
            << setw(10) << (frame.is_free ? "FREE" : "OCCUPIED")
            << setw(15) << (frame.is_free ? "-" : frame.process_name)
            << setw(8) << (frame.is_free ? "-" : to_string(frame.page_number)) << endl;
    }

    cout << "=============================================\n\n";
}

inline void PagingManager::displayStatistics() const {
    cout << "\n=================== STATISTICS ===================\n";
    cout << "Total Memory Accesses: " << (page_hits + page_faults) << "\n";
    cout << "Page Hits: " << page_hits << "\n";
    cout << "Page Faults: " << page_faults << "\n";

    if(page_hits + page_faults > 0) {
        double hit_rate = (double)page_hits / (page_hits + page_faults) * 100.0;
        double fault_rate = (double)page_faults / (page_hits + page_faults) * 100.0;
        cout << "Page Hit Rate: " << fixed << setprecision(2) << hit_rate << "%\n";
        cout << "Page Fault Rate: " << fixed << setprecision(2) << fault_rate << "%\n";
    }

    cout << "Free Frames: " << getFreeFrames() << " / " << num_frames << "\n";
    cout << "Memory Utilization: " << fixed << setprecision(2)
        << getMemoryUtilization() << "%\n";
    cout << "Internal Fragmentation: " << getInternalFragmentation() << " KB\n";
    cout << "External Fragmentation: " << getExternalFragmentation() << " KB (should be 0)\n";
    cout << "==================================================\n\n";
}

inline void PagingManager::visualizeMemory() const {
    cout << "\n================ MEMORY VISUALIZATION ================\n";
    cout << "Each block represents a frame of " << page_size << " KB\n";
    cout << "[P] = Occupied, [ ] = Free\n\n";

    int frames_per_row = 20;
    for(int i = 0; i < num_frames; i++) {
        if(i % frames_per_row == 0 && i > 0) {
            cout << "\n";
        }

        if(frames[i].is_free) {
            cout << "[ ]";
        }
        else {
            cout << "[" << frames[i].process_name[0] << "]";
        }
    }

    cout << "\n\nFrame Occupancy by Process:\n";
    map<string, int> process_frames;
    for(const auto& frame : frames) {
        if(!frame.is_free) {
            process_frames[frame.process_name]++;
        }
    }

    for(const auto& pair : process_frames) {
        cout << "  " << pair.first << ": " << pair.second << " frames ("
            << pair.second * page_size << " KB)\n";
    }

    cout << "======================================================\n\n";
}

inline int PagingManager::getInternalFragmentation() const {
    int internal_frag = 0;

    for(const auto& pair : page_tables) {
        const ProcessPageTable& pt = pair.second;
        int used_in_last_page = pt.process_size % page_size;
        if(used_in_last_page > 0) {
            internal_frag += page_size - used_in_last_page;
        }
    }

    return internal_frag;
}

inline int PagingManager::getExternalFragmentation() const {
    return 0;
}

inline double PagingManager::getPageFaultRate() const {
    int total = page_hits + page_faults;
    if(total == 0) return 0.0;
    return (double)page_faults / total * 100.0;
}

inline void PagingManager::resetStatistics() {
    page_faults = 0;
    page_hits = 0;
    total_accesses = 0;
    cout << "Statistics reset.\n";
}

inline void PagingManager::simulateMemoryAccess(string process_name,
    vector<int> addresses,
    vector<bool> write_flags) {
    cout << "\n=== Simulating Memory Access Sequence for " << process_name << " ===\n";

    for(size_t i = 0; i < addresses.size(); i++) {
        bool is_write = (i < write_flags.size()) ? write_flags[i] : false;
        cout << "\nAccess #" << (i + 1) << ": Virtual Address " << addresses[i]
            << " (" << (is_write ? "WRITE" : "READ") << ")\n";
        accessPage(process_name, addresses[i], is_write);
    }

    cout << "\n=== Simulation Complete ===\n";
}

inline int PagingManager::getFreeFrames() const {
    int count = 0;
    for(const auto& frame : frames) {
        if(frame.is_free) count++;
    }
    return count;
}

inline double PagingManager::getMemoryUtilization() const {
    int used_frames = num_frames - getFreeFrames();
    return (double)used_frames / num_frames * 100.0;
}

inline bool PagingManager::exportStatistics(string filename) const {
    ofstream outfile(filename);

    if(!outfile.is_open()) {
        cout << "Error: Could not open file " << filename << " for writing.\n";
        return false;
    }

    // Write header
    outfile << "=================== PAGING MANAGER STATISTICS ===================\n";
    outfile << "Export Date: " << __DATE__ << " " << __TIME__ << "\n";
    outfile << "================================================================\n\n";

    // Write memory configuration
    outfile << "--- MEMORY CONFIGURATION ---\n";
    outfile << "Total Memory: " << total_memory << " KB\n";
    outfile << "Page Size: " << page_size << " KB\n";
    outfile << "Number of Frames: " << num_frames << "\n";
    outfile << "Free Frames: " << getFreeFrames() << " / " << num_frames << "\n";
    outfile << "Memory Utilization: " << fixed << setprecision(2) << getMemoryUtilization() << "%\n\n";

    // Write page replacement algorithm
    outfile << "--- PAGE REPLACEMENT ALGORITHM ---\n";
    string algo_name;
    switch(replacement_algo) {
        case FIFO: algo_name = "FIFO"; break;
        case LRU: algo_name = "LRU"; break;
        case OPTIMAL: algo_name = "OPTIMAL"; break;
        case CLOCK: algo_name = "CLOCK"; break;
    }
    outfile << "Algorithm: " << algo_name << "\n\n";

    // Write statistics
    outfile << "--- PAGE STATISTICS ---\n";
    outfile << "Total Memory Accesses: " << (page_hits + page_faults) << "\n";
    outfile << "Page Hits: " << page_hits << "\n";
    outfile << "Page Faults: " << page_faults << "\n";

    if(page_hits + page_faults > 0) {
        double hit_rate = (double)page_hits / (page_hits + page_faults) * 100.0;
        double fault_rate = (double)page_faults / (page_hits + page_faults) * 100.0;
        outfile << "Page Hit Rate: " << fixed << setprecision(2) << hit_rate << "%\n";
        outfile << "Page Fault Rate: " << fixed << setprecision(2) << fault_rate << "%\n";
    }

    outfile << "\n--- FRAGMENTATION STATISTICS ---\n";
    outfile << "Internal Fragmentation: " << getInternalFragmentation() << " KB\n";
    outfile << "External Fragmentation: " << getExternalFragmentation() << " KB\n\n";

    // Write process page tables
    outfile << "--- PROCESS PAGE TABLES ---\n";
    if(page_tables.empty()) {
        outfile << "No processes in memory.\n\n";
    }
    else {
        for(const auto& pair : page_tables) {
            const ProcessPageTable& pt = pair.second;
            outfile << "\nProcess: " << pt.process_name << "\n";
            outfile << "Process Size: " << pt.process_size << " KB\n";
            outfile << "Number of Pages: " << pt.num_pages << "\n";
            outfile << left << setw(8) << "Page#"
                << setw(10) << "Frame#"
                << setw(8) << "Valid"
                << setw(8) << "Dirty"
                << setw(10) << "Referenced"
                << setw(12) << "AccessCount\n";
            outfile << "--------------------------------------------------------------\n";

            for(const auto& entry : pt.pages) {
                outfile << left << setw(8) << entry.page_number
                    << setw(10) << (entry.valid ? to_string(entry.frame_number) : "-")
                    << setw(8) << (entry.valid ? "Yes" : "No")
                    << setw(8) << (entry.dirty ? "Yes" : "No")
                    << setw(10) << (entry.referenced ? "Yes" : "No")
                    << setw(12) << entry.access_count << "\n";
            }
            outfile << "\n";
        }
    }

    // Write frame table
    outfile << "--- FRAME TABLE ---\n";
    outfile << left << setw(10) << "Frame#"
        << setw(10) << "Status"
        << setw(15) << "Process"
        << setw(8) << "Page#\n";
    outfile << "---------------------------------------------\n";

    for(const auto& frame : frames) {
        outfile << left << setw(10) << frame.frame_number
            << setw(10) << (frame.is_free ? "FREE" : "OCCUPIED")
            << setw(15) << (frame.is_free ? "-" : frame.process_name)
            << setw(8) << (frame.is_free ? "-" : to_string(frame.page_number)) << "\n";
    }

    outfile << "\n================================================================\n";
    outfile.close();

    cout << "Statistics exported successfully to " << filename << "\n";
    return true;
}

#endif // PAGING_MANAGER_H
