import os

def check_bin_files():
    # Start-Band (0-basiert)
    start_band = 342
    
    # Prüft ob die Anzahl an Sudokus in den Dateien richtig ist
    correct_counts = [
        9012,  # Band 342 
        8215,  # Band 343
        7261,  # Band 344
        3569,  # Band 345
        7136,  # Band 346
        455,   # Band 347
        2935,  # Band 348
        2990,  # Band 349
        4836,  # Band 350
        2156,  # Band 351
        2141,  # Band 352
        1959,  # Band 353
        4171,  # Band 354
        3376,  # Band 355
        3171,  # Band 356
        3150,  # Band 357
        647,   # Band 358
        1528,  # Band 359
        2484,  # Band 360
        2233,  # Band 361
        1930,  # Band 362
        1353,  # Band 363
        1368,  # Band 364
        1232,  # Band 365
        1667,  # Band 366 
        925,  # Band 367 
        872,  # Band 368
        928,  # Band 369
        808,  # Band 370
        560,  # Band 371
        757,  # Band 372
        451,  # Band 373
        245,  # Band 374 
        333,  # Band 375
        156,  # Band 376
        193,  # Band 377
        161,  # Band 378
        23,   # Band 379
        163,  # Band 380
        154,  # Band 381
        111,  # Band 382
        124,  # Band 383
        87,   # Band 384
        49,   # Band 385
        66,   # Band 386
        125,  # Band 387
        27,   # Band 388
        59,   # Band 389
        19,   # Band 390
        41,   # Band 391
        2,    # Band 392
        16,   # Band 393
        0,    # Band 394
        11,   # Band 395
        0,    # Band 396
        0,    # Band 397
        10,   # Band 398
        0,    # Band 399
        1,    # Band 400
        0,    # Band 401
        0,    # Band 402
        0,    # Band 403
        4,    # Band 404
        0,    # Band 405
        19,   # Band 406
        0,    # Band 407
        0,    # Band 408
        0,    # Band 409
        3,    # Band 410
        0,    # Band 411
        0,    # Band 412
        0,    # Band 413
        0,    # Band 414
        1     # Band 415 (Das letzte, größte Gitter)
    ]
   

    print(f"{'Band':<5} | {'Datei':<25} | {'Gefunden':<10} | {'Soll':<10} | {'Status'}")
    print("-" * 70)

    total_found = 0
    total_expected = 0

    # Wir iterieren solange, wie wir Referenzwerte haben
    for i, expected in enumerate(correct_counts):
        band_idx = start_band + i
        filename = f"solutions_band_{band_idx}.bin"
        
        # Standardwert, falls Datei fehlt
        found = 0
        status = "FEHLT"
        
        if os.path.exists(filename):
            # Größe abfragen
            size = os.path.getsize(filename)
            
            # Berechnung: 41 Bytes pro Grid
            if size % 41 != 0:
                status = "WARNUNG (Größe?)"
            
            found = size // 41
            
            if found == expected:
                status = "OK"
            else:
                diff = found - expected
                status = f"ABWEICHUNG ({diff:+})"
        
        # Spezielles Highlighting für den Problemfall Band 374
        if band_idx == 374 and found != expected:
            status += " <--- PRÜFEN!"

        print(f"{band_idx:<5} | {filename:<25} | {found:<10} | {expected:<10} | {status}")
        
        total_found += found
        total_expected += expected

    print("-" * 70)
    print(f"TOTAL | {'':<25} | {total_found:<10} | {total_expected:<10} |")
    
    if total_found == total_expected:
        print("\n✅ PERFEKT! Alle Dateien entsprechen exakt der Referenz.")
    else:
        print(f"\n⚠️  GESAMT-ABWEICHUNG: {total_found - total_expected:+}")

if __name__ == "__main__":
    check_bin_files()