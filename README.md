# Bachelor-Forschungsprojekt: Sudoku mit 17 Hinweisen

Dieses Repository beinhaltet die Implementierung und Forschungsergebnisse zur Generierung und Analyse von Sudoku-Gittern mit der minimalen Anzahl von 17 Hinweisen.

## 🚀 Funktionsweise

Der Algorithmus arbeitet in zwei Phasen, um die enorme Anzahl an möglichen Sudoku-Gittern effizient zu bewältigen:

1.  **Phase 1 (Bänder-Generierung):**
    Erzeugung der 416 kanonischen "First Bands" (die ersten drei Zeilen), die als fundamentaler Baustein für alle Sudokus dienen. Diese reduzieren den Suchraum drastisch unter Ausnutzung von Symmetrien.

2.  **Phase 2 (Gitter-Vervollständigung):**
    Parallelisierte Generierung der vollständigen Gitter basierend auf den 416 Start-Bändern. Hierbei werden Isomorphien (Rotationen, Spiegelungen, Permutationen) in Echtzeit herausgefiltert.

## Optimierungen

* **Symmetrie-Reduktion:** Implementiert die vollständige Sudoku-Symmetriegruppe, um Duplikate durch Rotation, Spiegelung oder Relabeling zu vermeiden.
* **Speicher-Effizienz:** Verwendet `std::map` und `std::vector` für $O(1)$ und $O(\log N)$ Zugriffe auf kanonische Bänder.
* **I/O-Optimierung:** Setzt 1 MB Puffer für Schreiboperationen, um HDD/SSD-Bottlenecks zu minimieren, und speichert Gitter komprimiert (ohne die triviale erste Zeile).

## 📦 Kompilierung & Nutzung

Damit das Projekt korrekt kompiliert, muss die Ordnerstruktur wie folgt aussehen. Der `CMakeLists.txt` liegt im Hauptverzeichnis, die Quellcodes im `src`-Ordner.

```text
Sudoku_Project/
├── CMakeLists.txt          <-- Build-Konfiguration
├── src/                    <-- Alle .cpp und .hpp Dateien hier rein
│   ├── main.cpp
│   ├── Sudoku_Solver.cpp
│   ├── Sudoku_Solver.hpp
│   ├── First_Band_Generator.cpp
│   └── First_Band_Generator.hpp
├── build/                  <-- (Wird vom Nutzer erstellt)
└── README.md
```

```bash
mkdir build
cd build
cmake ..
make -j$(nproc)
./config_generator
```