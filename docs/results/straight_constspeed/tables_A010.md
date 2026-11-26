# Straight corridors, mode A, everyone at 0.10 m/s: full tables (25 ms control tick)

Every cell: 3 seeds x 10 runs x 2 tracks (forward + reversed) = 60 runs. Centring, heading, speed and settle use only the runs that did NOT crash. Definitions: `tools/straight/straight_report.py` and the README.

## 1. Crash % (± std between the 3 seeds)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 0x | 10.0 ± 4.1 | 45.0 ± 10.8 | 48.3 ± 6.2 | 13.3 ± 8.5 | 5.0 ± 4.1 |
| NN-map | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 13.3 ± 6.2 | 20.0 ± 7.1 | 5.0 ± 0.0 |
| PID | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 1x | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 1x | 26.7 ± 2.4 | 40.0 ± 10.8 | 46.7 ± 12.5 | 13.3 ± 6.2 | 6.7 ± 6.2 |
| NN-map | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 13.3 ± 2.4 | 21.7 ± 4.7 | 5.0 ± 0.0 |
| PID | perfect | 2x | 21.7 ± 10.3 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 2x | 18.3 ± 8.5 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 2x | 25.0 ± 4.1 | 13.3 ± 4.7 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | perfect | 2x | 18.3 ± 8.5 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 2x | 20.0 ± 4.1 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 2x | 41.7 ± 8.5 | 41.7 ± 6.2 | 50.0 ± 4.1 | 18.3 ± 4.7 | 10.0 ± 7.1 |
| NN-map | perfect | 2x | 23.3 ± 4.7 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 2x | 25.0 ± 8.2 | 1.7 ± 2.4 | 13.3 ± 6.2 | 18.3 ± 6.2 | 10.0 ± 0.0 |
| PID | errors | 0x | 38.3 ± 2.4 | 31.7 ± 6.2 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | errors | 0x | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 11.7 ± 8.5 | 0.0 ± 0.0 |
| LineFit-Hough | errors | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | errors | 0x | 46.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 0x | 100.0 ± 0.0 | 31.7 ± 10.3 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | errors | 0x | 15.0 ± 7.1 | 48.3 ± 14.3 | 51.7 ± 9.4 | 53.3 ± 10.3 | 55.0 ± 4.1 |
| NN-map | errors | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | errors | 0x | 48.3 ± 2.4 | 0.0 ± 0.0 | 6.7 ± 6.2 | 21.7 ± 4.7 | 88.3 ± 2.4 |
| PID | errors | 1x | 83.3 ± 9.4 | 55.0 ± 7.1 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | errors | 1x | 83.3 ± 6.2 | 23.3 ± 4.7 | 0.0 ± 0.0 | 20.0 ± 0.0 | 3.3 ± 2.4 |
| LineFit-Hough | errors | 1x | 78.3 ± 10.3 | 26.7 ± 13.1 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | errors | 1x | 85.0 ± 0.0 | 20.0 ± 8.2 | 1.7 ± 2.4 | 8.3 ± 4.7 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 1x | 95.0 ± 4.1 | 56.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | errors | 1x | 93.3 ± 2.4 | 60.0 ± 10.8 | 58.3 ± 6.2 | 53.3 ± 6.2 | 48.3 ± 4.7 |
| NN-map | errors | 1x | 76.7 ± 11.8 | 23.3 ± 13.1 | 3.3 ± 4.7 | 1.7 ± 2.4 | 1.7 ± 2.4 |
| NN-map wide | errors | 1x | 91.7 ± 4.7 | 28.3 ± 8.5 | 11.7 ± 9.4 | 43.3 ± 6.2 | 76.7 ± 12.5 |
| PID | errors | 2x | 100.0 ± 0.0 | 91.7 ± 2.4 | 20.0 ± 8.2 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit | errors | 2x | 100.0 ± 0.0 | 83.3 ± 2.4 | 10.0 ± 4.1 | 15.0 ± 7.1 | 1.7 ± 2.4 |
| LineFit-Hough | errors | 2x | 100.0 ± 0.0 | 88.3 ± 2.4 | 16.7 ± 2.4 | 8.3 ± 8.5 | 3.3 ± 2.4 |
| LineFit-RANSAC | errors | 2x | 100.0 ± 0.0 | 78.3 ± 4.7 | 11.7 ± 4.7 | 6.7 ± 2.4 | 1.7 ± 2.4 |
| NN 5-8-2 | errors | 2x | 100.0 ± 0.0 | 91.7 ± 4.7 | 21.7 ± 8.5 | 5.0 ± 4.1 | 3.3 ± 2.4 |
| NN-LineFit | errors | 2x | 100.0 ± 0.0 | 95.0 ± 0.0 | 66.7 ± 2.4 | 40.0 ± 7.1 | 51.7 ± 13.1 |
| NN-map | errors | 2x | 100.0 ± 0.0 | 80.0 ± 4.1 | 13.3 ± 8.5 | 3.3 ± 2.4 | 0.0 ± 0.0 |
| NN-map wide | errors | 2x | 100.0 ± 0.0 | 91.7 ± 6.2 | 30.0 ± 4.1 | 51.7 ± 6.2 | 71.7 ± 2.4 |

## 2a. Centring: mean |distance from the centre line|, mm (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 1.1 | 1.3 | 1.5 | 1.9 | 3.1 |
| LineFit | perfect | 0x | 1.2 | 1.3 | 1.8 | 2.4 | 3.6 |
| LineFit-Hough | perfect | 0x | 1.2 | 1.3 | 1.8 | 2.4 | 3.6 |
| LineFit-RANSAC | perfect | 0x | 1.3 | 1.4 | 1.7 | 2.1 | 3.0 |
| NN 5-8-2 | perfect | 0x | 3.4 | 4.3 | 6.3 | 8.2 | 10.9 |
| NN-LineFit | perfect | 0x | 1.7 | 1.7 | 4.4 | 35.5 | 61.0 |
| NN-map | perfect | 0x | 1.4 | 1.3 | 1.5 | 1.2 | 9.3 |
| NN-map wide | perfect | 0x | 4.4 | 4.2 | 4.2 | 18.9 | 80.1 |
| PID | perfect | 1x | 4.7 | 4.8 | 4.8 | 5.3 | 6.2 |
| LineFit | perfect | 1x | 4.6 | 4.6 | 4.8 | 5.5 | 6.7 |
| LineFit-Hough | perfect | 1x | 4.6 | 4.6 | 4.8 | 5.4 | 6.7 |
| LineFit-RANSAC | perfect | 1x | 4.7 | 4.8 | 4.9 | 5.4 | 6.2 |
| NN 5-8-2 | perfect | 1x | 5.1 | 5.6 | 6.3 | 7.5 | 10.8 |
| NN-LineFit | perfect | 1x | 4.8 | 5.0 | 6.6 | 31.7 | 52.2 |
| NN-map | perfect | 1x | 4.6 | 4.7 | 4.6 | 5.0 | 8.4 |
| NN-map wide | perfect | 1x | 5.4 | 5.4 | 5.9 | 21.0 | 81.6 |
| PID | perfect | 2x | 9.4 | 9.6 | 9.1 | 9.5 | 10.4 |
| LineFit | perfect | 2x | 9.2 | 9.1 | 9.0 | 9.6 | 10.8 |
| LineFit-Hough | perfect | 2x | 9.6 | 9.3 | 8.9 | 9.6 | 10.9 |
| LineFit-RANSAC | perfect | 2x | 9.4 | 9.4 | 9.1 | 9.6 | 10.6 |
| NN 5-8-2 | perfect | 2x | 10.0 | 9.8 | 9.7 | 10.3 | 13.5 |
| NN-LineFit | perfect | 2x | 10.0 | 11.2 | 17.9 | 31.2 | 54.0 |
| NN-map | perfect | 2x | 9.5 | 9.5 | 9.0 | 9.5 | 14.0 |
| NN-map wide | perfect | 2x | 9.4 | 9.6 | 10.4 | 24.3 | 84.0 |
| PID | errors | 0x | 1.4 | 2.2 | 2.8 | 4.1 | 5.0 |
| LineFit | errors | 0x | 1.8 | 2.3 | 3.7 | 4.6 | 6.3 |
| LineFit-Hough | errors | 0x | 1.5 | 2.1 | 2.7 | 3.9 | 5.4 |
| LineFit-RANSAC | errors | 0x | 1.7 | 2.2 | 2.9 | 4.0 | 5.4 |
| NN 5-8-2 | errors | 0x | - | 4.2 | 6.1 | 7.8 | 10.7 |
| NN-LineFit | errors | 0x | 1.6 | 2.2 | 3.2 | 28.2 | 63.2 |
| NN-map | errors | 0x | 1.5 | 1.8 | 2.0 | 2.7 | 7.2 |
| NN-map wide | errors | 0x | 4.1 | 4.2 | 4.2 | 19.8 | 79.8 |
| PID | errors | 1x | 4.3 | 4.5 | 5.1 | 6.0 | 7.1 |
| LineFit | errors | 1x | 4.0 | 5.1 | 5.3 | 5.9 | 7.9 |
| LineFit-Hough | errors | 1x | 4.1 | 4.8 | 4.7 | 5.7 | 7.4 |
| LineFit-RANSAC | errors | 1x | 4.3 | 4.9 | 5.0 | 5.9 | 7.4 |
| NN 5-8-2 | errors | 1x | 3.4 | 5.5 | 7.0 | 8.7 | 10.2 |
| NN-LineFit | errors | 1x | 4.6 | 4.8 | 8.6 | 27.7 | 67.1 |
| NN-map | errors | 1x | 4.0 | 4.5 | 4.4 | 5.5 | 10.1 |
| NN-map wide | errors | 1x | 4.9 | 5.3 | 5.6 | 20.2 | 81.8 |
| PID | errors | 2x | - | 7.9 | 8.3 | 9.6 | 10.8 |
| LineFit | errors | 2x | - | 7.8 | 8.3 | 9.6 | 11.5 |
| LineFit-Hough | errors | 2x | - | 9.4 | 8.3 | 9.2 | 11.2 |
| LineFit-RANSAC | errors | 2x | - | 9.0 | 8.6 | 9.7 | 11.1 |
| NN 5-8-2 | errors | 2x | - | 7.0 | 9.1 | 11.5 | 12.7 |
| NN-LineFit | errors | 2x | - | 7.8 | 15.2 | 29.1 | 60.9 |
| NN-map | errors | 2x | - | 7.7 | 8.2 | 9.8 | 15.7 |
| NN-map wide | errors | 2x | - | 7.1 | 10.0 | 23.5 | 82.0 |

## 2b. Centring: RMS distance from the centre line, mm (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 1.3 | 1.6 | 2.5 | 4.5 | 9.4 |
| LineFit | perfect | 0x | 1.3 | 1.6 | 3.2 | 5.3 | 9.6 |
| LineFit-Hough | perfect | 0x | 1.3 | 1.6 | 3.2 | 5.3 | 9.6 |
| LineFit-RANSAC | perfect | 0x | 1.6 | 1.8 | 3.0 | 4.6 | 8.5 |
| NN 5-8-2 | perfect | 0x | 3.4 | 4.4 | 6.5 | 8.7 | 13.0 |
| NN-LineFit | perfect | 0x | 1.8 | 2.1 | 8.1 | 37.5 | 73.5 |
| NN-map | perfect | 0x | 1.5 | 1.5 | 2.4 | 3.8 | 21.1 |
| NN-map wide | perfect | 0x | 4.4 | 4.3 | 4.6 | 19.4 | 80.9 |
| PID | perfect | 1x | 5.8 | 5.9 | 6.1 | 7.2 | 10.9 |
| LineFit | perfect | 1x | 5.6 | 5.6 | 6.2 | 7.6 | 11.2 |
| LineFit-Hough | perfect | 1x | 5.6 | 5.6 | 6.1 | 7.6 | 11.2 |
| LineFit-RANSAC | perfect | 1x | 5.8 | 5.8 | 6.3 | 7.3 | 10.2 |
| NN 5-8-2 | perfect | 1x | 6.2 | 6.9 | 7.8 | 9.5 | 14.1 |
| NN-LineFit | perfect | 1x | 5.8 | 5.9 | 9.2 | 33.8 | 63.6 |
| NN-map | perfect | 1x | 5.6 | 5.6 | 5.8 | 6.8 | 13.9 |
| NN-map wide | perfect | 1x | 6.8 | 6.8 | 7.6 | 23.1 | 82.9 |
| PID | perfect | 2x | 11.4 | 11.5 | 11.3 | 12.0 | 14.4 |
| LineFit | perfect | 2x | 11.0 | 10.9 | 11.1 | 12.2 | 14.8 |
| LineFit-Hough | perfect | 2x | 11.4 | 11.2 | 11.1 | 12.2 | 14.8 |
| LineFit-RANSAC | perfect | 2x | 11.3 | 11.4 | 11.3 | 12.1 | 14.2 |
| NN 5-8-2 | perfect | 2x | 11.9 | 11.9 | 12.0 | 13.2 | 17.3 |
| NN-LineFit | perfect | 2x | 11.8 | 14.1 | 22.7 | 34.2 | 63.5 |
| NN-map | perfect | 2x | 11.3 | 11.4 | 11.2 | 12.1 | 19.8 |
| NN-map wide | perfect | 2x | 11.5 | 11.9 | 13.6 | 29.3 | 86.3 |
| PID | errors | 0x | 1.7 | 3.0 | 4.1 | 6.2 | 10.2 |
| LineFit | errors | 0x | 2.2 | 3.2 | 5.3 | 7.0 | 10.8 |
| LineFit-Hough | errors | 0x | 1.9 | 2.8 | 4.2 | 6.5 | 10.4 |
| LineFit-RANSAC | errors | 0x | 2.1 | 3.0 | 4.4 | 6.6 | 10.5 |
| NN 5-8-2 | errors | 0x | - | 4.7 | 6.9 | 9.0 | 13.4 |
| NN-LineFit | errors | 0x | 2.0 | 2.9 | 5.4 | 29.9 | 74.4 |
| NN-map | errors | 0x | 1.8 | 2.4 | 3.2 | 4.6 | 16.3 |
| NN-map wide | errors | 0x | 4.3 | 4.7 | 4.9 | 21.1 | 81.8 |
| PID | errors | 1x | 5.5 | 5.7 | 6.6 | 8.1 | 11.5 |
| LineFit | errors | 1x | 5.0 | 6.3 | 6.9 | 8.2 | 12.2 |
| LineFit-Hough | errors | 1x | 5.1 | 5.9 | 6.3 | 8.1 | 11.7 |
| LineFit-RANSAC | errors | 1x | 5.4 | 6.1 | 6.5 | 8.2 | 11.4 |
| NN 5-8-2 | errors | 1x | 4.4 | 6.8 | 8.5 | 10.6 | 13.7 |
| NN-LineFit | errors | 1x | 6.0 | 6.0 | 12.1 | 30.0 | 75.3 |
| NN-map | errors | 1x | 5.0 | 5.6 | 5.7 | 7.3 | 19.0 |
| NN-map wide | errors | 1x | 6.0 | 6.6 | 7.0 | 22.7 | 83.7 |
| PID | errors | 2x | - | 10.1 | 10.5 | 12.3 | 14.9 |
| LineFit | errors | 2x | - | 9.9 | 10.5 | 12.4 | 15.7 |
| LineFit-Hough | errors | 2x | - | 11.9 | 10.5 | 12.1 | 15.4 |
| LineFit-RANSAC | errors | 2x | - | 11.3 | 10.8 | 12.6 | 15.1 |
| NN 5-8-2 | errors | 2x | - | 8.7 | 11.6 | 14.5 | 16.8 |
| NN-LineFit | errors | 2x | - | 9.7 | 19.2 | 33.1 | 67.7 |
| NN-map | errors | 2x | - | 9.8 | 10.5 | 12.6 | 22.4 |
| NN-map wide | errors | 2x | - | 8.8 | 13.1 | 28.5 | 84.7 |

## 3. Heading wobble: RMS heading error vs the corridor direction, deg (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.4 | 0.9 | 1.8 | 2.0 | 2.4 |
| LineFit | perfect | 0x | 0.3 | 0.7 | 1.3 | 1.5 | 2.0 |
| LineFit-Hough | perfect | 0x | 0.3 | 0.7 | 1.3 | 1.5 | 2.0 |
| LineFit-RANSAC | perfect | 0x | 0.3 | 0.7 | 1.4 | 1.6 | 2.2 |
| NN 5-8-2 | perfect | 0x | 0.3 | 0.7 | 1.7 | 2.0 | 2.6 |
| NN-LineFit | perfect | 0x | 0.6 | 1.2 | 2.3 | 3.0 | 3.5 |
| NN-map | perfect | 0x | 0.4 | 0.7 | 1.5 | 2.0 | 3.1 |
| NN-map wide | perfect | 0x | 0.4 | 0.7 | 2.1 | 3.3 | 4.1 |
| PID | perfect | 1x | 0.6 | 1.0 | 1.8 | 2.0 | 2.4 |
| LineFit | perfect | 1x | 0.4 | 0.7 | 1.4 | 1.6 | 2.0 |
| LineFit-Hough | perfect | 1x | 0.4 | 0.7 | 1.4 | 1.6 | 2.0 |
| LineFit-RANSAC | perfect | 1x | 0.4 | 0.8 | 1.4 | 1.7 | 2.2 |
| NN 5-8-2 | perfect | 1x | 0.5 | 0.8 | 1.7 | 2.1 | 2.6 |
| NN-LineFit | perfect | 1x | 0.7 | 1.3 | 2.4 | 3.2 | 3.4 |
| NN-map | perfect | 1x | 0.6 | 0.9 | 1.7 | 2.1 | 3.2 |
| NN-map wide | perfect | 1x | 0.6 | 0.9 | 2.3 | 3.5 | 4.6 |
| PID | perfect | 2x | 0.8 | 1.1 | 2.0 | 2.1 | 2.4 |
| LineFit | perfect | 2x | 0.6 | 0.8 | 1.5 | 1.6 | 2.0 |
| LineFit-Hough | perfect | 2x | 0.6 | 0.9 | 1.5 | 1.6 | 2.0 |
| LineFit-RANSAC | perfect | 2x | 0.7 | 0.9 | 1.5 | 1.7 | 2.2 |
| NN 5-8-2 | perfect | 2x | 0.7 | 0.9 | 1.8 | 2.0 | 2.6 |
| NN-LineFit | perfect | 2x | 0.8 | 1.3 | 2.9 | 3.2 | 3.5 |
| NN-map | perfect | 2x | 0.9 | 1.2 | 1.9 | 2.3 | 3.4 |
| NN-map wide | perfect | 2x | 1.0 | 1.2 | 2.6 | 3.7 | 4.9 |
| PID | errors | 0x | 1.0 | 1.6 | 2.4 | 2.7 | 3.1 |
| LineFit | errors | 0x | 1.0 | 1.6 | 2.1 | 2.6 | 3.1 |
| LineFit-Hough | errors | 0x | 0.9 | 1.3 | 1.7 | 2.1 | 2.8 |
| LineFit-RANSAC | errors | 0x | 0.9 | 1.4 | 1.9 | 2.3 | 3.3 |
| NN 5-8-2 | errors | 0x | - | 1.7 | 2.3 | 2.6 | 3.6 |
| NN-LineFit | errors | 0x | 1.3 | 1.8 | 2.5 | 3.2 | 5.2 |
| NN-map | errors | 0x | 1.0 | 1.4 | 1.9 | 2.4 | 3.5 |
| NN-map wide | errors | 0x | 1.1 | 1.5 | 2.2 | 4.0 | 5.6 |
| PID | errors | 1x | 1.4 | 2.1 | 2.7 | 2.9 | 3.1 |
| LineFit | errors | 1x | 1.5 | 2.0 | 2.3 | 2.6 | 3.2 |
| LineFit-Hough | errors | 1x | 1.4 | 1.8 | 2.0 | 2.3 | 3.0 |
| LineFit-RANSAC | errors | 1x | 1.4 | 1.8 | 2.1 | 2.6 | 3.2 |
| NN 5-8-2 | errors | 1x | 1.7 | 2.1 | 2.6 | 2.8 | 3.3 |
| NN-LineFit | errors | 1x | 1.6 | 2.1 | 3.0 | 3.9 | 4.7 |
| NN-map | errors | 1x | 1.3 | 1.7 | 2.1 | 2.6 | 3.9 |
| NN-map wide | errors | 1x | 1.5 | 1.7 | 2.5 | 4.2 | 5.6 |
| PID | errors | 2x | - | 2.4 | 3.0 | 3.2 | 3.3 |
| LineFit | errors | 2x | - | 2.6 | 2.8 | 3.0 | 3.3 |
| LineFit-Hough | errors | 2x | - | 2.4 | 2.6 | 2.8 | 3.2 |
| LineFit-RANSAC | errors | 2x | - | 2.4 | 2.7 | 3.0 | 3.4 |
| NN 5-8-2 | errors | 2x | - | 2.7 | 3.1 | 3.2 | 3.4 |
| NN-LineFit | errors | 2x | - | 2.4 | 3.5 | 4.3 | 5.3 |
| NN-map | errors | 2x | - | 2.4 | 2.8 | 3.3 | 4.4 |
| NN-map wide | errors | 2x | - | 2.3 | 3.4 | 5.0 | 6.2 |

## 4. Mean forward speed, m/s (distance along the corridor / time, non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| LineFit | perfect | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| LineFit-Hough | perfect | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| LineFit-RANSAC | perfect | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN 5-8-2 | perfect | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN-LineFit | perfect | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN-map | perfect | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN-map wide | perfect | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| PID | perfect | 1x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| LineFit | perfect | 1x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| LineFit-Hough | perfect | 1x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| LineFit-RANSAC | perfect | 1x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN 5-8-2 | perfect | 1x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN-LineFit | perfect | 1x | 0.100 | 0.100 | 0.101 | 0.100 | 0.100 |
| NN-map | perfect | 1x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN-map wide | perfect | 1x | 0.100 | 0.100 | 0.101 | 0.101 | 0.100 |
| PID | perfect | 2x | 0.099 | 0.100 | 0.100 | 0.100 | 0.099 |
| LineFit | perfect | 2x | 0.100 | 0.100 | 0.101 | 0.101 | 0.099 |
| LineFit-Hough | perfect | 2x | 0.100 | 0.100 | 0.101 | 0.101 | 0.099 |
| LineFit-RANSAC | perfect | 2x | 0.100 | 0.100 | 0.101 | 0.101 | 0.099 |
| NN 5-8-2 | perfect | 2x | 0.100 | 0.100 | 0.101 | 0.101 | 0.099 |
| NN-LineFit | perfect | 2x | 0.100 | 0.100 | 0.101 | 0.100 | 0.099 |
| NN-map | perfect | 2x | 0.100 | 0.100 | 0.101 | 0.101 | 0.099 |
| NN-map wide | perfect | 2x | 0.099 | 0.100 | 0.101 | 0.101 | 0.099 |
| PID | errors | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| LineFit | errors | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| LineFit-Hough | errors | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| LineFit-RANSAC | errors | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN 5-8-2 | errors | 0x | - | 0.100 | 0.100 | 0.100 | 0.100 |
| NN-LineFit | errors | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN-map | errors | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| NN-map wide | errors | 0x | 0.100 | 0.100 | 0.100 | 0.100 | 0.100 |
| PID | errors | 1x | 0.100 | 0.100 | 0.099 | 0.099 | 0.099 |
| LineFit | errors | 1x | 0.100 | 0.100 | 0.099 | 0.099 | 0.100 |
| LineFit-Hough | errors | 1x | 0.099 | 0.100 | 0.099 | 0.099 | 0.100 |
| LineFit-RANSAC | errors | 1x | 0.099 | 0.100 | 0.099 | 0.099 | 0.100 |
| NN 5-8-2 | errors | 1x | 0.100 | 0.100 | 0.099 | 0.099 | 0.100 |
| NN-LineFit | errors | 1x | 0.099 | 0.099 | 0.099 | 0.099 | 0.100 |
| NN-map | errors | 1x | 0.099 | 0.100 | 0.099 | 0.099 | 0.100 |
| NN-map wide | errors | 1x | 0.099 | 0.100 | 0.099 | 0.099 | 0.100 |
| PID | errors | 2x | - | 0.098 | 0.098 | 0.097 | 0.099 |
| LineFit | errors | 2x | - | 0.097 | 0.098 | 0.098 | 0.099 |
| LineFit-Hough | errors | 2x | - | 0.099 | 0.098 | 0.098 | 0.099 |
| LineFit-RANSAC | errors | 2x | - | 0.099 | 0.098 | 0.098 | 0.100 |
| NN 5-8-2 | errors | 2x | - | 0.096 | 0.098 | 0.098 | 0.100 |
| NN-LineFit | errors | 2x | - | 0.101 | 0.098 | 0.098 | 0.100 |
| NN-map | errors | 2x | - | 0.098 | 0.098 | 0.098 | 0.100 |
| NN-map wide | errors | 2x | - | 0.098 | 0.098 | 0.098 | 0.099 |

## 5. Time to settle, s: median (in brackets: % of non-crashed runs that settled at all)

Settled = |distance from centre| <= 10 mm, held for 1 s. 'never' = more than half of the runs never settled.

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 2.4 (100 %) | 4.4 (100 %) |
| LineFit | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 1.5 (100 %) | 3.1 (100 %) | 5.3 (100 %) |
| LineFit-Hough | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 1.4 (100 %) | 3.2 (100 %) | 5.3 (100 %) |
| LineFit-RANSAC | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 1.1 (100 %) | 1.9 (100 %) | 3.7 (100 %) |
| NN 5-8-2 | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.5 (100 %) | 2.0 (100 %) | 3.1 (100 %) |
| NN-LineFit | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 1.7 (90 %) | never (25 %) | 60.2 (60 %) |
| NN-map | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 1.5 (100 %) | 3.8 (97 %) |
| NN-map wide | perfect | 0x | 0.0 (100 %) | 0.1 (100 %) | 1.5 (100 %) | never (40 %) | never (2 %) |
| PID | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 2.2 (97 %) | 4.4 (97 %) |
| LineFit | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 1.1 (100 %) | 3.0 (98 %) | 6.0 (98 %) |
| LineFit-Hough | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 1.2 (100 %) | 2.7 (98 %) | 6.0 (98 %) |
| LineFit-RANSAC | perfect | 1x | 0.0 (100 %) | 0.1 (98 %) | 1.0 (100 %) | 2.0 (97 %) | 4.2 (95 %) |
| NN 5-8-2 | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.5 (100 %) | 1.9 (97 %) | 3.5 (92 %) |
| NN-LineFit | perfect | 1x | 0.0 (100 %) | 0.2 (100 %) | 2.3 (88 %) | never (31 %) | never (34 %) |
| NN-map | perfect | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.5 (100 %) | 1.5 (97 %) | 3.8 (100 %) |
| NN-map wide | perfect | 1x | 0.0 (100 %) | 0.1 (98 %) | 1.9 (96 %) | never (43 %) | never (2 %) |
| PID | perfect | 2x | 0.0 (100 %) | 0.0 (100 %) | 0.6 (95 %) | 2.4 (90 %) | 4.8 (87 %) |
| LineFit | perfect | 2x | 0.0 (92 %) | 0.1 (95 %) | 0.9 (95 %) | 2.6 (85 %) | 6.3 (83 %) |
| LineFit-Hough | perfect | 2x | 0.0 (89 %) | 0.0 (94 %) | 1.0 (95 %) | 3.0 (83 %) | 6.5 (82 %) |
| LineFit-RANSAC | perfect | 2x | 0.0 (92 %) | 0.1 (95 %) | 0.8 (97 %) | 2.3 (87 %) | 4.3 (82 %) |
| NN 5-8-2 | perfect | 2x | 0.0 (94 %) | 0.1 (95 %) | 0.5 (93 %) | 2.0 (90 %) | 3.5 (88 %) |
| NN-LineFit | perfect | 2x | 0.0 (100 %) | 0.2 (89 %) | 6.6 (87 %) | never (47 %) | never (31 %) |
| NN-map | perfect | 2x | 0.0 (91 %) | 0.1 (95 %) | 0.7 (93 %) | 1.9 (85 %) | 3.5 (83 %) |
| NN-map wide | perfect | 2x | 0.0 (91 %) | 0.0 (95 %) | 2.0 (90 %) | never (41 %) | never (4 %) |
| PID | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.6 (100 %) | 2.5 (100 %) | 4.2 (100 %) |
| LineFit | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.9 (100 %) | 2.6 (100 %) | 5.3 (100 %) |
| LineFit-Hough | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.9 (100 %) | 2.9 (100 %) | 5.2 (100 %) |
| LineFit-RANSAC | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.5 (100 %) | 2.0 (100 %) | 3.4 (100 %) |
| NN 5-8-2 | errors | 0x | - | 0.2 (100 %) | 0.6 (100 %) | 2.0 (100 %) | 3.3 (100 %) |
| NN-LineFit | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 1.9 (100 %) | never (43 %) | never (33 %) |
| NN-map | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.8 (100 %) | 1.4 (100 %) | 4.1 (100 %) |
| NN-map wide | errors | 0x | 0.0 (100 %) | 0.2 (100 %) | 0.6 (100 %) | 50.1 (79 %) | never (14 %) |
| PID | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 0.6 (100 %) | 2.2 (100 %) | 3.7 (100 %) |
| LineFit | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 2.3 (100 %) | 1.8 (100 %) | 4.8 (100 %) |
| LineFit-Hough | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 2.3 (100 %) | 2.6 (100 %) | 4.8 (100 %) |
| LineFit-RANSAC | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 1.5 (100 %) | 2.0 (100 %) | 3.5 (100 %) |
| NN 5-8-2 | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 0.6 (100 %) | 2.1 (100 %) | 3.1 (100 %) |
| NN-LineFit | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 1.7 (96 %) | 52.2 (54 %) | never (29 %) |
| NN-map | errors | 1x | 0.0 (100 %) | 0.2 (100 %) | 0.8 (100 %) | 1.7 (100 %) | 4.5 (100 %) |
| NN-map wide | errors | 1x | 0.0 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 9.3 (91 %) | never (0 %) |
| PID | errors | 2x | - | 0.0 (100 %) | 0.8 (100 %) | 2.1 (100 %) | 3.3 (100 %) |
| LineFit | errors | 2x | - | 0.2 (100 %) | 2.3 (100 %) | 2.9 (100 %) | 5.1 (98 %) |
| LineFit-Hough | errors | 2x | - | 0.3 (100 %) | 2.4 (100 %) | 3.5 (100 %) | 5.7 (98 %) |
| LineFit-RANSAC | errors | 2x | - | 0.0 (100 %) | 1.6 (100 %) | 2.3 (100 %) | 3.7 (100 %) |
| NN 5-8-2 | errors | 2x | - | 0.0 (100 %) | 0.8 (100 %) | 2.0 (100 %) | 3.2 (100 %) |
| NN-LineFit | errors | 2x | - | 0.0 (100 %) | 2.6 (100 %) | 11.2 (86 %) | never (41 %) |
| NN-map | errors | 2x | - | 0.1 (100 %) | 0.9 (100 %) | 1.9 (100 %) | 5.7 (98 %) |
| NN-map wide | errors | 2x | - | 0.1 (100 %) | 1.0 (100 %) | 8.0 (93 %) | never (12 %) |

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
