#ifndef SUDOKU_SOLVER_HPP
#define SUDOKU_SOLVER_HPP

#include <vector>
#include <array>
#include <set>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <cstring>
#include <unordered_map>
#include "Sudoku_Definitions.hpp"

/*
 * STRUCT: Writer
 * ------------------------------------------------------------------
 * Verantwortlich für schnelles, gepuffertes Schreiben auf die Festplatte.
 * Verhindert, dass für jedes einzelne Gitter ein Systemaufruf (I/O)
 * stattfindet, was die Performance extrem ausbremsen würde.
 * Speichert Daten in einem 64KB Buffer und schreibt erst, wenn dieser voll ist.
 */
struct Writer {
    std::ofstream& out;
    std::vector<char> buffer;
    size_t cursor = 0;

    Writer(std::ofstream& stream) : out(stream), buffer(65536) {}

    ~Writer() { flush(); }

    void flush() {
        if (cursor > 0) {
            out.write(buffer.data(), cursor);
            cursor = 0;
        }
    }

    // Packt die Daten direkt in den Buffer. Prüft vorher, ob noch Platz ist.
    inline void write41(const char* data) {
        if (cursor + 41 > buffer.size()) {
            flush();
        }
        std::memcpy(buffer.data() + cursor, data, 41);
        cursor += 41;
    }
};

/*
 * CLASS: Sudoku_Solver
 * ------------------------------------------------------------------
 * Die Hauptklasse des Generators.
 * Verwaltet die Initialisierung der Bänder, die Parallelisierung via OpenMP
 * und die eigentliche Suche (Backtracking) sowie die Validierung (MinLex-Check).
 */
class Sudoku_Solver {
public:
    Sudoku_Solver();
    // Lädt die 416 kanonischen Bänder und bereitet ID-Maps vor
    void init();
    // Startet den Hauptprozess
    void generateAndSave(); 

private:
    // Datenstrukturen
    std::vector<Band> canonical_vector;
    std::unordered_map<Band, int, BandHash> raw_to_id_map; // Für Band-> ID look up
    int box_indices[81];

    // Backtracking solver
    /* * Kern-Algorithmus (Rekursiv).
     * Nutzt Bitmasken für Rows, Cols, Boxes für maximale Geschwindigkeit.
     */
    long long solve(Grid& g, int cellIdx, int band1Idx, uint16_t* rows, uint16_t* cols, uint16_t* boxes, Writer& writer) const;

    // Minlex-Checks
    int compareRelabeledTopBand(const Band& candidateTop, const Band& baseTop) const;
    bool checkIsMinimal(const Grid& baseGrid, int id_b1, int id_b2, int id_b3, int id_s1, int id_s2, int id_s3) const;
    int compareBands(const Band& a, const Band& b)const;
    
    // Helfer
    void extractBand(const Grid& g, int bandIdx, Band& out) const;
    void extractStack(const Grid& g, int stackIdx, Band& out) const;
    int compareGrids(const Grid& a, const Grid& b) const;
    static void transposeGrid(const Grid& g, Grid& out);
    
    //Benutzt die Map von First_Bands
    int getBandID(const Band &b) const;
    Band relabelBand(const Band& input) const;


};
#endif