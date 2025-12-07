# Bachelor-Forschungsprojekt: Sudoku mit 17 Hinweisen

Dieses Repository beinhaltet die Implementierung und Forschungsergebnisse zur Generierung und Analyse von Sudoku-Gittern mit der minimalen Anzahl von 17 Hinweisen.

## 📁 Projektstruktur

Das Projekt ist in zwei Hauptbereiche unterteilt:

1.  **C++ Implementierung (Main)**: Der Hauptteil der Arbeit zur Berechnung der 9x9 Sudokus (WIP).
2.  **Prototyp (Python)**: Ein `4x4` Sudoku-Generator zum Testen der Logik für "Essentially Different" (ED) Grids.
3.  **Virtual Catalog Wrapper**: Tools zur Interaktion mit externen Katalogen.

## 🚀 Nutzung des Prototyps & Wrappers

Der Prototyp dient dazu, unsere Vorgehensweise bei der Erzeugung von ED-Grids zu validieren. Zusätzlich wird ein Wrapper für die `Virtual-catalog-DLL` bereitgestellt.

### Voraussetzungen
Folgende DLLs müssen im Verzeichnis vorhanden sein (siehe `Virtual-catalog-DLL`):
* `skbvcminlex.dll`
* `skbminlex.dll`
* `skgminlex.dll`
* `skbgridmin.dll`

### Ausführung (Python Wrapper)

Die ED-Sudokus können über das Skript `run.py` generiert werden oder direkt über die Konsole:

```bash
# Generiert alle ED-Sudokus in einem Band-Bereich
sktvcat -c0 -v0-[ANFANG] -v1-[ENDE] -v2-1

# Beispiel (Indizes 0 bis 415):
sktvcat -c0 -v0-0 -v1-415
