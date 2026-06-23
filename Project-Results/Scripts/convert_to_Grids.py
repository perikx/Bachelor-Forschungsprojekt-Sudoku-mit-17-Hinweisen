import struct
import sys

def pack_grid(grid_str):
    """
    Converts an 81-char string of digits ('1'-'9') into 41 bytes of binary data.
    Format: 4 bits per cell.
    Cells 0 and 1 -> Byte 0
    Cells 2 and 3 -> Byte 1
    ...
    Cell 80       -> Byte 40 (High nibble), Low nibble 0
    """
    if len(grid_str) != 81:
        raise ValueError(f"Grid string length is {len(grid_str)}, expected 81.")

    packed_data = bytearray()
    
    # Process pairs of digits
    for i in range(0, 80, 2):
        # Parse two digits
        d1 = int(grid_str[i])
        d2 = int(grid_str[i+1])
        
        # Combine into one byte (d1 is high nibble, d2 is low nibble)
        byte_val = (d1 << 4) | d2
        packed_data.append(byte_val)
    
    # Handle the 81st digit (Cell 80)
    last_digit = int(grid_str[80])
    last_byte = (last_digit << 4) # Low nibble padding is 0
    packed_data.append(last_byte)
    
    return packed_data

def main():
    input_filename = "17_Clue_Puzzles_solutions.txt"
    output_filename = "solutions_band_-1.bin"
    
    count = 0
    
    try:
        with open(input_filename, "r") as f_in, open(output_filename, "wb") as f_out:
            print(f"Reading from {input_filename}...")
            
            for line in f_in:
                line = line.strip()
                if not line: 
                    continue
                
                # Basic validation: check if line is likely a grid
                if len(line) == 81 and line.isdigit():
                    packed_bytes = pack_grid(line)
                    f_out.write(packed_bytes)
                    count += 1
                else:
                    print(f"Skipping invalid line: {line[:10]}...")

        print(f"Successfully converted {count} puzzles.")
        print(f"Output saved to {output_filename} (Total size: {count * 41} bytes).")
        
    except FileNotFoundError:
        print(f"Error: Could not find input file '{input_filename}'")

if __name__ == "__main__":
    main()