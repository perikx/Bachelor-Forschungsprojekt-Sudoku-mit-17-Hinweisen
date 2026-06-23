import os

def translate_bin_to_string(filename):
    if not os.path.exists(filename):
        print(f"Datei '{filename}' nicht gefunden.")
        return

    print(f"--- Lese Datei: {filename} ---")
    
    with open(filename, "rb") as f:
        band_index = 0
        while True:
            
            chunk = f.read(27)
            if not chunk:
                break
            
           
            numbers = list(chunk)
            
            # Formatierung als String
            # Zeile 1 (0-8), Zeile 2 (9-17), Zeile 3 (18-26)
            row1 = " ".join(str(n) for n in numbers[0:9])
            row2 = " ".join(str(n) for n in numbers[9:18])
            row3 = " ".join(str(n) for n in numbers[18:27])
            
            print(f"Band {band_index}:")
            print(f"  {row1}")
            print(f"  {row2}")
            print(f"  {row3}")
            print("-" * 20)
            
            band_index += 1

            if band_index >= 10:
                print("... (Ausgabe gestoppt, Datei enthält mehr Daten)")
                break

# Aufruf
translate_bin_to_string("First_Bands.bin")