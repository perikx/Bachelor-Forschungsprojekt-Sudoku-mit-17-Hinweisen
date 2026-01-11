#include "17_Clue_Searcher.hpp"
#include <omp.h>

const int BAND_OFFSETS[3] = {0, 27, 54};


Searcher::Searcher(){}

void Searcher::init(){
    band_gen.init(raw_to_id_map,canonical_clues);
};

const int BUFFER_SIZE = 50000;
const int CLUE_LIMIT_TOTAL = 17;   // Max clues

void Searcher::search() {
    std::cout << "Starting Global Search on all ED Sudokus..." << std::endl;
    
    int count_pruned; //Um zu wissen ob filter der effektiv genug ist

    // iterate through (solutions_band_0.bin to ..._415.bin)
    for (int i = 0; i < 416; ++i) {
        
        std::string filename = "solutions_band_" + std::to_string(i) + ".bin";
        std::ifstream file(filename, std::ios::binary);

        if (!file.is_open()) {
            // Einge Files zb solutions_band_412.bin sind leer
            continue; 
        }
        std::vector<Grid> buffer;
        buffer.reserve(BUFFER_SIZE);
        
        bool done = false;
        while (!done) {
            buffer.clear();
            Grid g;
            
            // 1. Fill Buffer
            while (buffer.size() < BUFFER_SIZE) {
                if (readPacked(file, g)) {
                    buffer.push_back(g);
                } else {
                    done = true;
                    break;
                }
            }

            if (buffer.empty()) break;

            // 2. Process Buffer
            #pragma omp parallel for schedule(dynamic, 1000)
            for (size_t k = 0; k < buffer.size(); ++k) {
                const Grid& grid = buffer[k];

                //Todo

                
            }
        }
    }
    std::cout << "Search Complete." << count_pruned <<" wurden gepruned" << std::endl;
}


void Searcher::extractBand(const Grid& g, int bandIdx, Band& out)const{
if(bandIdx < 0 || bandIdx > 2) return;
std::memcpy(out.data(), g.data() + BAND_OFFSETS[bandIdx], 27);
};


void Searcher::extractStack(const Grid& g, int stackIdx, Band& out)const{
int col_start = stackIdx * 3;
    
    // Wir wollen Stack-Spalte 0 in Band-Zeile 0 schreiben
    // Stack-Spalte 1 in Band-Zeile 1
    // Stack-Spalte 2 in Band-Zeile 2
    
    // Band Zeile 0 (Indizes 0-8 im out array) = Original Spalte col_start
    for(int r=0; r<9; ++r) {
        out[r] = g[r*9 + col_start]; 
    }

    // Band Zeile 1 (Indizes 9-17 im out array) = Original Spalte col_start + 1
    for(int r=0; r<9; ++r) {
        out[9 + r] = g[r*9 + col_start + 1]; 
    }

    // Band Zeile 2 (Indizes 18-26 im out array) = Original Spalte col_start + 2
    for(int r=0; r<9; ++r) {
        out[18 + r] = g[r*9 + col_start + 2]; 
    }
};

//Relabeled ein Band auf die Standard Form
Band Searcher::relabelBand(const Band& input) const {
    std::array<uint8_t, 9> map; // Größe 9, uninitialisiert für Speed
    Band output;

    // Erste Zeile (0-8) definiert das Mapping
    for(int i = 0; i < 9; ++i) {
        map[input[i] - 1] = i + 1; // Index: Wert - 1
        output[i] = i + 1;         // Die erste Zeile ist im Output immer 1..9
    }

    // Rest des Bandes (Zeilen 1 und 2) relabeln
    for(int i = 9; i < 27; ++i) {
        output[i] = map[input[i] - 1]; // Index: Wert - 1
    }
    
    return output;
}

//Get Band ID für minimal Check und zum prunen
 int Searcher::getBandID(const Band& b) const {
   Band rb=relabelBand(b);
    // Lookup
    auto it = raw_to_id_map.find(rb);
    if (it != raw_to_id_map.end()) return it->second;
    return -1; // Fallback, sollte nicht passieren bei vollständigen Bändern
}



bool Searcher::readPacked(std::ifstream& in, Grid& g) {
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