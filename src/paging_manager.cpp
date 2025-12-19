#include "../include/paging_manager.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <fstream>

using namespace std;

/**
 * Constructor: Initialize paging manager with given memory size and page size
 * @param memory_size: Total physical memory size in KB
 * @param page_size_kb: Page size in KB
 */
PagingManager::PagingManager(int memory_size, int page_size_kb)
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

/**
 * Destructor
 */
PagingManager::~PagingManager() {
    frames.clear();
    page_tables.clear();
}

/**
 * Set the page replacement algorithm
 * @param algo: The algorithm to use (FIFO, LRU, OPTIMAL, CLOCK)
 */
void PagingManager::setReplacementAlgorithm(PageReplacementAlgorithm algo) {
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

/**
 * Find a free frame in physical memory
 * @return frame number if found, -1 if no free frames
 */
int PagingManager::findFreeFrame() {
    for(int i = 0; i < num_frames; i++) {
        if(frames[i].is_free) {
            return i;
        }
    }
    return -1; // No free frame
}

/**
 * Select a victim frame for page replacement using FIFO
 * @return frame number of the victim
 */
int PagingManager::selectVictimFIFO() {
    if(fifo_queue.empty()) return 0;

    int victim_frame = fifo_queue[0];
    fifo_queue.erase(fifo_queue.begin());
    return victim_frame;
}

/**
 * Select a victim frame for page replacement using LRU
 * @return frame number of the victim
 */
int PagingManager::selectVictimLRU() {
    int min_access = total_accesses + 1;
    int victim_frame = 0;

    for(int i = 0; i < num_frames; i++) {
        if(!frames[i].is_free) {
            // Find the page table entry for this frame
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

/**
 * Select a victim frame for page replacement using Clock algorithm
 * @return frame number of the victim
 */
int PagingManager::selectVictimClock() {
    while(true) {
        // If current frame is occupied
        if(!frames[clock_hand].is_free) {
            string proc_name = frames[clock_hand].process_name;
            int page_num = frames[clock_hand].page_number;

            if(page_tables.find(proc_name) != page_tables.end()) {
                ProcessPageTable& pt = page_tables[proc_name];
                if(page_num >= 0 && page_num < (int)pt.pages.size()) {
                    // Check reference bit
                    if(pt.pages[page_num].referenced) {
                        // Give second chance
                        pt.pages[page_num].referenced = false;
                    }
                    else {
                        // Found victim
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

/**
 * Select a victim frame for page replacement
 * @param process_name: Name of the process requesting a frame
 * @return frame number of the victim
 */
int PagingManager::selectVictimFrame(const string& process_name) {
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

/**
 * Update access statistics for a page
 * @param entry: Page table entry to update
 */
void PagingManager::updateAccessStatistics(PageTableEntry& entry) {
    entry.referenced = true;
    entry.access_count = ++total_accesses;
}

/**
 * Create a process with paging
 * @param process_name: Name of the process
 * @param process_size: Size of the process in KB
 * @return true if process created successfully
 */
bool PagingManager::createProcess(string process_name, int process_size) {
    // Check if process already exists
    if(page_tables.find(process_name) != page_tables.end()) {
        cout << "Error: Process " << process_name << " already exists.\n";
        return false;
    }

    // Calculate number of pages needed
    int num_pages = (int)ceil((double)process_size / page_size);

    // Create page table for the process
    ProcessPageTable pt(process_name, process_size);
    pt.num_pages = num_pages;

    // Initialize page table entries
    for(int i = 0; i < num_pages; i++) {
        pt.pages.push_back(PageTableEntry(i, -1));
    }

    page_tables[process_name] = pt;

    cout << "Process " << process_name << " created with " << num_pages
        << " pages (" << process_size << " KB).\n";

    return true;
}

/**
 * Remove a process and free its frames
 * @param process_name: Name of the process to remove
 * @return true if process removed successfully
 */
bool PagingManager::removeProcess(string process_name) {
    // Check if process exists
    if(page_tables.find(process_name) == page_tables.end()) {
        cout << "Error: Process " << process_name << " not found.\n";
        return false;
    }

    ProcessPageTable& pt = page_tables[process_name];

    // Free all frames used by this process
    for(auto& entry : pt.pages) {
        if(entry.valid && entry.frame_number >= 0) {
            frames[entry.frame_number].is_free = true;
            frames[entry.frame_number].process_name = "";
            frames[entry.frame_number].page_number = -1;

            // Remove from FIFO queue if using FIFO
            if(replacement_algo == FIFO) {
                fifo_queue.erase(
                    remove(fifo_queue.begin(), fifo_queue.end(), entry.frame_number),
                    fifo_queue.end()
                );
            }
        }
    }

    // Remove page table
    page_tables.erase(process_name);

    cout << "Process " << process_name << " removed and frames freed.\n";
    return true;
}

/**
 * Access a page (handles page faults)
 * @param process_name: Name of the process
 * @param virtual_address: Virtual address to access
 * @param is_write: True if this is a write operation
 * @return true if access successful
 */
bool PagingManager::accessPage(string process_name, int virtual_address, bool is_write) {
    // Check if process exists
    if(page_tables.find(process_name) == page_tables.end()) {
        cout << "Error: Process " << process_name << " not found.\n";
        return false;
    }

    ProcessPageTable& pt = page_tables[process_name];

    // Calculate page number and offset
    int page_number = virtual_address / page_size;
    int offset = virtual_address % page_size;

    // Check if page number is valid
    if(page_number < 0 || page_number >= pt.num_pages) {
        cout << "Error: Invalid virtual address " << virtual_address << " for process " << process_name << "\n";
        return false;
    }

    PageTableEntry& entry = pt.pages[page_number];

    // Check if page is in memory (valid bit)
    if(entry.valid) {
        // Page hit
        page_hits++;
        updateAccessStatistics(entry);

        if(is_write) {
            entry.dirty = true;
        }

        return true;
    }
    else {
        // Page fault
        page_faults++;

        cout << "PAGE FAULT: Process " << process_name << ", Page " << page_number
            << " (Virtual Address: " << virtual_address << ")\n";

        // Find a free frame
        int frame_num = findFreeFrame();

        if(frame_num == -1) {
            // No free frame, need to replace
            cout << "  No free frames available. Performing page replacement...\n";
            frame_num = selectVictimFrame(process_name);

            // Evict the page in this frame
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

        // Load page into frame
        entry.frame_number = frame_num;
        entry.valid = true;
        updateAccessStatistics(entry);

        if(is_write) {
            entry.dirty = true;
        }

        // Update frame
        frames[frame_num].is_free = false;
        frames[frame_num].process_name = process_name;
        frames[frame_num].page_number = page_number;

        // Add to FIFO queue if using FIFO
        if(replacement_algo == FIFO) {
            fifo_queue.push_back(frame_num);
        }

        cout << "  Loaded: Process " << process_name << ", Page " << page_number
            << " into Frame " << frame_num << "\n";

        return true;
    }
}

/**
 * Translate virtual address to physical address
 * @param process_name: Name of the process
 * @param virtual_address: Virtual address to translate
 * @return physical address, or -1 if page not in memory
 */
int PagingManager::translateAddress(string process_name, int virtual_address) {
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
        return -1; // Page not in memory
    }

    int physical_address = entry.frame_number * page_size + offset;
    return physical_address;
}

/**
 * Get page table for a process
 * @param process_name: Name of the process
 * @return pointer to page table, or nullptr if not found
 */
ProcessPageTable* PagingManager::getPageTable(string process_name) {
    if(page_tables.find(process_name) == page_tables.end()) {
        return nullptr;
    }
    return &page_tables[process_name];
}

/**
 * Display page table for a specific process
 * @param process_name: Name of the process
 */
void PagingManager::displayPageTable(string process_name) const {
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

/**
 * Display all page tables
 */
void PagingManager::displayAllPageTables() const {
    if(page_tables.empty()) {
        cout << "No processes in memory.\n";
        return;
    }

    for(const auto& pair : page_tables) {
        displayPageTable(pair.first);
    }
}

/**
 * Display frame table
 */
void PagingManager::displayFrameTable() const {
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

/**
 * Display statistics
 */
void PagingManager::displayStatistics() const {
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

/**
 * Visualize memory layout
 */
void PagingManager::visualizeMemory() const {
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

/**
 * Calculate internal fragmentation
 * @return internal fragmentation in KB
 */
int PagingManager::getInternalFragmentation() const {
    int internal_frag = 0;

    for(const auto& pair : page_tables) {
        const ProcessPageTable& pt = pair.second;
        // Last page may have unused space
        int used_in_last_page = pt.process_size % page_size;
        if(used_in_last_page > 0) {
            internal_frag += page_size - used_in_last_page;
        }
    }

    return internal_frag;
}

/**
 * Calculate external fragmentation (should be 0 for paging)
 * @return external fragmentation in KB
 */
int PagingManager::getExternalFragmentation() const {
    // Paging eliminates external fragmentation
    return 0;
}

/**
 * Get page fault rate
 * @return page fault rate as a percentage
 */
double PagingManager::getPageFaultRate() const {
    int total = page_hits + page_faults;
    if(total == 0) return 0.0;
    return (double)page_faults / total * 100.0;
}

/**
 * Reset statistics
 */
void PagingManager::resetStatistics() {
    page_faults = 0;
    page_hits = 0;
    total_accesses = 0;
    cout << "Statistics reset.\n";
}

/**
 * Simulate a sequence of memory accesses
 * @param process_name: Name of the process
 * @param addresses: Vector of virtual addresses to access
 * @param write_flags: Vector of booleans indicating write operations
 */
void PagingManager::simulateMemoryAccess(string process_name,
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

/**
 * Get total free frames
 * @return number of free frames
 */
int PagingManager::getFreeFrames() const {
    int count = 0;
    for(const auto& frame : frames) {
        if(frame.is_free) count++;
    }
    return count;
}

/**
 * Get memory utilization percentage
 * @return memory utilization as a percentage
 */
double PagingManager::getMemoryUtilization() const {
    int used_frames = num_frames - getFreeFrames();
    return (double)used_frames / num_frames * 100.0;
}

/**
 * Export statistics to a file
 * @param filename: Name of the file to export to
 * @return true if export successful, false otherwise
 */
bool PagingManager::exportStatistics(string filename) const {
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