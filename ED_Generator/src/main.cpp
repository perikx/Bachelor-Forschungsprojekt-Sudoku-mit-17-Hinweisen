#include <iostream>
#include <chrono>
#include <omp.h>
#include "Sudoku_Solver.hpp"
#include "First_Band_Generator.hpp"

int main() {
    // Optimierung: I/O Synchronisation ausschalten für minimalen Overhead
    std::cin.tie(NULL);

    std::cout << "=== Sudoku ED Enumeration ===" << std::endl;
    std::cout << "Hardware Concurrency: " << omp_get_max_threads() << " Threads" << std::endl;

    Sudoku_Solver solver;

    //Initialisierung (Laden der Bänder)
    auto start_init = std::chrono::high_resolution_clock::now();
    solver.init();
    auto end_init = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff_init = end_init - start_init;
    std::cout << "Initialisierung abgeschlossen in " << diff_init.count() << "s\n" << std::endl;

    // Berechnung starten
    std::cout << "Starte Berechnung der 5.472.730.538 Gitter..." << std::endl;
    auto start_solve = std::chrono::high_resolution_clock::now();

    solver.generateAndSave();

    auto end_solve = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff_solve = end_solve - start_solve;

    
    std::cout << "\n=== FERTIG ===" << std::endl;
    std::cout << "Gesamtlaufzeit: " << diff_solve.count() << " s" << std::endl;
    std::cout << "Das entspricht ca. " << (diff_solve.count() / 3600.0) << " Stunden." << std::endl;

    return 0;
}


//Zum auslesen von Datein später
/*
// Liest 41 Bytes und macht daraus wieder ein 81-Zahlen Grid
bool readPacked(std::ifstream& in, Grid& g) {
    char temp[41];
    
    // Lese 41 Bytes auf einmal
    if (!in.read(temp, 41)) {
        return false; // Fehler oder Dateiende
    }

    // Die ersten 40 Bytes enthalten je 2 Zahlen
    for(int i=0; i<40; ++i) {
        uint8_t byte = static_cast<uint8_t>(temp[i]);
        
        // 1. Zahl: Byte um 4 nach rechts schieben
        g[2*i] = (byte >> 4) & 0x0F; 
        
        // 2. Zahl: Byte mit 00001111 (0x0F) maskieren
        g[2*i+1] = byte & 0x0F;      
    }

    // Das letzte Byte enthält nur die 81. Zahl (High Nibble)
    uint8_t lastByte = static_cast<uint8_t>(temp[40]);
    g[80] = (lastByte >> 4) & 0x0F;

    return true;
}

*/