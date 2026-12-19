# Cursor lookahead

Given an unchanged cursor, inspect the scalar following its current scalar. At EOF or malformed UTF-8 in either scalar return zero, without moving the cursor. Exercise valid multibyte, empty, single-scalar and invalid sequences directly at the private cursor boundary.
