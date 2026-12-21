#!/usr/bin/env python3
"""Count the bytes of a flash image file that differ from the erased value 0xff."""
import sys

data = open(sys.argv[1], "rb").read()
print(sum(1 for b in data if b != 0xFF), "of", len(data), "bytes programmed")
