import sys

def check_hitting_sets(file_path):
    print(f"Processing {file_path}...")
    
    lines = []
    # 1. Try opening as UTF-16 (Fix for 0xff error)
    try:
        with open(file_path, 'r', encoding='utf-16') as f:
            lines = f.readlines()
    except UnicodeError:
        # Fallback to UTF-8 if it wasn't UTF-16
        with open(file_path, 'r', encoding='utf-8', errors='ignore') as f:
            lines = f.readlines()

    seen_puzzles = {}  # Map: Puzzle -> List of ThreadIDs
    total_parsed = 0

    # 2. Parse line by line to handle the log format
    for line in lines:
        line = line.strip()
        # Only process lines that look like data: "Thread: 5 <TAB> 1000..."
        if line.startswith("Thread:"):
            try:
                parts = line.split('\t')
                if len(parts) >= 2:
                    # Extract Thread ID (remove "Thread:" prefix)
                    thread_part = parts[0].replace("Thread:", "").strip()
                    thread_id = int(thread_part)
                    
                    # Extract Puzzle
                    puzzle = parts[1].strip()
                    
                    if puzzle in seen_puzzles:
                        seen_puzzles[puzzle].append(thread_id)
                    else:
                        seen_puzzles[puzzle] = [thread_id]
                    
                    total_parsed += 1
            except ValueError:
                continue # Skip malformed lines

    print(f"Successfully parsed {total_parsed} hitting sets.\n")

    # 3. Check for Duplicates
    duplicates = {k: v for k, v in seen_puzzles.items() if len(v) > 1}

    if not duplicates:
        print("✅ SUCCESS: No duplicates found. Every hitting set is unique.")
    else:
        print(f"⚠️ FOUND {len(duplicates)} DUPLICATE PUZZLES")
        print("-" * 50)
        
        count = 0
        for puzzle, threads in duplicates.items():
            # Check if it's the SAME thread finding it twice (Logic Bug)
            unique_threads = set(threads)
            is_same_thread = len(unique_threads) < len(threads)
            
            status = "❌ LOGIC ERROR (Same Thread)" if is_same_thread else "⚠️ Race Condition (Different Threads)"
            
            print(f"Puzzle: {puzzle[:15]}... | Found by threads: {threads} | {status}")
            
            count += 1
            if count >= 10:
                print(f"... and {len(duplicates) - 10} more.")
                break

if __name__ == "__main__":
    check_hitting_sets("Hitting_Sets.txt")