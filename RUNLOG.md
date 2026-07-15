# Plivo Systems Assignment - Run Log

| Run | Profile | Delay (ms) | Miss % | Overhead | Notes / Changes |
|---|---|---|---|---|---|
| 1 | A.json | 80 | 0.27% | 1.96x | Initial test with Modulo 15 FEC Piggybacking and `std::condition_variable` jitter buffer. Passed cleanly. |
| 2 | B.json | 80 | 2.60% | 1.96x | Failed. Profile B exhibits much higher jitter. Miss rate exceeded the strict 1.00% cap. |
| 3 | B.json | 150 | 0.67% | 1.96x | Increased delay massively to test if drops were permanent burst-drops or jitter-induced. Passed, validating the core FEC logic. |
| 4 | B.json | 115 | 0.67% | 1.96x | Binary search downward to find the absolute minimum delay score. Passed. |
| 5 | B.json | 95 | 1.07% | 1.96x | Binary search downward. Failed by exactly 1 packet over the threshold (16 misses). The absolute floor is just above this. |
| 6 | B.json | 100 | 0.67% | 1.96x | Testing upper boundary of the remaining window. Passed easily. |
| 7 | B.json | 96 | 1.00% | 1.96x | Locked in delay for Profile B. Hit the exact 1.00% cap (15 misses / 1500). Absolute minimum valid delay achieved. |
| 8 | A.json | 96 | 0.27% | 1.96x | **Final Confirmation:** Verified Profile A remains completely stable at the locked 96ms delay. |