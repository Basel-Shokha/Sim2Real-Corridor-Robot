# Straight corridors, mode A, everyone at 0.14 m/s: full tables (25 ms control tick)

Every cell: 3 seeds x 10 runs x 2 tracks (forward + reversed) = 60 runs. Centring, heading, speed and settle use only the runs that did NOT crash. Definitions: `tools/straight/straight_report.py` and the README.

## 1. Crash % (± std between the 3 seeds)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 0x | 8.3 ± 4.7 | 63.3 ± 13.1 | 61.7 ± 16.5 | 15.0 ± 4.1 | 11.7 ± 6.2 |
| NN-map | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 23.3 ± 2.4 | 20.0 ± 7.1 | 5.0 ± 0.0 |
| PID | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 1x | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 1x | 23.3 ± 6.2 | 53.3 ± 4.7 | 58.3 ± 17.0 | 18.3 ± 6.2 | 8.3 ± 4.7 |
| NN-map | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 21.7 ± 2.4 | 21.7 ± 6.2 | 5.0 ± 0.0 |
| PID | perfect | 2x | 25.0 ± 10.8 | 6.7 ± 6.2 | 1.7 ± 2.4 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit | perfect | 2x | 21.7 ± 10.3 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 2x | 28.3 ± 6.2 | 10.0 ± 4.1 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | perfect | 2x | 26.7 ± 12.5 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 2x | 21.7 ± 10.3 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 2x | 38.3 ± 12.5 | 46.7 ± 10.3 | 51.7 ± 4.7 | 26.7 ± 8.5 | 13.3 ± 4.7 |
| NN-map | perfect | 2x | 21.7 ± 6.2 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 2x | 23.3 ± 8.5 | 1.7 ± 2.4 | 21.7 ± 6.2 | 23.3 ± 6.2 | 15.0 ± 4.1 |
| PID | errors | 0x | 0.0 ± 0.0 | 1.7 ± 2.4 | 5.0 ± 4.1 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit | errors | 0x | 40.0 ± 4.1 | 0.0 ± 0.0 | 0.0 ± 0.0 | 8.3 ± 2.4 | 0.0 ± 0.0 |
| LineFit-Hough | errors | 0x | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | errors | 0x | 46.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 0x | 1.7 ± 2.4 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | errors | 0x | 15.0 ± 8.2 | 58.3 ± 9.4 | 66.7 ± 8.5 | 25.0 ± 8.2 | 61.7 ± 10.3 |
| NN-map | errors | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 1.7 ± 2.4 | 1.7 ± 2.4 |
| NN-map wide | errors | 0x | 50.0 ± 0.0 | 0.0 ± 0.0 | 15.0 ± 7.1 | 20.0 ± 0.0 | 11.7 ± 2.4 |
| PID | errors | 1x | 83.3 ± 6.2 | 33.3 ± 2.4 | 8.3 ± 2.4 | 1.7 ± 2.4 | 1.7 ± 2.4 |
| LineFit | errors | 1x | 88.3 ± 2.4 | 23.3 ± 10.3 | 0.0 ± 0.0 | 11.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit-Hough | errors | 1x | 81.7 ± 4.7 | 21.7 ± 11.8 | 0.0 ± 0.0 | 0.0 ± 0.0 | 1.7 ± 2.4 |
| LineFit-RANSAC | errors | 1x | 93.3 ± 2.4 | 26.7 ± 11.8 | 0.0 ± 0.0 | 8.3 ± 4.7 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 1x | 83.3 ± 6.2 | 23.3 ± 4.7 | 1.7 ± 2.4 | 0.0 ± 0.0 | 1.7 ± 2.4 |
| NN-LineFit | errors | 1x | 91.7 ± 2.4 | 66.7 ± 11.8 | 68.3 ± 6.2 | 31.7 ± 6.2 | 66.7 ± 9.4 |
| NN-map | errors | 1x | 80.0 ± 7.1 | 25.0 ± 4.1 | 3.3 ± 4.7 | 3.3 ± 2.4 | 3.3 ± 2.4 |
| NN-map wide | errors | 1x | 81.7 ± 4.7 | 28.3 ± 6.2 | 11.7 ± 9.4 | 33.3 ± 8.5 | 40.0 ± 10.8 |
| PID | errors | 2x | 100.0 ± 0.0 | 90.0 ± 7.1 | 15.0 ± 12.2 | 6.7 ± 6.2 | 0.0 ± 0.0 |
| LineFit | errors | 2x | 100.0 ± 0.0 | 88.3 ± 4.7 | 6.7 ± 2.4 | 11.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit-Hough | errors | 2x | 100.0 ± 0.0 | 90.0 ± 4.1 | 13.3 ± 4.7 | 3.3 ± 2.4 | 0.0 ± 0.0 |
| LineFit-RANSAC | errors | 2x | 100.0 ± 0.0 | 90.0 ± 8.2 | 10.0 ± 4.1 | 8.3 ± 4.7 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 2x | 100.0 ± 0.0 | 81.7 ± 6.2 | 13.3 ± 11.8 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| NN-LineFit | errors | 2x | 100.0 ± 0.0 | 95.0 ± 0.0 | 70.0 ± 4.1 | 40.0 ± 7.1 | 65.0 ± 4.1 |
| NN-map | errors | 2x | 100.0 ± 0.0 | 83.3 ± 10.3 | 16.7 ± 13.1 | 5.0 ± 4.1 | 8.3 ± 6.2 |
| NN-map wide | errors | 2x | 100.0 ± 0.0 | 91.7 ± 8.5 | 28.3 ± 2.4 | 45.0 ± 4.1 | 56.7 ± 8.5 |

## 2a. Centring: mean |distance from the centre line|, mm (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 1.2 | 1.5 | 1.9 | 2.4 | 3.8 |
| LineFit | perfect | 0x | 1.2 | 1.3 | 1.7 | 2.4 | 3.8 |
| LineFit-Hough | perfect | 0x | 1.2 | 1.3 | 1.7 | 2.4 | 3.8 |
| LineFit-RANSAC | perfect | 0x | 1.5 | 1.6 | 1.8 | 2.3 | 3.3 |
| NN 5-8-2 | perfect | 0x | 0.5 | 0.9 | 3.1 | 5.4 | 9.4 |
| NN-LineFit | perfect | 0x | 0.7 | 0.6 | 1.1 | 27.9 | 82.7 |
| NN-map | perfect | 0x | 0.3 | 0.4 | 0.6 | 1.5 | 8.8 |
| NN-map wide | perfect | 0x | 1.0 | 1.2 | 2.0 | 15.8 | 77.7 |
| PID | perfect | 1x | 5.0 | 5.2 | 5.5 | 5.9 | 6.9 |
| LineFit | perfect | 1x | 4.7 | 4.7 | 4.8 | 5.5 | 6.8 |
| LineFit-Hough | perfect | 1x | 4.7 | 4.7 | 4.8 | 5.4 | 6.8 |
| LineFit-RANSAC | perfect | 1x | 5.1 | 5.2 | 5.3 | 5.8 | 6.8 |
| NN 5-8-2 | perfect | 1x | 4.8 | 5.1 | 5.4 | 7.0 | 12.8 |
| NN-LineFit | perfect | 1x | 5.0 | 5.3 | 6.6 | 25.1 | 70.8 |
| NN-map | perfect | 1x | 4.7 | 4.8 | 4.7 | 5.2 | 15.7 |
| NN-map wide | perfect | 1x | 4.7 | 4.8 | 5.1 | 18.4 | 79.5 |
| PID | perfect | 2x | 9.9 | 10.3 | 10.3 | 10.8 | 11.8 |
| LineFit | perfect | 2x | 9.3 | 9.4 | 9.0 | 9.6 | 11.5 |
| LineFit-Hough | perfect | 2x | 9.7 | 9.6 | 9.1 | 9.5 | 11.6 |
| LineFit-RANSAC | perfect | 2x | 10.0 | 10.1 | 10.2 | 10.6 | 13.5 |
| NN 5-8-2 | perfect | 2x | 9.7 | 10.2 | 10.1 | 11.5 | 18.2 |
| NN-LineFit | perfect | 2x | 9.6 | 10.0 | 16.7 | 26.9 | 69.5 |
| NN-map | perfect | 2x | 9.6 | 9.7 | 9.2 | 10.0 | 24.1 |
| NN-map wide | perfect | 2x | 9.2 | 9.7 | 9.8 | 22.8 | 83.0 |
| PID | errors | 0x | 1.6 | 2.1 | 2.8 | 3.8 | 5.7 |
| LineFit | errors | 0x | 1.7 | 2.4 | 3.4 | 4.9 | 5.7 |
| LineFit-Hough | errors | 0x | 1.6 | 2.2 | 2.7 | 4.1 | 5.4 |
| LineFit-RANSAC | errors | 0x | 1.9 | 2.5 | 3.1 | 4.4 | 5.4 |
| NN 5-8-2 | errors | 0x | 1.4 | 2.1 | 3.8 | 5.6 | 10.6 |
| NN-LineFit | errors | 0x | 1.3 | 1.8 | 2.4 | 32.3 | 91.0 |
| NN-map | errors | 0x | 1.0 | 1.6 | 1.7 | 2.8 | 9.0 |
| NN-map wide | errors | 0x | 1.5 | 2.0 | 2.4 | 16.0 | 75.9 |
| PID | errors | 1x | 4.2 | 4.9 | 5.2 | 6.1 | 7.8 |
| LineFit | errors | 1x | 4.7 | 5.0 | 5.2 | 6.3 | 7.9 |
| LineFit-Hough | errors | 1x | 4.4 | 4.8 | 4.7 | 5.8 | 7.4 |
| LineFit-RANSAC | errors | 1x | 4.3 | 5.1 | 5.2 | 6.4 | 7.8 |
| NN 5-8-2 | errors | 1x | 3.6 | 5.1 | 6.1 | 8.4 | 12.4 |
| NN-LineFit | errors | 1x | 4.3 | 4.6 | 6.1 | 25.7 | 82.1 |
| NN-map | errors | 1x | 4.1 | 4.5 | 4.5 | 5.8 | 16.4 |
| NN-map wide | errors | 1x | 4.0 | 4.6 | 5.2 | 17.2 | 78.0 |
| PID | errors | 2x | - | 8.2 | 9.8 | 10.4 | 12.1 |
| LineFit | errors | 2x | - | 8.3 | 8.6 | 9.5 | 11.3 |
| LineFit-Hough | errors | 2x | - | 7.9 | 8.6 | 9.5 | 11.3 |
| LineFit-RANSAC | errors | 2x | - | 7.3 | 9.5 | 10.7 | 12.5 |
| NN 5-8-2 | errors | 2x | - | 8.8 | 10.1 | 13.0 | 17.0 |
| NN-LineFit | errors | 2x | - | 9.0 | 12.1 | 27.4 | 75.4 |
| NN-map | errors | 2x | - | 8.0 | 8.9 | 10.6 | 23.3 |
| NN-map wide | errors | 2x | - | 8.0 | 9.6 | 23.0 | 79.6 |

## 2b. Centring: RMS distance from the centre line, mm (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 1.5 | 2.0 | 3.6 | 5.7 | 11.3 |
| LineFit | perfect | 0x | 1.5 | 1.7 | 3.1 | 5.3 | 10.0 |
| LineFit-Hough | perfect | 0x | 1.4 | 1.7 | 3.1 | 5.2 | 9.9 |
| LineFit-RANSAC | perfect | 0x | 2.0 | 2.1 | 3.1 | 4.8 | 9.1 |
| NN 5-8-2 | perfect | 0x | 0.8 | 1.3 | 3.8 | 6.9 | 13.4 |
| NN-LineFit | perfect | 0x | 1.0 | 1.5 | 3.5 | 37.0 | 94.3 |
| NN-map | perfect | 0x | 0.6 | 1.0 | 2.2 | 4.4 | 21.3 |
| NN-map wide | perfect | 0x | 1.1 | 1.4 | 3.5 | 16.9 | 78.6 |
| PID | perfect | 1x | 6.1 | 6.3 | 6.9 | 8.2 | 12.5 |
| LineFit | perfect | 1x | 5.8 | 5.8 | 6.2 | 7.6 | 11.5 |
| LineFit-Hough | perfect | 1x | 5.8 | 5.7 | 6.1 | 7.5 | 11.4 |
| LineFit-RANSAC | perfect | 1x | 6.3 | 6.4 | 6.7 | 7.7 | 10.9 |
| NN 5-8-2 | perfect | 1x | 5.9 | 6.3 | 6.9 | 9.3 | 16.9 |
| NN-LineFit | perfect | 1x | 5.9 | 6.3 | 10.6 | 33.6 | 84.8 |
| NN-map | perfect | 1x | 5.6 | 5.7 | 5.9 | 7.2 | 28.4 |
| NN-map wide | perfect | 1x | 5.7 | 5.9 | 6.9 | 21.1 | 80.8 |
| PID | perfect | 2x | 12.2 | 12.6 | 12.6 | 13.4 | 16.2 |
| LineFit | perfect | 2x | 11.3 | 11.4 | 11.2 | 12.1 | 15.3 |
| LineFit-Hough | perfect | 2x | 11.7 | 11.6 | 11.2 | 12.1 | 15.4 |
| LineFit-RANSAC | perfect | 2x | 12.3 | 12.6 | 12.4 | 13.1 | 17.7 |
| NN 5-8-2 | perfect | 2x | 11.8 | 12.4 | 12.6 | 14.9 | 22.6 |
| NN-LineFit | perfect | 2x | 11.5 | 12.2 | 23.1 | 33.3 | 82.1 |
| NN-map | perfect | 2x | 11.5 | 11.6 | 11.4 | 13.1 | 36.4 |
| NN-map wide | perfect | 2x | 11.2 | 11.8 | 12.9 | 28.3 | 85.9 |
| PID | errors | 0x | 2.0 | 2.8 | 4.3 | 6.4 | 12.3 |
| LineFit | errors | 0x | 2.2 | 3.3 | 4.9 | 7.7 | 10.7 |
| LineFit-Hough | errors | 0x | 2.0 | 2.9 | 4.1 | 7.2 | 10.6 |
| LineFit-RANSAC | errors | 0x | 2.4 | 3.3 | 4.4 | 7.3 | 10.3 |
| NN 5-8-2 | errors | 0x | 2.0 | 2.8 | 4.8 | 7.4 | 14.3 |
| NN-LineFit | errors | 0x | 1.9 | 2.6 | 4.1 | 38.8 | 95.2 |
| NN-map | errors | 0x | 1.5 | 2.3 | 3.1 | 5.0 | 20.7 |
| NN-map wide | errors | 0x | 2.0 | 2.7 | 3.8 | 17.7 | 77.3 |
| PID | errors | 1x | 5.3 | 6.1 | 6.8 | 8.5 | 13.1 |
| LineFit | errors | 1x | 5.9 | 6.3 | 6.7 | 9.0 | 12.4 |
| LineFit-Hough | errors | 1x | 5.4 | 6.0 | 6.2 | 8.4 | 11.9 |
| LineFit-RANSAC | errors | 1x | 5.5 | 6.4 | 6.7 | 9.0 | 12.0 |
| NN 5-8-2 | errors | 1x | 4.5 | 6.4 | 7.8 | 10.7 | 16.2 |
| NN-LineFit | errors | 1x | 5.6 | 5.7 | 8.9 | 32.0 | 88.6 |
| NN-map | errors | 1x | 5.1 | 5.7 | 5.9 | 7.9 | 27.6 |
| NN-map wide | errors | 1x | 5.3 | 5.9 | 6.9 | 20.6 | 79.6 |
| PID | errors | 2x | - | 10.3 | 12.2 | 13.4 | 16.9 |
| LineFit | errors | 2x | - | 10.4 | 10.8 | 12.4 | 15.6 |
| LineFit-Hough | errors | 2x | - | 9.8 | 10.9 | 12.4 | 15.6 |
| LineFit-RANSAC | errors | 2x | - | 9.2 | 12.0 | 13.8 | 16.7 |
| NN 5-8-2 | errors | 2x | - | 11.1 | 12.8 | 16.4 | 21.4 |
| NN-LineFit | errors | 2x | - | 10.8 | 15.9 | 33.0 | 82.4 |
| NN-map | errors | 2x | - | 10.4 | 11.3 | 13.8 | 33.3 |
| NN-map wide | errors | 2x | - | 9.8 | 12.5 | 28.0 | 82.1 |

## 3. Heading wobble: RMS heading error vs the corridor direction, deg (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.5 | 1.1 | 2.3 | 2.5 | 2.8 |
| LineFit | perfect | 0x | 0.4 | 0.9 | 1.6 | 1.8 | 2.2 |
| LineFit-Hough | perfect | 0x | 0.4 | 0.9 | 1.6 | 1.8 | 2.2 |
| LineFit-RANSAC | perfect | 0x | 0.4 | 0.9 | 1.7 | 1.9 | 2.4 |
| NN 5-8-2 | perfect | 0x | 0.4 | 0.9 | 2.1 | 2.5 | 3.1 |
| NN-LineFit | perfect | 0x | 0.7 | 1.2 | 2.4 | 3.7 | 3.8 |
| NN-map | perfect | 0x | 0.4 | 0.9 | 1.9 | 2.4 | 3.7 |
| NN-map wide | perfect | 0x | 0.4 | 0.9 | 2.2 | 3.6 | 4.3 |
| PID | perfect | 1x | 0.6 | 1.2 | 2.3 | 2.6 | 2.8 |
| LineFit | perfect | 1x | 0.5 | 0.9 | 1.7 | 1.9 | 2.2 |
| LineFit-Hough | perfect | 1x | 0.5 | 0.9 | 1.7 | 1.9 | 2.2 |
| LineFit-RANSAC | perfect | 1x | 0.5 | 0.9 | 1.7 | 2.0 | 2.4 |
| NN 5-8-2 | perfect | 1x | 0.5 | 1.0 | 2.2 | 2.6 | 3.1 |
| NN-LineFit | perfect | 1x | 0.7 | 1.4 | 2.6 | 3.6 | 3.8 |
| NN-map | perfect | 1x | 0.6 | 1.0 | 2.0 | 2.5 | 3.7 |
| NN-map wide | perfect | 1x | 0.6 | 1.0 | 2.5 | 3.8 | 4.7 |
| PID | perfect | 2x | 0.8 | 1.2 | 2.5 | 2.6 | 2.8 |
| LineFit | perfect | 2x | 0.7 | 1.0 | 1.8 | 1.9 | 2.2 |
| LineFit-Hough | perfect | 2x | 0.7 | 1.0 | 1.8 | 1.9 | 2.2 |
| LineFit-RANSAC | perfect | 2x | 0.7 | 1.0 | 1.8 | 2.0 | 2.4 |
| NN 5-8-2 | perfect | 2x | 0.7 | 1.1 | 2.3 | 2.5 | 3.1 |
| NN-LineFit | perfect | 2x | 0.9 | 1.4 | 3.0 | 3.3 | 4.1 |
| NN-map | perfect | 2x | 0.9 | 1.2 | 2.3 | 2.7 | 3.9 |
| NN-map wide | perfect | 2x | 0.9 | 1.3 | 2.8 | 3.8 | 4.8 |
| PID | errors | 0x | 0.9 | 1.5 | 2.5 | 2.8 | 3.4 |
| LineFit | errors | 0x | 1.1 | 1.7 | 2.3 | 2.7 | 3.1 |
| LineFit-Hough | errors | 0x | 0.9 | 1.4 | 2.0 | 2.3 | 3.0 |
| LineFit-RANSAC | errors | 0x | 0.9 | 1.5 | 2.1 | 2.4 | 3.2 |
| NN 5-8-2 | errors | 0x | 1.1 | 1.6 | 2.5 | 2.8 | 3.6 |
| NN-LineFit | errors | 0x | 1.3 | 1.6 | 2.4 | 4.3 | 5.2 |
| NN-map | errors | 0x | 1.0 | 1.4 | 2.2 | 2.8 | 3.9 |
| NN-map wide | errors | 0x | 1.2 | 1.5 | 2.5 | 4.1 | 5.8 |
| PID | errors | 1x | 1.3 | 1.9 | 2.7 | 3.0 | 3.4 |
| LineFit | errors | 1x | 1.7 | 2.1 | 2.5 | 2.8 | 3.2 |
| LineFit-Hough | errors | 1x | 1.3 | 1.8 | 2.2 | 2.5 | 3.1 |
| LineFit-RANSAC | errors | 1x | 1.5 | 1.8 | 2.3 | 2.6 | 3.2 |
| NN 5-8-2 | errors | 1x | 1.5 | 2.0 | 2.7 | 3.0 | 3.6 |
| NN-LineFit | errors | 1x | 1.7 | 1.9 | 2.7 | 4.1 | 5.4 |
| NN-map | errors | 1x | 1.4 | 1.8 | 2.4 | 3.0 | 4.3 |
| NN-map wide | errors | 1x | 1.5 | 1.8 | 2.8 | 4.4 | 6.0 |
| PID | errors | 2x | - | 2.4 | 3.1 | 3.3 | 3.6 |
| LineFit | errors | 2x | - | 2.8 | 3.0 | 3.1 | 3.3 |
| LineFit-Hough | errors | 2x | - | 2.3 | 2.8 | 3.0 | 3.3 |
| LineFit-RANSAC | errors | 2x | - | 2.3 | 2.8 | 3.0 | 3.4 |
| NN 5-8-2 | errors | 2x | - | 2.6 | 3.1 | 3.4 | 3.7 |
| NN-LineFit | errors | 2x | - | 2.5 | 3.4 | 4.6 | 5.6 |
| NN-map | errors | 2x | - | 2.6 | 3.1 | 3.7 | 4.9 |
| NN-map wide | errors | 2x | - | 2.7 | 3.6 | 5.2 | 5.6 |

## 4. Mean forward speed, m/s (distance along the corridor / time, non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| LineFit | perfect | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| LineFit-Hough | perfect | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| LineFit-RANSAC | perfect | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| NN 5-8-2 | perfect | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| NN-LineFit | perfect | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| NN-map | perfect | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| NN-map wide | perfect | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| PID | perfect | 1x | 0.139 | 0.139 | 0.139 | 0.139 | 0.138 |
| LineFit | perfect | 1x | 0.140 | 0.140 | 0.140 | 0.140 | 0.139 |
| LineFit-Hough | perfect | 1x | 0.140 | 0.140 | 0.140 | 0.140 | 0.139 |
| LineFit-RANSAC | perfect | 1x | 0.140 | 0.140 | 0.140 | 0.140 | 0.139 |
| NN 5-8-2 | perfect | 1x | 0.140 | 0.140 | 0.140 | 0.140 | 0.139 |
| NN-LineFit | perfect | 1x | 0.140 | 0.139 | 0.140 | 0.140 | 0.139 |
| NN-map | perfect | 1x | 0.140 | 0.140 | 0.140 | 0.140 | 0.139 |
| NN-map wide | perfect | 1x | 0.140 | 0.140 | 0.140 | 0.140 | 0.138 |
| PID | perfect | 2x | 0.134 | 0.135 | 0.136 | 0.136 | 0.133 |
| LineFit | perfect | 2x | 0.138 | 0.139 | 0.140 | 0.140 | 0.137 |
| LineFit-Hough | perfect | 2x | 0.139 | 0.139 | 0.140 | 0.140 | 0.137 |
| LineFit-RANSAC | perfect | 2x | 0.139 | 0.139 | 0.140 | 0.140 | 0.137 |
| NN 5-8-2 | perfect | 2x | 0.138 | 0.139 | 0.140 | 0.140 | 0.137 |
| NN-LineFit | perfect | 2x | 0.138 | 0.138 | 0.140 | 0.139 | 0.137 |
| NN-map | perfect | 2x | 0.139 | 0.139 | 0.140 | 0.140 | 0.137 |
| NN-map wide | perfect | 2x | 0.138 | 0.139 | 0.140 | 0.140 | 0.136 |
| PID | errors | 0x | 0.140 | 0.139 | 0.139 | 0.139 | 0.138 |
| LineFit | errors | 0x | 0.140 | 0.140 | 0.140 | 0.139 | 0.139 |
| LineFit-Hough | errors | 0x | 0.140 | 0.140 | 0.140 | 0.139 | 0.139 |
| LineFit-RANSAC | errors | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| NN 5-8-2 | errors | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| NN-LineFit | errors | 0x | 0.140 | 0.140 | 0.140 | 0.139 | 0.139 |
| NN-map | errors | 0x | 0.140 | 0.140 | 0.140 | 0.140 | 0.140 |
| NN-map wide | errors | 0x | 0.140 | 0.140 | 0.140 | 0.139 | 0.138 |
| PID | errors | 1x | 0.138 | 0.138 | 0.137 | 0.136 | 0.137 |
| LineFit | errors | 1x | 0.139 | 0.139 | 0.138 | 0.138 | 0.138 |
| LineFit-Hough | errors | 1x | 0.139 | 0.139 | 0.138 | 0.138 | 0.138 |
| LineFit-RANSAC | errors | 1x | 0.140 | 0.139 | 0.138 | 0.138 | 0.139 |
| NN 5-8-2 | errors | 1x | 0.138 | 0.139 | 0.138 | 0.138 | 0.139 |
| NN-LineFit | errors | 1x | 0.137 | 0.139 | 0.138 | 0.138 | 0.138 |
| NN-map | errors | 1x | 0.138 | 0.139 | 0.138 | 0.138 | 0.139 |
| NN-map wide | errors | 1x | 0.138 | 0.139 | 0.138 | 0.137 | 0.137 |
| PID | errors | 2x | - | 0.130 | 0.132 | 0.131 | 0.133 |
| LineFit | errors | 2x | - | 0.134 | 0.137 | 0.136 | 0.137 |
| LineFit-Hough | errors | 2x | - | 0.130 | 0.136 | 0.136 | 0.137 |
| LineFit-RANSAC | errors | 2x | - | 0.136 | 0.137 | 0.136 | 0.138 |
| NN 5-8-2 | errors | 2x | - | 0.133 | 0.136 | 0.136 | 0.138 |
| NN-LineFit | errors | 2x | - | 0.132 | 0.136 | 0.136 | 0.138 |
| NN-map | errors | 2x | - | 0.134 | 0.137 | 0.136 | 0.138 |
| NN-map wide | errors | 2x | - | 0.135 | 0.136 | 0.135 | 0.138 |

## 5. Time to settle, s: median (in brackets: % of non-crashed runs that settled at all)

Settled = |distance from centre| <= 10 mm, held for 1 s. 'never' = more than half of the runs never settled.

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 2.3 (100 %) | 2.5 (100 %) | 3.6 (100 %) |
| LineFit | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 2.3 (100 %) | 4.1 (100 %) |
| LineFit-Hough | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 2.3 (100 %) | 4.1 (100 %) |
| LineFit-RANSAC | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 1.5 (100 %) | 2.7 (100 %) |
| NN 5-8-2 | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 1.4 (100 %) | 2.3 (98 %) |
| NN-LineFit | perfect | 0x | 0.0 (100 %) | 0.2 (100 %) | 2.0 (100 %) | never (49 %) | never (23 %) |
| NN-map | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.5 (100 %) | 1.4 (100 %) | 4.2 (100 %) |
| NN-map wide | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 2.3 (100 %) | never (35 %) | never (2 %) |
| PID | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 2.0 (95 %) | 2.6 (98 %) | 3.5 (97 %) |
| LineFit | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 2.1 (98 %) | 4.6 (98 %) |
| LineFit-Hough | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 2.1 (98 %) | 4.4 (98 %) |
| LineFit-RANSAC | perfect | 1x | 0.0 (100 %) | 0.1 (98 %) | 0.6 (100 %) | 1.5 (97 %) | 3.0 (95 %) |
| NN 5-8-2 | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.8 (95 %) | 1.9 (95 %) | 2.6 (93 %) |
| NN-LineFit | perfect | 1x | 0.0 (100 %) | 1.0 (96 %) | 2.1 (96 %) | 18.4 (57 %) | never (36 %) |
| NN-map | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.5 (100 %) | 1.3 (98 %) | 4.5 (88 %) |
| NN-map wide | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 2.4 (100 %) | never (45 %) | never (0 %) |
| PID | perfect | 2x | 0.0 (100 %) | 0.1 (96 %) | 2.4 (90 %) | 2.6 (92 %) | 4.4 (85 %) |
| LineFit | perfect | 2x | 0.0 (87 %) | 0.1 (90 %) | 0.5 (95 %) | 2.3 (83 %) | 4.7 (83 %) |
| LineFit-Hough | perfect | 2x | 0.0 (86 %) | 0.0 (91 %) | 0.6 (97 %) | 2.2 (85 %) | 4.7 (80 %) |
| LineFit-RANSAC | perfect | 2x | 0.0 (86 %) | 0.1 (88 %) | 0.5 (95 %) | 1.8 (85 %) | 3.3 (78 %) |
| NN 5-8-2 | perfect | 2x | 0.0 (85 %) | 0.1 (88 %) | 0.8 (88 %) | 2.5 (78 %) | 3.5 (75 %) |
| NN-LineFit | perfect | 2x | 0.0 (100 %) | 1.8 (84 %) | 3.0 (83 %) | 13.6 (52 %) | never (40 %) |
| NN-map | perfect | 2x | 0.0 (87 %) | 0.2 (90 %) | 0.7 (90 %) | 2.0 (87 %) | 7.3 (70 %) |
| NN-map wide | perfect | 2x | 0.0 (89 %) | 0.2 (86 %) | 2.7 (94 %) | never (50 %) | never (0 %) |
| PID | errors | 0x | 0.0 (100 %) | 0.1 (100 %) | 1.5 (100 %) | 2.0 (100 %) | 3.4 (100 %) |
| LineFit | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.8 (100 %) | 2.6 (100 %) | 4.0 (100 %) |
| LineFit-Hough | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.8 (100 %) | 2.5 (100 %) | 4.0 (100 %) |
| LineFit-RANSAC | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.8 (100 %) | 1.5 (100 %) | 2.5 (100 %) |
| NN 5-8-2 | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.6 (100 %) | 1.9 (100 %) | 3.1 (100 %) |
| NN-LineFit | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.5 (100 %) | 11.2 (64 %) | never (26 %) |
| NN-map | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.5 (100 %) | 1.5 (100 %) | 4.2 (100 %) |
| NN-map wide | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.5 (100 %) | 7.0 (100 %) | never (0 %) |
| PID | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 1.4 (100 %) | 2.0 (100 %) | 3.4 (100 %) |
| LineFit | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 1.0 (100 %) | 2.6 (100 %) | 3.7 (100 %) |
| LineFit-Hough | errors | 1x | 0.0 (100 %) | 0.1 (100 %) | 1.0 (100 %) | 2.2 (100 %) | 3.7 (100 %) |
| LineFit-RANSAC | errors | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.8 (100 %) | 1.4 (100 %) | 2.5 (100 %) |
| NN 5-8-2 | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 0.7 (100 %) | 1.8 (100 %) | 3.3 (100 %) |
| NN-LineFit | errors | 1x | 0.0 (100 %) | 0.3 (100 %) | 1.2 (100 %) | 13.4 (85 %) | 32.0 (60 %) |
| NN-map | errors | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 1.6 (100 %) | 5.1 (100 %) |
| NN-map wide | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 1.5 (100 %) | 6.1 (98 %) | never (0 %) |
| PID | errors | 2x | - | 0.1 (100 %) | 1.5 (100 %) | 2.1 (100 %) | 3.2 (98 %) |
| LineFit | errors | 2x | - | 0.2 (100 %) | 1.3 (100 %) | 1.8 (100 %) | 3.9 (98 %) |
| LineFit-Hough | errors | 2x | - | 0.0 (100 %) | 1.1 (100 %) | 2.4 (100 %) | 4.2 (98 %) |
| LineFit-RANSAC | errors | 2x | - | 0.3 (100 %) | 1.0 (100 %) | 1.8 (100 %) | 2.4 (98 %) |
| NN 5-8-2 | errors | 2x | - | 0.3 (100 %) | 0.7 (100 %) | 2.1 (97 %) | 3.7 (97 %) |
| NN-LineFit | errors | 2x | - | 0.0 (100 %) | 2.8 (100 %) | 8.0 (89 %) | never (38 %) |
| NN-map | errors | 2x | - | 0.1 (100 %) | 0.6 (100 %) | 2.1 (100 %) | 6.8 (91 %) |
| NN-map wide | errors | 2x | - | 0.1 (100 %) | 1.6 (100 %) | 7.0 (94 %) | never (0 %) |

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
