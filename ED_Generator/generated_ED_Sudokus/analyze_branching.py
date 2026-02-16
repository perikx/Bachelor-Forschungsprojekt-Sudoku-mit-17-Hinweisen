import re
import sys
import os

def analyze_branching_log(filename):
    """
    Parses a specific log format to calculate branching overhead.
    Format: "Thread <id> number of branches <count> Time elapsed branching set up: <duration> nanoseconds"
    """
    
    # 1. Regex to capture the three key numbers
    # Group 1: Thread ID
    # Group 2: Branch Count (Cumulative for that thread)
    # Group 3: Duration (in nanoseconds) for that specific branch setup
    log_pattern = re.compile(r"Thread (\d+).*number of branches (\d+).*Time elapsed branching set up: (\d+) nanoseconds")

    # Storage
    thread_stats = {}  # { thread_id: {'max_branches': 0, 'durations': [], 'count': 0} }
    total_setup_time_ns = 0
    total_samples = 0

    print(f"--- Analyzing: {filename} ---")

    try:
        with open(filename, 'r', encoding='utf-16') as f:
            for line in f:
                match = log_pattern.search(line)
                if match:
                    t_id = int(match.group(1))
                    b_num = int(match.group(2))
                    duration = int(match.group(3))

                    if t_id not in thread_stats:
                        thread_stats[t_id] = {'max_branches': 0, 'durations': []}

                    # Update Thread Stats
                    # We track max_branches because 'branch' is cumulative per thread
                    if b_num > thread_stats[t_id]['max_branches']:
                        thread_stats[t_id]['max_branches'] = b_num
                    
                    # Store duration for averaging
                    thread_stats[t_id]['durations'].append(duration)
                    
                    # Global accumulator
                    total_setup_time_ns += duration
                    total_samples += 1

    except FileNotFoundError:
        print(f"Error: File '{filename}' not found.")
        return

    if total_samples == 0:
        print("No matching log lines found. Check format.")
        return

    # --- CALCULATIONS ---

    grand_total_branches = 0
    grand_total_duration_sum = 0
    all_durations = []

    print(f"\n{'Thread ID':<10} | {'Max Branches':<15} | {'Avg Setup (ns)':<15} | {'Min (ns)':<10} | {'Max (ns)':<10}")
    print("-" * 75)

    for t_id, stats in sorted(thread_stats.items()):
        grand_total_branches += stats['max_branches']
        
        avg_dur = sum(stats['durations']) / len(stats['durations'])
        min_dur = min(stats['durations'])
        max_dur = max(stats['durations'])
        
        all_durations.extend(stats['durations'])
        
        print(f"{t_id:<10} | {stats['max_branches']:<15,} | {avg_dur:<15.2f} | {min_dur:<10} | {max_dur:<10}")

    # Global Statistics
    global_avg_setup = sum(all_durations) / len(all_durations)
    
    estimated_total_setup_ns = grand_total_branches * global_avg_setup
    estimated_total_setup_s = estimated_total_setup_ns / 1_000_000_000

    print("-" * 75)
    print(f"\n--- FINAL RESULTS ---")
    print(f"Total Branches Processed (All Threads): {grand_total_branches:,}")
    print(f"Global Average Setup Time:              {global_avg_setup:.2f} ns")
    print(f"Estimated Total CPU Time on Setup:      {estimated_total_setup_s:.4f} seconds")

    runtime_wall_seconds = 60
    num_threads = len(thread_stats)
    total_cpu_available = runtime_wall_seconds * num_threads
    
    if total_cpu_available > 0:
        percent_overhead = (estimated_total_setup_s / total_cpu_available) * 100
        print(f"\n--- IMPACT ANALYSIS (Assuming {runtime_wall_seconds}s wall time) ---")
        print(f"Total CPU Time Available ({num_threads} threads): {total_cpu_available} seconds")
        print(f"Percentage of CPU Time spent on Setup:   {percent_overhead:.2f}%")

if __name__ == "__main__":
    # Change filename here or pass as argument
    target_file = "branching_time_with_branch_.txt" 
    
    if len(sys.argv) > 1:
        target_file = sys.argv[1]
        
    analyze_branching_log(target_file)