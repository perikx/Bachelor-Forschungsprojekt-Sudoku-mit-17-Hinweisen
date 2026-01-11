# Sudoku Grid Generator (Essentially Different Grids)

Dieses Repository enthält die Implementierung eines C++ Generators zur Erzeugung aller wesentlich verschiedenen (essentially different) Sudoku-Lösungsgitter. Das Programm dient als Grundlage für die Analyse von Sudokus mit der minimalen Anzahl von 17 Hinweisen.

## Funktionsweise

Der Algorithmus verwendet ein Backtracking-Verfahren kombiniert mit Methoden der Symmetrie-Reduktion, um den Suchraum von $6,67 \times 10^{21}$ auf die Menge der wesentlich verschiedenen Gitter (ca. 5,47 Milliarden) zu reduzieren.

### 1. Phase: Generierung der Start-Bänder
Der Algorithmus beginnt nicht mit einem leeren Gitter, sondern nutzt 416 vorberechnete, kanonische "First Bands" (Zeilen 1-3). Diese repräsentieren alle möglichen Startkonfigurationen unter Berücksichtigung der Sudoku-Symmetriegruppe.

### 2. Phase: Vervollständigung und Filterung
Basierend auf den Start-Bändern werden vollständige Gitter generiert. Vor der Speicherung durchläuft jedes gefundene Gitter einen Minimality-Check, um Isomorphien auszuschließen. Dieser Check erfolgt in zwei Stufen:

* **Strict Mode (ID-basiert):**
    Sofern die IDs aller Bänder und Stacks im Gitter strikt größer sind als die ID des ersten Bandes, ist das Gitter per Definition minimal bezüglich Transposition und Band-Tausch. Es werden lediglich interne Zeilen- und Spaltenpermutationen geprüft. Dies ist der rechentechnisch günstige Regelfall.

* **Symmetry Mode (Vollständiger Check):**
    Falls eine Band- oder Stack-ID identisch zur ID des ersten Bandes ist, wird ein vollständiger Isomorphie-Test durchgeführt (inklusive Transposition). Ein dynamisches Pruning bricht die Überprüfung ab, sobald eine Permutation ein lexikographisch größeres Gitter erzeugt.

### 3. Datenspeicherung (Bit-Packing)
Zur Reduktion des Speicherbedarfs und der I/O-Last werden die Gitter komprimiert gespeichert. Zwei Sudoku-Ziffern (4 Bit) werden in einem Byte zusammengefasst. Die Dateigröße pro Gitter beträgt 41 Bytes.

## Kompilierung und Ausführung

Das Projekt benötigt einen C++ Compiler mit C++17 Unterstützung sowie CMake.

**Build-Prozess:**

1.  Verzeichnis erstellen:
    ```bash
    mkdir build
    cd build
    ```

2.  Konfiguration (Release-Modus empfohlen):
    ```bash
    cmake -DCMAKE_BUILD_TYPE=Release ..
    ```

3.  Kompilieren:
    ```bash
    cmake --build .
    ```

4.  Ausführen:
    ```bash
    Sudoku_Generator.exe
    ```

## Datenformat

Die Ausgabe erfolgt in Binärdateien (`solutions_band_X.bin`).

**Spezifikation (41 Bytes):**
* **Byte 0-39:** Jedes Byte enthält zwei Ziffern.
    * Bits 4-7 (High Nibble): Ziffer an Index `2*i`
    * Bits 0-3 (Low Nibble): Ziffer an Index `2*i + 1`
* **Byte 40:** Enthält die letzte Ziffer (Index 80) im High Nibble.

**Code-Beispiel zum Einlesen:**

```cpp
#include <fstream>
#include <vector>
#include <cstdint>

bool readPacked(std::ifstream& in, std::vector<uint8_t>& grid) {
    grid.resize(81);
    char buffer[41];

    if (!in.read(buffer, 41)) return false;

    for(int i = 0; i < 40; ++i) {
        uint8_t b = static_cast<uint8_t>(buffer[i]);
        grid[2*i]     = (b >> 4) & 0x0F;
        grid[2*i+1]   = b & 0x0F;
    }
    grid[80] = (static_cast<uint8_t>(buffer[40]) >> 4) & 0x0F;

    return true;
}
```
