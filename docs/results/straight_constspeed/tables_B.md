# Straight corridors, mode B, as designed (constant-speed models 0.120 m/s, NNs learned speed): full tables (25 ms control tick)

Every cell: 3 seeds x 10 runs x 2 tracks (forward + reversed) = 60 runs. Centring, heading, speed and settle use only the runs that did NOT crash. Definitions: `tools/straight/straight_report.py` and the README.

## 1. Crash % (± std between the 3 seeds)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 0x | 8.3 ± 2.4 | 56.7 ± 12.5 | 55.0 ± 14.1 | 18.3 ± 6.2 | 15.0 ± 7.1 |
| NN-map | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 10.0 ± 4.1 | 16.7 ± 6.2 | 5.0 ± 0.0 |
| PID | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 1x | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 1x | 23.3 ± 6.2 | 50.0 ± 8.2 | 53.3 ± 18.4 | 21.7 ± 2.4 | 16.7 ± 12.5 |
| NN-map | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 15.0 ± 4.1 | 18.3 ± 4.7 | 6.7 ± 2.4 |
| PID | perfect | 2x | 23.3 ± 8.5 | 3.3 ± 4.7 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 2x | 21.7 ± 10.3 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 2x | 26.7 ± 4.7 | 13.3 ± 4.7 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | perfect | 2x | 21.7 ± 10.3 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 2x | 26.7 ± 10.3 | 3.3 ± 4.7 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 2x | 38.3 ± 8.5 | 41.7 ± 13.1 | 51.7 ± 4.7 | 23.3 ± 4.7 | 20.0 ± 7.1 |
| NN-map | perfect | 2x | 23.3 ± 4.7 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 2x | 25.0 ± 7.1 | 1.7 ± 2.4 | 15.0 ± 8.2 | 21.7 ± 8.5 | 11.7 ± 2.4 |
| PID | errors | 0x | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit | errors | 0x | 16.7 ± 8.5 | 0.0 ± 0.0 | 0.0 ± 0.0 | 8.3 ± 4.7 | 0.0 ± 0.0 |
| LineFit-Hough | errors | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | errors | 0x | 50.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 5.0 ± 4.1 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 0x | 5.0 ± 4.1 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | errors | 0x | 11.7 ± 6.2 | 58.3 ± 9.4 | 63.3 ± 9.4 | 41.7 ± 6.2 | 75.0 ± 8.2 |
| NN-map | errors | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| NN-map wide | errors | 0x | 50.0 ± 0.0 | 0.0 ± 0.0 | 8.3 ± 6.2 | 21.7 ± 4.7 | 35.0 ± 8.2 |
| PID | errors | 1x | 81.7 ± 8.5 | 40.0 ± 4.1 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | errors | 1x | 88.3 ± 9.4 | 21.7 ± 2.4 | 0.0 ± 0.0 | 16.7 ± 2.4 | 1.7 ± 2.4 |
| LineFit-Hough | errors | 1x | 90.0 ± 4.1 | 28.3 ± 12.5 | 0.0 ± 0.0 | 1.7 ± 2.4 | 3.3 ± 2.4 |
| LineFit-RANSAC | errors | 1x | 91.7 ± 8.5 | 26.7 ± 8.5 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 1x | 90.0 ± 4.1 | 26.7 ± 4.7 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | errors | 1x | 86.7 ± 4.7 | 65.0 ± 10.8 | 65.0 ± 10.8 | 36.7 ± 2.4 | 66.7 ± 4.7 |
| NN-map | errors | 1x | 76.7 ± 8.5 | 31.7 ± 4.7 | 3.3 ± 4.7 | 3.3 ± 2.4 | 3.3 ± 4.7 |
| NN-map wide | errors | 1x | 83.3 ± 2.4 | 26.7 ± 6.2 | 8.3 ± 8.5 | 26.7 ± 8.5 | 38.3 ± 4.7 |
| PID | errors | 2x | 100.0 ± 0.0 | 88.3 ± 2.4 | 11.7 ± 10.3 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit | errors | 2x | 100.0 ± 0.0 | 86.7 ± 6.2 | 8.3 ± 6.2 | 13.3 ± 4.7 | 3.3 ± 2.4 |
| LineFit-Hough | errors | 2x | 100.0 ± 0.0 | 93.3 ± 2.4 | 15.0 ± 4.1 | 3.3 ± 4.7 | 5.0 ± 4.1 |
| LineFit-RANSAC | errors | 2x | 100.0 ± 0.0 | 86.7 ± 2.4 | 11.7 ± 2.4 | 8.3 ± 4.7 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 2x | 100.0 ± 0.0 | 81.7 ± 2.4 | 16.7 ± 9.4 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| NN-LineFit | errors | 2x | 100.0 ± 0.0 | 96.7 ± 2.4 | 65.0 ± 4.1 | 55.0 ± 12.2 | 71.7 ± 9.4 |
| NN-map | errors | 2x | 100.0 ± 0.0 | 83.3 ± 6.2 | 18.3 ± 18.9 | 1.7 ± 2.4 | 3.3 ± 4.7 |
| NN-map wide | errors | 2x | 100.0 ± 0.0 | 80.0 ± 8.2 | 25.0 ± 4.1 | 46.7 ± 2.4 | 43.3 ± 12.5 |

## 2a. Centring: mean |distance from the centre line|, mm (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 1.2 | 1.4 | 1.6 | 2.0 | 3.3 |
| LineFit | perfect | 0x | 1.2 | 1.3 | 1.8 | 2.4 | 3.7 |
| LineFit-Hough | perfect | 0x | 1.2 | 1.3 | 1.8 | 2.4 | 3.7 |
| LineFit-RANSAC | perfect | 0x | 1.4 | 1.5 | 1.8 | 2.2 | 3.1 |
| NN 5-8-2 | perfect | 0x | 1.7 | 1.6 | 3.7 | 7.0 | 13.9 |
| NN-LineFit | perfect | 0x | 0.9 | 1.0 | 1.6 | 37.6 | 86.9 |
| NN-map | perfect | 0x | 0.6 | 0.7 | 0.9 | 1.1 | 12.0 |
| NN-map wide | perfect | 0x | 0.6 | 0.8 | 1.7 | 15.4 | 76.2 |
| PID | perfect | 1x | 4.8 | 4.9 | 5.0 | 5.4 | 6.4 |
| LineFit | perfect | 1x | 4.7 | 4.7 | 4.8 | 5.5 | 6.7 |
| LineFit-Hough | perfect | 1x | 4.7 | 4.7 | 4.8 | 5.4 | 6.7 |
| LineFit-RANSAC | perfect | 1x | 4.9 | 5.0 | 5.1 | 5.6 | 6.4 |
| NN 5-8-2 | perfect | 1x | 5.3 | 5.7 | 6.5 | 9.3 | 17.1 |
| NN-LineFit | perfect | 1x | 5.3 | 5.7 | 13.2 | 36.9 | 74.3 |
| NN-map | perfect | 1x | 4.8 | 4.8 | 4.7 | 5.2 | 17.6 |
| NN-map wide | perfect | 1x | 4.7 | 4.9 | 5.4 | 17.9 | 77.5 |
| PID | perfect | 2x | 9.6 | 9.8 | 9.4 | 9.8 | 10.7 |
| LineFit | perfect | 2x | 9.2 | 9.2 | 8.9 | 9.6 | 10.8 |
| LineFit-Hough | perfect | 2x | 9.7 | 9.5 | 8.9 | 9.6 | 10.8 |
| LineFit-RANSAC | perfect | 2x | 9.6 | 9.7 | 9.4 | 9.8 | 10.9 |
| NN 5-8-2 | perfect | 2x | 9.7 | 10.4 | 10.9 | 13.0 | 21.1 |
| NN-LineFit | perfect | 2x | 10.3 | 10.9 | 22.6 | 33.9 | 67.0 |
| NN-map | perfect | 2x | 9.7 | 9.8 | 9.2 | 10.0 | 22.9 |
| NN-map wide | perfect | 2x | 9.4 | 9.8 | 10.6 | 22.8 | 82.3 |
| PID | errors | 0x | 1.5 | 2.2 | 2.6 | 3.8 | 5.3 |
| LineFit | errors | 0x | 1.7 | 2.4 | 3.6 | 4.9 | 5.9 |
| LineFit-Hough | errors | 0x | 1.6 | 2.2 | 2.7 | 3.9 | 5.4 |
| LineFit-RANSAC | errors | 0x | 1.8 | 2.3 | 3.0 | 4.2 | 5.2 |
| NN 5-8-2 | errors | 0x | 2.1 | 2.8 | 4.4 | 6.8 | 13.9 |
| NN-LineFit | errors | 0x | 1.5 | 1.9 | 2.5 | 35.0 | 90.4 |
| NN-map | errors | 0x | 1.2 | 1.7 | 1.8 | 2.6 | 9.8 |
| NN-map wide | errors | 0x | 1.4 | 1.8 | 2.3 | 15.6 | 74.8 |
| PID | errors | 1x | 4.6 | 4.7 | 4.9 | 5.9 | 7.4 |
| LineFit | errors | 1x | 3.8 | 5.1 | 5.3 | 6.2 | 8.1 |
| LineFit-Hough | errors | 1x | 4.2 | 4.8 | 4.8 | 5.8 | 7.5 |
| LineFit-RANSAC | errors | 1x | 4.2 | 5.0 | 5.1 | 6.1 | 7.5 |
| NN 5-8-2 | errors | 1x | 4.5 | 5.5 | 7.0 | 9.5 | 15.2 |
| NN-LineFit | errors | 1x | 4.5 | 5.0 | 8.3 | 34.6 | 82.5 |
| NN-map | errors | 1x | 4.3 | 4.7 | 4.6 | 5.7 | 14.4 |
| NN-map wide | errors | 1x | 4.5 | 4.8 | 5.4 | 17.6 | 77.2 |
| PID | errors | 2x | - | 7.2 | 8.7 | 9.8 | 11.1 |
| LineFit | errors | 2x | - | 8.5 | 8.6 | 9.3 | 11.5 |
| LineFit-Hough | errors | 2x | - | 8.2 | 8.3 | 9.2 | 11.1 |
| LineFit-RANSAC | errors | 2x | - | 8.5 | 8.9 | 9.9 | 11.5 |
| NN 5-8-2 | errors | 2x | - | 8.5 | 11.1 | 14.1 | 18.7 |
| NN-LineFit | errors | 2x | - | 9.1 | 16.0 | 32.5 | 76.1 |
| NN-map | errors | 2x | - | 7.3 | 8.8 | 10.6 | 21.5 |
| NN-map wide | errors | 2x | - | 8.8 | 10.4 | 24.9 | 79.8 |

## 2b. Centring: RMS distance from the centre line, mm (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 1.4 | 1.7 | 2.8 | 4.8 | 9.8 |
| LineFit | perfect | 0x | 1.4 | 1.7 | 3.2 | 5.3 | 9.8 |
| LineFit-Hough | perfect | 0x | 1.4 | 1.7 | 3.2 | 5.3 | 9.8 |
| LineFit-RANSAC | perfect | 0x | 1.7 | 2.0 | 3.1 | 4.7 | 8.7 |
| NN 5-8-2 | perfect | 0x | 2.0 | 2.2 | 4.6 | 8.6 | 16.7 |
| NN-LineFit | perfect | 0x | 1.4 | 1.8 | 3.9 | 43.3 | 97.4 |
| NN-map | perfect | 0x | 0.9 | 1.2 | 2.4 | 4.3 | 29.8 |
| NN-map wide | perfect | 0x | 0.9 | 1.3 | 3.7 | 16.6 | 77.2 |
| PID | perfect | 1x | 5.9 | 6.0 | 6.2 | 7.4 | 11.3 |
| LineFit | perfect | 1x | 5.7 | 5.7 | 6.2 | 7.6 | 11.3 |
| LineFit-Hough | perfect | 1x | 5.6 | 5.6 | 6.1 | 7.6 | 11.3 |
| LineFit-RANSAC | perfect | 1x | 6.0 | 6.1 | 6.5 | 7.5 | 10.5 |
| NN 5-8-2 | perfect | 1x | 6.8 | 7.3 | 8.3 | 11.4 | 20.1 |
| NN-LineFit | perfect | 1x | 6.5 | 7.2 | 19.6 | 42.6 | 86.5 |
| NN-map | perfect | 1x | 5.8 | 5.9 | 6.0 | 7.2 | 31.9 |
| NN-map wide | perfect | 1x | 5.8 | 6.0 | 7.2 | 20.7 | 79.1 |
| PID | perfect | 2x | 11.7 | 12.0 | 11.6 | 12.3 | 14.8 |
| LineFit | perfect | 2x | 11.1 | 11.1 | 11.1 | 12.2 | 14.8 |
| LineFit-Hough | perfect | 2x | 11.5 | 11.4 | 11.1 | 12.1 | 14.8 |
| LineFit-RANSAC | perfect | 2x | 11.6 | 11.8 | 11.6 | 12.4 | 14.6 |
| NN 5-8-2 | perfect | 2x | 12.0 | 12.9 | 13.8 | 16.6 | 24.9 |
| NN-LineFit | perfect | 2x | 12.4 | 13.9 | 28.8 | 39.6 | 80.3 |
| NN-map | perfect | 2x | 11.7 | 11.8 | 11.4 | 12.9 | 34.0 |
| NN-map wide | perfect | 2x | 11.4 | 12.0 | 13.6 | 28.1 | 85.4 |
| PID | errors | 0x | 1.9 | 3.1 | 3.9 | 5.9 | 11.0 |
| LineFit | errors | 0x | 2.2 | 3.3 | 5.2 | 7.7 | 10.8 |
| LineFit-Hough | errors | 0x | 1.9 | 2.9 | 4.2 | 6.8 | 10.6 |
| LineFit-RANSAC | errors | 0x | 2.3 | 3.1 | 4.4 | 7.0 | 9.9 |
| NN 5-8-2 | errors | 0x | 2.6 | 3.5 | 5.4 | 8.4 | 16.7 |
| NN-LineFit | errors | 0x | 2.0 | 2.7 | 4.1 | 41.6 | 94.6 |
| NN-map | errors | 0x | 1.7 | 2.4 | 3.3 | 4.8 | 22.4 |
| NN-map wide | errors | 0x | 2.0 | 2.6 | 3.9 | 17.2 | 76.3 |
| PID | errors | 1x | 5.7 | 5.9 | 6.4 | 8.1 | 12.1 |
| LineFit | errors | 1x | 4.8 | 6.3 | 6.9 | 8.6 | 12.6 |
| LineFit-Hough | errors | 1x | 5.2 | 5.9 | 6.3 | 8.4 | 12.0 |
| LineFit-RANSAC | errors | 1x | 5.3 | 6.2 | 6.6 | 8.5 | 11.4 |
| NN 5-8-2 | errors | 1x | 5.6 | 6.9 | 8.7 | 11.8 | 18.6 |
| NN-LineFit | errors | 1x | 5.7 | 6.2 | 11.7 | 38.9 | 89.1 |
| NN-map | errors | 1x | 5.4 | 5.8 | 6.0 | 7.8 | 23.0 |
| NN-map wide | errors | 1x | 5.6 | 6.0 | 7.1 | 21.1 | 78.9 |
| PID | errors | 2x | - | 8.7 | 11.0 | 12.5 | 15.5 |
| LineFit | errors | 2x | - | 10.3 | 10.7 | 12.0 | 15.9 |
| LineFit-Hough | errors | 2x | - | 9.8 | 10.5 | 12.0 | 15.3 |
| LineFit-RANSAC | errors | 2x | - | 10.4 | 11.1 | 12.8 | 15.5 |
| NN 5-8-2 | errors | 2x | - | 10.4 | 13.9 | 17.5 | 22.9 |
| NN-LineFit | errors | 2x | - | 11.3 | 20.4 | 37.6 | 84.0 |
| NN-map | errors | 2x | - | 9.3 | 11.3 | 13.7 | 30.5 |
| NN-map wide | errors | 2x | - | 11.3 | 13.3 | 30.4 | 82.5 |

## 3. Heading wobble: RMS heading error vs the corridor direction, deg (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.5 | 1.0 | 2.0 | 2.2 | 2.5 |
| LineFit | perfect | 0x | 0.4 | 0.7 | 1.5 | 1.7 | 2.1 |
| LineFit-Hough | perfect | 0x | 0.4 | 0.7 | 1.5 | 1.7 | 2.1 |
| LineFit-RANSAC | perfect | 0x | 0.4 | 0.8 | 1.5 | 1.8 | 2.3 |
| NN 5-8-2 | perfect | 0x | 0.5 | 0.9 | 2.1 | 2.5 | 3.1 |
| NN-LineFit | perfect | 0x | 0.7 | 1.3 | 2.7 | 4.2 | 4.1 |
| NN-map | perfect | 0x | 0.4 | 0.9 | 1.8 | 2.4 | 3.5 |
| NN-map wide | perfect | 0x | 0.4 | 0.9 | 2.7 | 4.2 | 4.8 |
| PID | perfect | 1x | 0.6 | 1.1 | 2.0 | 2.2 | 2.5 |
| LineFit | perfect | 1x | 0.5 | 0.8 | 1.5 | 1.7 | 2.1 |
| LineFit-Hough | perfect | 1x | 0.5 | 0.8 | 1.5 | 1.7 | 2.1 |
| LineFit-RANSAC | perfect | 1x | 0.5 | 0.8 | 1.5 | 1.8 | 2.3 |
| NN 5-8-2 | perfect | 1x | 0.6 | 1.0 | 2.1 | 2.5 | 3.1 |
| NN-LineFit | perfect | 1x | 0.7 | 1.5 | 2.8 | 3.8 | 4.1 |
| NN-map | perfect | 1x | 0.6 | 1.0 | 1.9 | 2.5 | 3.5 |
| NN-map wide | perfect | 1x | 0.6 | 1.0 | 2.9 | 4.3 | 5.3 |
| PID | perfect | 2x | 0.8 | 1.2 | 2.1 | 2.3 | 2.6 |
| LineFit | perfect | 2x | 0.6 | 0.9 | 1.6 | 1.7 | 2.1 |
| LineFit-Hough | perfect | 2x | 0.7 | 1.0 | 1.7 | 1.7 | 2.1 |
| LineFit-RANSAC | perfect | 2x | 0.7 | 0.9 | 1.7 | 1.8 | 2.3 |
| NN 5-8-2 | perfect | 2x | 0.8 | 1.1 | 2.2 | 2.5 | 3.0 |
| NN-LineFit | perfect | 2x | 0.8 | 1.5 | 3.2 | 3.6 | 4.3 |
| NN-map | perfect | 2x | 0.9 | 1.2 | 2.2 | 2.6 | 3.8 |
| NN-map wide | perfect | 2x | 0.9 | 1.3 | 3.2 | 4.3 | 5.3 |
| PID | errors | 0x | 1.0 | 1.7 | 2.4 | 2.7 | 3.2 |
| LineFit | errors | 0x | 1.1 | 1.7 | 2.2 | 2.7 | 3.2 |
| LineFit-Hough | errors | 0x | 0.9 | 1.4 | 1.9 | 2.2 | 2.9 |
| LineFit-RANSAC | errors | 0x | 0.9 | 1.4 | 2.0 | 2.4 | 3.1 |
| NN 5-8-2 | errors | 0x | 1.1 | 1.6 | 2.5 | 2.7 | 3.6 |
| NN-LineFit | errors | 0x | 1.2 | 1.5 | 2.5 | 4.0 | 5.8 |
| NN-map | errors | 0x | 1.0 | 1.4 | 2.1 | 2.7 | 4.0 |
| NN-map wide | errors | 0x | 1.2 | 1.4 | 2.7 | 4.4 | 6.5 |
| PID | errors | 1x | 1.4 | 1.9 | 2.6 | 2.9 | 3.2 |
| LineFit | errors | 1x | 1.6 | 2.1 | 2.4 | 2.7 | 3.4 |
| LineFit-Hough | errors | 1x | 1.3 | 1.8 | 2.1 | 2.4 | 3.0 |
| LineFit-RANSAC | errors | 1x | 1.4 | 1.8 | 2.2 | 2.5 | 3.2 |
| NN 5-8-2 | errors | 1x | 1.5 | 2.0 | 2.7 | 2.9 | 3.6 |
| NN-LineFit | errors | 1x | 1.5 | 1.9 | 2.9 | 4.4 | 5.6 |
| NN-map | errors | 1x | 1.4 | 1.8 | 2.4 | 3.0 | 4.4 |
| NN-map wide | errors | 1x | 1.4 | 1.8 | 3.0 | 4.9 | 6.5 |
| PID | errors | 2x | - | 2.5 | 3.0 | 3.2 | 3.4 |
| LineFit | errors | 2x | - | 2.6 | 2.9 | 3.1 | 3.4 |
| LineFit-Hough | errors | 2x | - | 2.4 | 2.7 | 2.9 | 3.2 |
| LineFit-RANSAC | errors | 2x | - | 2.5 | 2.7 | 3.0 | 3.4 |
| NN 5-8-2 | errors | 2x | - | 2.7 | 3.2 | 3.4 | 3.7 |
| NN-LineFit | errors | 2x | - | 2.5 | 3.6 | 4.7 | 6.4 |
| NN-map | errors | 2x | - | 2.4 | 3.1 | 3.6 | 4.9 |
| NN-map wide | errors | 2x | - | 2.6 | 3.7 | 5.5 | 6.6 |

## 4. Mean forward speed, m/s (distance along the corridor / time, non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.120 | 0.120 | 0.120 | 0.120 | 0.120 |
| LineFit | perfect | 0x | 0.120 | 0.120 | 0.120 | 0.120 | 0.120 |
| LineFit-Hough | perfect | 0x | 0.120 | 0.120 | 0.120 | 0.120 | 0.120 |
| LineFit-RANSAC | perfect | 0x | 0.120 | 0.120 | 0.120 | 0.120 | 0.120 |
| NN 5-8-2 | perfect | 0x | 0.151 | 0.151 | 0.152 | 0.152 | 0.152 |
| NN-LineFit | perfect | 0x | 0.151 | 0.151 | 0.149 | 0.148 | 0.148 |
| NN-map | perfect | 0x | 0.152 | 0.152 | 0.151 | 0.148 | 0.146 |
| NN-map wide | perfect | 0x | 0.153 | 0.152 | 0.150 | 0.145 | 0.146 |
| PID | perfect | 1x | 0.120 | 0.120 | 0.121 | 0.121 | 0.120 |
| LineFit | perfect | 1x | 0.120 | 0.120 | 0.121 | 0.121 | 0.120 |
| LineFit-Hough | perfect | 1x | 0.120 | 0.120 | 0.121 | 0.121 | 0.120 |
| LineFit-RANSAC | perfect | 1x | 0.120 | 0.120 | 0.121 | 0.121 | 0.120 |
| NN 5-8-2 | perfect | 1x | 0.149 | 0.150 | 0.151 | 0.151 | 0.150 |
| NN-LineFit | perfect | 1x | 0.149 | 0.148 | 0.148 | 0.147 | 0.147 |
| NN-map | perfect | 1x | 0.150 | 0.150 | 0.149 | 0.146 | 0.144 |
| NN-map wide | perfect | 1x | 0.150 | 0.150 | 0.149 | 0.145 | 0.142 |
| PID | perfect | 2x | 0.118 | 0.119 | 0.120 | 0.120 | 0.118 |
| LineFit | perfect | 2x | 0.120 | 0.120 | 0.121 | 0.121 | 0.119 |
| LineFit-Hough | perfect | 2x | 0.120 | 0.120 | 0.121 | 0.121 | 0.119 |
| LineFit-RANSAC | perfect | 2x | 0.120 | 0.120 | 0.121 | 0.121 | 0.119 |
| NN 5-8-2 | perfect | 2x | 0.144 | 0.146 | 0.148 | 0.148 | 0.146 |
| NN-LineFit | perfect | 2x | 0.144 | 0.144 | 0.145 | 0.145 | 0.142 |
| NN-map | perfect | 2x | 0.144 | 0.145 | 0.145 | 0.142 | 0.139 |
| NN-map wide | perfect | 2x | 0.144 | 0.145 | 0.146 | 0.143 | 0.139 |
| PID | errors | 0x | 0.120 | 0.120 | 0.120 | 0.120 | 0.120 |
| LineFit | errors | 0x | 0.120 | 0.120 | 0.120 | 0.120 | 0.120 |
| LineFit-Hough | errors | 0x | 0.120 | 0.120 | 0.120 | 0.120 | 0.120 |
| LineFit-RANSAC | errors | 0x | 0.120 | 0.120 | 0.120 | 0.120 | 0.120 |
| NN 5-8-2 | errors | 0x | 0.149 | 0.150 | 0.151 | 0.152 | 0.151 |
| NN-LineFit | errors | 0x | 0.150 | 0.150 | 0.149 | 0.147 | 0.145 |
| NN-map | errors | 0x | 0.151 | 0.151 | 0.150 | 0.146 | 0.145 |
| NN-map wide | errors | 0x | 0.151 | 0.151 | 0.149 | 0.145 | 0.143 |
| PID | errors | 1x | 0.119 | 0.119 | 0.119 | 0.119 | 0.119 |
| LineFit | errors | 1x | 0.120 | 0.120 | 0.119 | 0.119 | 0.119 |
| LineFit-Hough | errors | 1x | 0.119 | 0.120 | 0.119 | 0.119 | 0.120 |
| LineFit-RANSAC | errors | 1x | 0.119 | 0.120 | 0.119 | 0.119 | 0.120 |
| NN 5-8-2 | errors | 1x | 0.146 | 0.148 | 0.148 | 0.149 | 0.149 |
| NN-LineFit | errors | 1x | 0.147 | 0.145 | 0.146 | 0.144 | 0.144 |
| NN-map | errors | 1x | 0.146 | 0.146 | 0.145 | 0.142 | 0.143 |
| NN-map wide | errors | 1x | 0.146 | 0.147 | 0.146 | 0.142 | 0.140 |
| PID | errors | 2x | - | 0.115 | 0.116 | 0.116 | 0.118 |
| LineFit | errors | 2x | - | 0.118 | 0.118 | 0.118 | 0.119 |
| LineFit-Hough | errors | 2x | - | 0.118 | 0.118 | 0.118 | 0.119 |
| LineFit-RANSAC | errors | 2x | - | 0.119 | 0.118 | 0.118 | 0.119 |
| NN 5-8-2 | errors | 2x | - | 0.141 | 0.144 | 0.144 | 0.146 |
| NN-LineFit | errors | 2x | - | 0.140 | 0.138 | 0.140 | 0.142 |
| NN-map | errors | 2x | - | 0.133 | 0.138 | 0.135 | 0.139 |
| NN-map wide | errors | 2x | - | 0.138 | 0.140 | 0.136 | 0.137 |

## 5. Time to settle, s: median (in brackets: % of non-crashed runs that settled at all)

Settled = |distance from centre| <= 10 mm, held for 1 s. 'never' = more than half of the runs never settled.

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 2.0 (100 %) | 3.6 (100 %) |
| LineFit | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.8 (100 %) | 2.7 (100 %) | 4.4 (100 %) |
| LineFit-Hough | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.8 (100 %) | 2.6 (100 %) | 4.4 (100 %) |
| LineFit-RANSAC | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.8 (100 %) | 1.7 (100 %) | 3.1 (100 %) |
| NN 5-8-2 | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 1.3 (93 %) | 3.0 (92 %) |
| NN-LineFit | perfect | 0x | 0.0 (100 %) | 0.3 (100 %) | 1.9 (100 %) | never (31 %) | never (22 %) |
| NN-map | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 1.2 (100 %) | 3.5 (92 %) |
| NN-map wide | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 2.4 (100 %) | never (18 %) | never (2 %) |
| PID | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 1.9 (98 %) | 4.1 (97 %) |
| LineFit | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.8 (100 %) | 2.4 (98 %) | 5.3 (98 %) |
| LineFit-Hough | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.8 (100 %) | 2.3 (98 %) | 5.2 (97 %) |
| LineFit-RANSAC | perfect | 1x | 0.0 (100 %) | 0.1 (98 %) | 0.7 (100 %) | 1.8 (97 %) | 3.3 (95 %) |
| NN 5-8-2 | perfect | 1x | 0.0 (98 %) | 0.1 (100 %) | 0.6 (93 %) | 1.5 (88 %) | 2.8 (82 %) |
| NN-LineFit | perfect | 1x | 0.0 (100 %) | 0.9 (97 %) | 2.1 (82 %) | never (40 %) | never (34 %) |
| NN-map | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 1.2 (97 %) | 3.8 (85 %) |
| NN-map wide | perfect | 1x | 0.0 (100 %) | 0.1 (98 %) | 2.4 (98 %) | never (47 %) | never (0 %) |
| PID | perfect | 2x | 0.0 (100 %) | 0.1 (100 %) | 0.8 (92 %) | 2.0 (90 %) | 4.6 (88 %) |
| LineFit | perfect | 2x | 0.0 (89 %) | 0.1 (95 %) | 0.7 (95 %) | 2.4 (85 %) | 5.4 (85 %) |
| LineFit-Hough | perfect | 2x | 0.0 (86 %) | 0.0 (94 %) | 0.8 (95 %) | 2.4 (85 %) | 5.6 (82 %) |
| LineFit-RANSAC | perfect | 2x | 0.0 (87 %) | 0.2 (93 %) | 0.6 (98 %) | 2.0 (88 %) | 3.8 (82 %) |
| NN 5-8-2 | perfect | 2x | 0.0 (86 %) | 0.2 (88 %) | 0.7 (88 %) | 1.9 (73 %) | 3.3 (72 %) |
| NN-LineFit | perfect | 2x | 0.0 (100 %) | 1.7 (86 %) | 4.4 (69 %) | never (46 %) | never (38 %) |
| NN-map | perfect | 2x | 0.0 (89 %) | 0.2 (88 %) | 0.7 (92 %) | 1.8 (83 %) | 5.4 (73 %) |
| NN-map wide | perfect | 2x | 0.0 (91 %) | 0.2 (86 %) | 2.9 (88 %) | 35.3 (51 %) | never (0 %) |
| PID | errors | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 2.1 (100 %) | 3.6 (100 %) |
| LineFit | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.5 (100 %) | 2.8 (100 %) | 4.4 (100 %) |
| LineFit-Hough | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.4 (100 %) | 2.7 (100 %) | 4.3 (100 %) |
| LineFit-RANSAC | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.1 (100 %) | 1.9 (100 %) | 2.9 (100 %) |
| NN 5-8-2 | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.6 (100 %) | 1.4 (100 %) | 3.0 (100 %) |
| NN-LineFit | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.7 (100 %) | 9.6 (74 %) | never (27 %) |
| NN-map | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.7 (100 %) | 1.1 (100 %) | 3.8 (100 %) |
| NN-map wide | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.5 (100 %) | 8.5 (100 %) | never (0 %) |
| PID | errors | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 2.0 (100 %) | 3.3 (100 %) |
| LineFit | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 1.9 (100 %) | 1.9 (100 %) | 4.1 (100 %) |
| LineFit-Hough | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 1.7 (100 %) | 2.9 (100 %) | 4.0 (100 %) |
| LineFit-RANSAC | errors | 1x | 0.0 (100 %) | 0.1 (100 %) | 1.3 (100 %) | 1.6 (100 %) | 3.0 (100 %) |
| NN 5-8-2 | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 0.6 (100 %) | 1.7 (100 %) | 3.3 (100 %) |
| NN-LineFit | errors | 1x | 0.0 (100 %) | 0.3 (100 %) | 1.1 (100 %) | 17.5 (68 %) | 34.8 (55 %) |
| NN-map | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 0.7 (100 %) | 1.3 (100 %) | 4.8 (100 %) |
| NN-map wide | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 1.8 (100 %) | 5.8 (95 %) | never (3 %) |
| PID | errors | 2x | - | 0.0 (100 %) | 0.7 (100 %) | 1.8 (100 %) | 3.1 (100 %) |
| LineFit | errors | 2x | - | 0.2 (100 %) | 1.6 (100 %) | 2.2 (100 %) | 4.5 (98 %) |
| LineFit-Hough | errors | 2x | - | 0.2 (100 %) | 1.8 (100 %) | 2.6 (100 %) | 4.5 (98 %) |
| LineFit-RANSAC | errors | 2x | - | 0.2 (100 %) | 1.3 (100 %) | 1.8 (100 %) | 2.7 (98 %) |
| NN 5-8-2 | errors | 2x | - | 0.4 (100 %) | 0.8 (100 %) | 1.9 (97 %) | 3.8 (95 %) |
| NN-LineFit | errors | 2x | - | 0.2 (100 %) | 1.2 (100 %) | 6.8 (89 %) | never (47 %) |
| NN-map | errors | 2x | - | 0.3 (100 %) | 0.8 (100 %) | 1.9 (100 %) | 7.3 (93 %) |
| NN-map wide | errors | 2x | - | 0.1 (100 %) | 1.7 (100 %) | 7.1 (88 %) | never (0 %) |

## Runs that did not crash and did not finish within 240 s (count)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| LineFit | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| LineFit-RANSAC | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-map | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| PID | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit-RANSAC | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-map | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| PID | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit-RANSAC | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-map | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| PID | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| LineFit | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| LineFit-RANSAC | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-map | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| PID | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit-RANSAC | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-map | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| PID | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit-RANSAC | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-map | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | errors | 2x | 0 | 0 | 0 | 0 | 0 |
