import sys
import os

def unpack_grid(chunk):
    """
    Entpackt 41 Bytes Binärdaten in eine Liste von 81 Integers.
    Format:
      - Bytes 0-39: Je 2 Zahlen (High Nibble, Low Nibble)
      - Byte 40: Letzte Zahl im High Nibble
    """
    grid = []
    
    # Die ersten 40 Bytes verarbeiten (80 Zahlen)
    for i in range(40):
        byte = chunk[i]
        
        # High Nibble (erste Zahl)
        num1 = (byte >> 4) & 0x0F
        grid.append(num1)
        
        # Low Nibble (zweite Zahl)
        num2 = byte & 0x0F
        grid.append(num2)
        
    # Das letzte Byte (41. Byte) verarbeiten (81. Zahl)
    last_byte = chunk[40]
    last_num = (last_byte >> 4) & 0x0F
    grid.append(last_num)
    
    return grid

def print_sudoku(grid):
    """Gibt das Gitter im klassischen Sudoku-Format aus."""
    print("+-------+-------+-------+")
    for r in range(9):
        line = "| "
        for c in range(9):
            val = grid[r * 9 + c]
            # Ersetze 0 durch '.' für bessere Lesbarkeit, falls 0 vorkommt
            char = str(val) if val != 0 else "."
            line += f"{char} "
            
            if (c + 1) % 3 == 0:
                line += "| "
        print(line)
        if (r + 1) % 3 == 0:
            print("+-------+-------+-------+")

def main():
    if len(sys.argv) < 2:
        print("Verwendung: python3 read_sudoku.py <dateiname.bin> [limit]")
        sys.exit(1)

    filename = sys.argv[1]
    
    # Optional: Limit für die Ausgabe (Standard: 5 Stück anzeigen)
    limit = 5
    if len(sys.argv) > 2:
        limit = int(sys.argv[2])

    if not os.path.exists(filename):
        print(f"Fehler: Datei '{filename}' nicht gefunden.")
        sys.exit(1)

    file_size = os.path.getsize(filename)
    if file_size % 41 != 0:
        print(f"Warnung: Dateigröße ({file_size} Bytes) ist kein Vielfaches von 41!")
        print("Die letzte Lösung könnte unvollständig sein.")

    print(f"Lese Datei: {filename}")
    print(f"Dateigröße: {file_size / (1024*1024):.2f} MB")
    print("=" * 30)

    count = 0
    with open(filename, "rb") as f:
        while True:
            # Lese exakt 41 Bytes
            chunk = f.read(41)
            
            if not chunk:
                break
                
            if len(chunk) < 41:
                print("Unvollständiger Block am Ende der Datei gefunden.")
                break

            grid = unpack_grid(chunk)
            count += 1
            
            # Nur die ersten 'limit' Sudokus anzeigen
            if count <= limit:
                print(f"\nLösung #{count}:")
                print_sudoku(grid)
            elif count == limit + 1:
                print(f"\n... (Weitere Ausgaben unterdrückt, zeige nur die ersten {limit}) ...")

    print("=" * 30)
    print(f"Fertig! Insgesamt {count} gültige Sudokus gefunden.")

if __name__ == "__main__":
    main()