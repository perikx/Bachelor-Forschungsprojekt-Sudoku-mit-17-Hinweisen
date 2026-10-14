# Difficulty Rater

Regelbasierter Schwierigkeitsbewerter für Sudoku-Rätsel, als Erweiterung des
17-Hinweis-Sudoku-Projekts. Er ordnet die gefundenen 17-Clue-Rätsel zusätzlich
nach den benötigten Lösungstechniken ein und orientiert sich dabei an der
Technikhierarchie von Sudoku Explainer (SE) v1.2.1 — implementiert ist das
Präfix der Hierarchie bis SER 4.0 (Full House bis Hidden Triple). Ziel ist
keine vollständige Nachbildung von SE, sondern eine praktische Klassifikation
der bekannten Rätsel bis zu einem definierten Technikniveau.

Pro Rätsel werden drei Maße berechnet:

- **SER** — Wert der schwierigsten benötigten Technik (1.0–4.0). Rätsel, die
  über das implementierte Präfix hinausgehen, werden in einem Sammelwert
  zusammengefasst (im Plot bei 5.0), das ist kein echter SE-Wert.
- **Abhängigkeit** (eigene Variante nach Peláneks Idee) — `1 / mittlere Anzahl
  gleichzeitig lösbarer Zellen pro Runde`, Runden ohne lösbare Zelle
  ausgeschlossen.
- **Engpass-Anzahl** — Anzahl der Schritte mit genau einer lösbaren Zelle.

## Aufbau

```
Difficulty_Rater/
  src/            C++20-Quellcode (DifficultyRater.{hpp,cpp}, main.cpp, CMakeLists.txt)
  visualize.py    Auswertung und Plots (matplotlib, pandas)
  results.csv     Ergebnis über alle 49.158 Rätsel
  plots/          erzeugte Grafiken
```

Die Eingabedaten (`17_Clue_Puzzles.txt`) werden nicht dupliziert, sie liegen
bereits unter [`17_Clue_Search/data/`](../17_Clue_Search/data/).

## Bauen

```bash
cd src
g++ -std=c++20 -O3 -o difficulty_rater main.cpp DifficultyRater.cpp
```

oder per CMake:

```bash
cmake -S src -B src/build -DCMAKE_BUILD_TYPE=Release
cmake --build src/build
```

## Ausführen

Eingabe ist die Rätseldatei (ein 81-Zeichen-String pro Zeile, `0`/`.` = leer):

```bash
cd src
./difficulty_rater ../../17_Clue_Search/data/17_Clue_Puzzles.txt ../results.csv
```

Ohne Argumente werden genau diese beiden Pfade als Standard verwendet.

## Visualisieren

```bash
python visualize.py results.csv -o plots
```

Benötigt `matplotlib`, `numpy` und `pandas`.

## Ergebnis (Kurzfassung)

Von den 49.158 17-Hinweis-Rätseln werden **41.666 (84,8 %)** mit Techniken bis
SER 4.0 eingeordnet. **35,1 %** aller Rätsel brauchen nur Full House und Hidden
Singles (SER ≤ 1.5), **61,7 %** kommen ohne Eliminationstechnik aus
(SER ≤ 2.5) — eine minimale Hinweiszahl bedeutet also nicht automatisch hohe
Schwierigkeit. Die Engpass-Anzahl steigt deutlich mit dem SER (r = 0,61 über
die eingeordneten Rätsel), die Abhängigkeit nur schwach (r = 0,35). Über alle
Rätsel inklusive des Sammelwerts 5.0 ergibt sich r = 0,56; dieser Wert wird vom
Sammelwert getragen und ist kein echter SE-Zusammenhang.

X-Wing und Swordfish sind nur in 37 bzw. 3 Rätseln die schwierigste Technik,
werden aber in 321 bzw. 168 Rätseln verwendet.

## Abweichungen und Annahmen

- Die Technikhierarchie und die Reihenfolge folgen Sudoku Explainer 1.2.1.
  Direct-Techniken (Direct Pointing/Claiming/Hidden Pair/Hidden Triple) zählen
  wie in SE nur, wenn die Elimination einen Hidden Single erzeugt: bei Pointing
  in einem anderen Block entlang der Linie, bei Claiming in einer parallelen
  Linie durch den Block, bei Hidden Sets in derselben Einheit. Gesetzt wird nur
  dieser Hidden Single; weitere Streichungen werden wie in SE nicht übernommen
  (SE-FAQ, „Direct Pointing“ vs. „Pointing“).
- Die **Abhängigkeit** ist eine eigene Variante nach Peláneks Idee: gezählt
  wird pro Runde der Bewertungsschleife; Runden ohne direkt lösbare Zelle
  (reine Eliminationsrunden) gehen nicht in den Mittelwert ein. Bei ungelösten
  Rätseln beziehen sich Abhängigkeit und Engpässe nur auf den Verlauf bis zum
  Abbruch. Der letzte Schritt eines gelösten Rätsels ist immer ein Engpass.

> Hinweis: Die Werte stammen aus dieser eigenen C++-Implementierung des
> SE-Präfixes bis 4.0 und sind nicht puzzleweise gegen das originale
> Sudoku Explainer validiert.
