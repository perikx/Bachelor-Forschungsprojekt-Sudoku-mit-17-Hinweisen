#include <iostream>
#include <vector>
#include <array>
#include <cassert>
#include <cstring>
#include <thread>
#include <future>
#include <cstdint>

#include "C:\Users\Yussuf\Bachelor-Forschungsprojekt-Sudoku-mit-17-Hinweisen\17_Clue_Search\src\17_Clue_Searcher.hpp"
 #include "C:\Users\Yussuf\Bachelor-Forschungsprojekt-Sudoku-mit-17-Hinweisen\17_Clue_Search\src\Uavsets.hpp"

// Mocking Grid for standalone compilation if needed
// (Remove this if you include your own Grid.h)
using Grid = std::array<uint8_t, 81>; 

// Forward declaration of your function if not in a header
const char *grid_to_char(const Grid &grid)
{
    // STATIC THREAD_LOCAL is critical here.
    // It allocates this buffer ONCE per thread (stack/static memory).
    // No malloc/free overhead, perfectly safe for OpenMP loops.
    static thread_local char buffer[82];

    for (int i = 0; i < 81; ++i)
    {
        uint8_t val = grid[i];

        // BBSudoku typically expects '.' for empty, but some versions accept '0'.
        // '.' is the safest standard for "ASCII" solvers.
        // If your specific BBSudoku version fails, change '.' to '0'.
        buffer[i] = (val == 0) ? '.' : (val + '0');
    }

    // Null-terminate the string so it acts as valid 'const char*'
    buffer[81] = '\0';

    return buffer;
}

void Test_Hitting_Vector_Fix() {
    std::cout << "[TEST] Hitting_Vector (Padding Logic)... ";

    // CASE 1: The Regression Test (The bug you fixed)
    // We need 10 bits. We have a 64-bit chunk.
    // Bits 0-9 are 1 (Set hit). Bits 10-63 are 0 (Padding).
    // OLD BUG: is_all_ones() would see 0s in 10-63 and return FALSE.
    // FIXED: is_all_ones() should ignore 10-63 and return TRUE.
    
    Hitting_Vector hv;
    hv.init(10); // bit_count = 10
    
    // Set valid bits to 1
    for(int i=0; i<10; ++i) hv.set_bit(i);
    
    // Ensure padding is 0 (just to be sure)
    // (Assuming direct access or re-init logic clears it)
    
    if (hv.is_all_ones() == true) {
        std::cout << "[PASS] is_all_ones ignored padding." << std::endl;
    } else {
        std::cout << "[FAIL] is_all_ones returned false! (Padding bug still exists)" << std::endl;
        exit(1);
    }

    if (hv.has_unhit_sets() == false) {
        std::cout << "[PASS] has_unhit_sets ignored padding." << std::endl;
    } else {
        std::cout << "[FAIL] has_unhit_sets found 'ghost' unhit sets in padding!" << std::endl;
        exit(1);
    }

    // CASE 2: Boundary Test (Exact 64 bits)
    Hitting_Vector hv64;
    hv64.init(64);
    for(int i=0; i<64; ++i) hv64.set_bit(i);
    
    assert(hv64.is_all_ones() == true);
    assert(hv64.has_unhit_sets() == false);
}

void Test_Grid_To_Char() {
    std::cout << "\n[TEST] grid_to_char... " << std::endl;

    // 1. Logic Check
    Grid g;
    g.fill(0); // Empty grid
    g[0] = 1;
    g[40] = 5;
    g[80] = 9;

    const char* res = grid_to_char(g);

    // Check Length
    assert(strlen(res) == 81 && "Length must be exactly 81");
    
    // Check Conversion
    assert(res[0] == '1' && "Index 0 should be '1'");
    assert(res[1] == '.' && "Index 1 should be '.' (was 0)");
    assert(res[40] == '5' && "Index 40 should be '5'");
    assert(res[80] == '9' && "Index 80 should be '9'");

    std::cout << "  -> Logic: OK" << std::endl;

    // 2. Thread Safety Check (Critical for 'static thread_local')
    // We spawn two threads. They both call grid_to_char simultaneously with diff grids.
    // If the buffer was just 'static' (not thread_local), they would overwrite each other.
    
    auto thread_func = [](uint8_t fill_val, char expected_char) {
        Grid t_grid;
        t_grid.fill(fill_val);
        
        // Call function
        const char* str = grid_to_char(t_grid);
        
        // Sleep to allow potential race condition overlap
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        
        // Verify this thread's buffer still holds THIS thread's data
        for(int i=0; i<81; ++i) {
            if (str[i] != expected_char) return false;
        }
        return true;
    };

    std::cout << "  -> Testing Thread Safety... ";
    
    // Thread A fills with 1s ('1')
    std::future<bool> f1 = std::async(std::launch::async, thread_func, 1, '1');
    // Thread B fills with 0s ('.')
    std::future<bool> f2 = std::async(std::launch::async, thread_func, 0, '.');

    bool t1_ok = f1.get();
    bool t2_ok = f2.get();

    if (t1_ok && t2_ok) {
        std::cout << "OK (Buffers are isolated)" << std::endl;
    } else {
        std::cout << "FAIL (Race Condition detected!)" << std::endl;
        exit(1);
    }
}

int main() {
    Test_Hitting_Vector_Fix();
    Test_Grid_To_Char();
    
    std::cout << "\nAll Tests Passed." << std::endl;
    return 0;
}