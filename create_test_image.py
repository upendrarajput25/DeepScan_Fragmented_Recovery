import struct
import os

BLOCK_SIZE = 512
TOTAL_BLOCKS = 1000

def create_image(filename):
    with open(filename, 'wb') as f:
        # Fill with zeros first
        f.write(b'\x00' * (TOTAL_BLOCKS * BLOCK_SIZE))
        
        # 1. Contiguous JPG at block 10
        f.seek(10 * BLOCK_SIZE)
        f.write(b'\xFF\xD8\xFF\xE0') # header
        f.write(b'AAAA') 
        # footer in next block
        f.seek(11 * BLOCK_SIZE + 50)
        f.write(b'\xFF\xD9') 
        
        # 2. Contiguous PNG at block 20
        f.seek(20 * BLOCK_SIZE)
        f.write(b'\x89\x50\x4E\x47\x0D\x0A\x1A\x0A')
        f.seek(21 * BLOCK_SIZE)
        f.write(b'\x49\x45\x4E\x44\xAE\x42\x60\x82') # IEND
        
        # 3. Fragmented ZIP: Header at 30, Footer at 50, intermediate data at 32
        f.seek(30 * BLOCK_SIZE)
        f.write(b'\x50\x4B\x03\x04') # Header
        f.seek(50 * BLOCK_SIZE)
        f.write(b'\x50\x4B\x05\x06') # Footer

if __name__ == '__main__':
    create_image('dummy.img')
    print("Created dummy.img")
