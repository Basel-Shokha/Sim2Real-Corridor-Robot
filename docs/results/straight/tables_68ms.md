# Straight corridors: full tables, 68 ms control tick

Every cell: 3 seeds x 10 runs x 2 tracks (forward + reversed) = 60 runs. Centring, heading, speed and settle use only the runs that did NOT crash. Definitions: `tools/straight/straight_report.py` and the README.

## 1. Crash % (± std between the 3 seeds)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 0x | 10.0 ± 4.1 | 53.3 ± 10.3 | 58.3 ± 13.1 | 21.7 ± 6.2 | 11.7 ± 6.2 |
| NN-map | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 0x | 0.0 ± 0.0 | 0.0 ± 0.0 | 21.7 ± 2.4 | 23.3 ± 11.8 | 8.3 ± 4.7 |
| PID | perfect | 1x | 1.7 ± 2.4 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | perfect | 1x | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 1x | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 1x | 1.7 ± 2.4 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 1x | 25.0 ± 4.1 | 46.7 ± 8.5 | 50.0 ± 14.7 | 16.7 ± 4.7 | 15.0 ± 8.2 |
| NN-map | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 1x | 0.0 ± 0.0 | 0.0 ± 0.0 | 16.7 ± 2.4 | 23.3 ± 6.2 | 8.3 ± 4.7 |
| PID | perfect | 2x | 28.3 ± 10.3 | 6.7 ± 6.2 | 3.3 ± 2.4 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit | perfect | 2x | 26.7 ± 8.5 | 5.0 ± 4.1 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | perfect | 2x | 26.7 ± 4.7 | 6.7 ± 6.2 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | perfect | 2x | 25.0 ± 4.1 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | perfect | 2x | 36.7 ± 6.2 | 41.7 ± 13.1 | 48.3 ± 6.2 | 18.3 ± 2.4 | 16.7 ± 6.2 |
| NN-map | perfect | 2x | 30.0 ± 7.1 | 5.0 ± 4.1 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | perfect | 2x | 26.7 ± 8.5 | 3.3 ± 4.7 | 16.7 ± 8.5 | 26.7 ± 2.4 | 15.0 ± 8.2 |
| PID | errors | 0x | 1.7 ± 2.4 | 8.3 ± 8.5 | 8.3 ± 6.2 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit | errors | 0x | 6.7 ± 4.7 | 0.0 ± 0.0 | 0.0 ± 0.0 | 3.3 ± 2.4 | 1.7 ± 2.4 |
| LineFit-Hough | errors | 0x | 45.0 ± 4.1 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 0x | 3.3 ± 2.4 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | errors | 0x | 13.3 ± 4.7 | 58.3 ± 10.3 | 65.0 ± 7.1 | 26.7 ± 6.2 | 30.0 ± 7.1 |
| NN-map | errors | 0x | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 13.3 ± 2.4 |
| NN-map wide | errors | 0x | 50.0 ± 0.0 | 0.0 ± 0.0 | 15.0 ± 7.1 | 26.7 ± 2.4 | 16.7 ± 2.4 |
| PID | errors | 1x | 81.7 ± 2.4 | 30.0 ± 10.8 | 8.3 ± 2.4 | 1.7 ± 2.4 | 1.7 ± 2.4 |
| LineFit | errors | 1x | 86.7 ± 2.4 | 26.7 ± 6.2 | 0.0 ± 0.0 | 5.0 ± 7.1 | 3.3 ± 2.4 |
| LineFit-Hough | errors | 1x | 85.0 ± 7.1 | 28.3 ± 9.4 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| NN 5-8-2 | errors | 1x | 93.3 ± 2.4 | 25.0 ± 4.1 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | errors | 1x | 81.7 ± 6.2 | 65.0 ± 14.7 | 71.7 ± 4.7 | 35.0 ± 4.1 | 25.0 ± 7.1 |
| NN-map | errors | 1x | 81.7 ± 2.4 | 35.0 ± 12.2 | 0.0 ± 0.0 | 0.0 ± 0.0 | 21.7 ± 10.3 |
| NN-map wide | errors | 1x | 85.0 ± 0.0 | 30.0 ± 10.8 | 13.3 ± 8.5 | 31.7 ± 8.5 | 23.3 ± 6.2 |
| PID | errors | 2x | 100.0 ± 0.0 | 86.7 ± 2.4 | 13.3 ± 6.2 | 6.7 ± 6.2 | 0.0 ± 0.0 |
| LineFit | errors | 2x | 100.0 ± 0.0 | 81.7 ± 2.4 | 11.7 ± 6.2 | 5.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | errors | 2x | 100.0 ± 0.0 | 83.3 ± 2.4 | 10.0 ± 0.0 | 3.3 ± 2.4 | 3.3 ± 4.7 |
| NN 5-8-2 | errors | 2x | 100.0 ± 0.0 | 85.0 ± 4.1 | 15.0 ± 4.1 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| NN-LineFit | errors | 2x | 100.0 ± 0.0 | 93.3 ± 6.2 | 80.0 ± 7.1 | 50.0 ± 0.0 | 28.3 ± 4.7 |
| NN-map | errors | 2x | 100.0 ± 0.0 | 88.3 ± 8.5 | 15.0 ± 8.2 | 10.0 ± 0.0 | 23.3 ± 12.5 |
| NN-map wide | errors | 2x | 100.0 ± 0.0 | 88.3 ± 4.7 | 28.3 ± 6.2 | 38.3 ± 8.5 | 40.0 ± 8.2 |

## 2a. Centring: mean |distance from the centre line|, mm (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 1.7 | 1.9 | 2.7 | 3.0 | 4.2 |
| LineFit | perfect | 0x | 1.8 | 1.9 | 2.2 | 2.7 | 3.6 |
| LineFit-Hough | perfect | 0x | 2.5 | 2.6 | 2.9 | 3.4 | 4.6 |
| NN 5-8-2 | perfect | 0x | 3.3 | 3.9 | 5.4 | 6.9 | 9.2 |
| NN-LineFit | perfect | 0x | 2.1 | 2.3 | 10.9 | 36.6 | 74.3 |
| NN-map | perfect | 0x | 1.3 | 1.2 | 1.4 | 1.9 | 46.9 |
| NN-map wide | perfect | 0x | 4.0 | 4.2 | 4.8 | 20.2 | 74.0 |
| PID | perfect | 1x | 5.0 | 5.1 | 5.7 | 6.1 | 6.9 |
| LineFit | perfect | 1x | 5.3 | 5.4 | 5.5 | 5.8 | 6.4 |
| LineFit-Hough | perfect | 1x | 5.5 | 5.6 | 5.5 | 5.9 | 6.8 |
| NN 5-8-2 | perfect | 1x | 5.1 | 5.5 | 5.5 | 6.6 | 10.6 |
| NN-LineFit | perfect | 1x | 5.1 | 5.3 | 15.8 | 34.7 | 64.1 |
| NN-map | perfect | 1x | 5.2 | 5.1 | 4.8 | 5.4 | 46.4 |
| NN-map wide | perfect | 1x | 5.5 | 5.7 | 7.2 | 22.5 | 78.8 |
| PID | perfect | 2x | 9.4 | 9.8 | 9.9 | 10.4 | 10.9 |
| LineFit | perfect | 2x | 9.8 | 10.3 | 9.7 | 10.0 | 10.5 |
| LineFit-Hough | perfect | 2x | 10.2 | 10.1 | 9.9 | 10.1 | 10.7 |
| NN 5-8-2 | perfect | 2x | 10.0 | 10.0 | 9.6 | 10.5 | 14.9 |
| NN-LineFit | perfect | 2x | 10.2 | 12.0 | 27.8 | 35.7 | 59.5 |
| NN-map | perfect | 2x | 9.6 | 10.1 | 9.5 | 10.4 | 48.0 |
| NN-map wide | perfect | 2x | 9.3 | 10.1 | 11.7 | 26.6 | 82.7 |
| PID | errors | 0x | 1.9 | 2.4 | 3.4 | 4.5 | 6.2 |
| LineFit | errors | 0x | 2.1 | 2.7 | 3.5 | 4.4 | 9.4 |
| LineFit-Hough | errors | 0x | 2.3 | 2.9 | 3.3 | 4.4 | 5.8 |
| NN 5-8-2 | errors | 0x | 3.1 | 4.0 | 5.4 | 6.8 | 10.2 |
| NN-LineFit | errors | 0x | 1.9 | 2.4 | 8.7 | 34.7 | 68.2 |
| NN-map | errors | 0x | 1.5 | 1.9 | 2.4 | 3.2 | 34.0 |
| NN-map wide | errors | 0x | 3.8 | 4.4 | 4.9 | 20.6 | 77.2 |
| PID | errors | 1x | 4.8 | 5.0 | 5.2 | 6.2 | 8.0 |
| LineFit | errors | 1x | 4.8 | 5.2 | 5.5 | 6.2 | 7.7 |
| LineFit-Hough | errors | 1x | 4.4 | 5.2 | 5.2 | 6.1 | 7.6 |
| NN 5-8-2 | errors | 1x | 3.7 | 5.6 | 6.6 | 8.5 | 11.0 |
| NN-LineFit | errors | 1x | 4.1 | 5.0 | 12.6 | 34.2 | 68.5 |
| NN-map | errors | 1x | 4.2 | 4.8 | 4.6 | 5.9 | 30.7 |
| NN-map wide | errors | 1x | 5.5 | 5.8 | 6.9 | 23.1 | 81.3 |
| PID | errors | 2x | - | 7.1 | 9.1 | 9.9 | 11.7 |
| LineFit | errors | 2x | - | 8.2 | 9.1 | 10.0 | 11.1 |
| LineFit-Hough | errors | 2x | - | 7.9 | 9.1 | 9.8 | 11.4 |
| NN 5-8-2 | errors | 2x | - | 7.4 | 9.8 | 12.4 | 14.3 |
| NN-LineFit | errors | 2x | - | 8.5 | 17.0 | 31.9 | 63.9 |
| NN-map | errors | 2x | - | 8.2 | 8.8 | 10.6 | 32.3 |
| NN-map wide | errors | 2x | - | 7.9 | 10.7 | 26.4 | 83.3 |

## 2b. Centring: RMS distance from the centre line, mm (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 2.1 | 2.7 | 4.6 | 6.4 | 11.9 |
| LineFit | perfect | 0x | 2.1 | 2.3 | 3.2 | 4.9 | 8.8 |
| LineFit-Hough | perfect | 0x | 3.2 | 3.3 | 4.0 | 5.5 | 9.5 |
| NN 5-8-2 | perfect | 0x | 3.3 | 3.9 | 5.8 | 8.0 | 13.1 |
| NN-LineFit | perfect | 0x | 2.3 | 2.8 | 13.4 | 37.9 | 83.2 |
| NN-map | perfect | 0x | 1.8 | 1.7 | 2.6 | 4.5 | 68.0 |
| NN-map wide | perfect | 0x | 4.1 | 4.3 | 5.9 | 21.3 | 75.0 |
| PID | perfect | 1x | 6.2 | 6.4 | 7.3 | 8.5 | 12.7 |
| LineFit | perfect | 1x | 6.8 | 6.8 | 6.8 | 7.8 | 10.6 |
| LineFit-Hough | perfect | 1x | 7.0 | 7.0 | 6.9 | 7.9 | 11.0 |
| NN 5-8-2 | perfect | 1x | 6.2 | 6.8 | 7.1 | 8.9 | 14.8 |
| NN-LineFit | perfect | 1x | 6.1 | 6.5 | 20.2 | 36.5 | 73.0 |
| NN-map | perfect | 1x | 6.5 | 6.3 | 6.1 | 7.4 | 66.1 |
| NN-map wide | perfect | 1x | 7.0 | 7.2 | 9.3 | 24.9 | 80.5 |
| PID | perfect | 2x | 11.5 | 12.0 | 12.3 | 13.1 | 15.6 |
| LineFit | perfect | 2x | 11.9 | 12.6 | 12.0 | 12.6 | 14.4 |
| LineFit-Hough | perfect | 2x | 12.4 | 12.4 | 12.1 | 12.7 | 14.6 |
| NN 5-8-2 | perfect | 2x | 12.0 | 12.1 | 12.1 | 13.7 | 19.3 |
| NN-LineFit | perfect | 2x | 12.7 | 15.8 | 32.1 | 39.1 | 67.3 |
| NN-map | perfect | 2x | 11.9 | 12.3 | 11.7 | 13.3 | 65.4 |
| NN-map wide | perfect | 2x | 11.6 | 12.6 | 15.4 | 31.8 | 85.2 |
| PID | errors | 0x | 2.4 | 3.3 | 5.1 | 7.2 | 13.0 |
| LineFit | errors | 0x | 2.6 | 3.5 | 4.9 | 6.7 | 13.5 |
| LineFit-Hough | errors | 0x | 2.9 | 3.7 | 4.6 | 6.8 | 10.4 |
| NN 5-8-2 | errors | 0x | 3.4 | 4.5 | 6.2 | 8.4 | 13.9 |
| NN-LineFit | errors | 0x | 2.3 | 3.1 | 11.8 | 36.1 | 78.4 |
| NN-map | errors | 0x | 2.0 | 2.5 | 3.6 | 5.5 | 55.6 |
| NN-map wide | errors | 0x | 4.2 | 4.9 | 6.1 | 22.2 | 78.4 |
| PID | errors | 1x | 5.9 | 6.3 | 6.9 | 8.7 | 13.4 |
| LineFit | errors | 1x | 6.0 | 6.6 | 7.0 | 8.6 | 11.7 |
| LineFit-Hough | errors | 1x | 5.5 | 6.5 | 6.7 | 8.4 | 11.6 |
| NN 5-8-2 | errors | 1x | 4.7 | 6.9 | 8.2 | 10.7 | 14.9 |
| NN-LineFit | errors | 1x | 5.3 | 6.3 | 16.7 | 36.2 | 76.0 |
| NN-map | errors | 1x | 5.4 | 6.0 | 6.0 | 8.0 | 48.3 |
| NN-map wide | errors | 1x | 6.8 | 7.2 | 8.8 | 26.0 | 83.1 |
| PID | errors | 2x | - | 9.0 | 11.4 | 12.7 | 16.7 |
| LineFit | errors | 2x | - | 10.4 | 11.4 | 12.9 | 14.9 |
| LineFit-Hough | errors | 2x | - | 10.0 | 11.4 | 12.6 | 15.4 |
| NN 5-8-2 | errors | 2x | - | 9.2 | 12.5 | 15.6 | 18.7 |
| NN-LineFit | errors | 2x | - | 10.7 | 21.2 | 35.8 | 71.0 |
| NN-map | errors | 2x | - | 10.5 | 11.1 | 13.7 | 46.1 |
| NN-map wide | errors | 2x | - | 9.9 | 13.9 | 31.8 | 85.9 |

## 3. Heading wobble: RMS heading error vs the corridor direction, deg (non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.5 | 1.1 | 2.3 | 2.6 | 2.9 |
| LineFit | perfect | 0x | 0.4 | 0.8 | 1.3 | 1.6 | 2.2 |
| LineFit-Hough | perfect | 0x | 0.4 | 0.9 | 1.4 | 1.6 | 2.1 |
| NN 5-8-2 | perfect | 0x | 0.3 | 0.7 | 1.8 | 2.3 | 2.9 |
| NN-LineFit | perfect | 0x | 0.6 | 1.2 | 2.3 | 3.7 | 4.0 |
| NN-map | perfect | 0x | 0.4 | 0.8 | 1.7 | 2.2 | 4.1 |
| NN-map wide | perfect | 0x | 0.5 | 0.9 | 2.3 | 3.6 | 5.4 |
| PID | perfect | 1x | 0.7 | 1.1 | 2.2 | 2.5 | 2.8 |
| LineFit | perfect | 1x | 0.5 | 0.9 | 1.4 | 1.6 | 2.1 |
| LineFit-Hough | perfect | 1x | 0.5 | 0.9 | 1.4 | 1.6 | 2.1 |
| NN 5-8-2 | perfect | 1x | 0.5 | 0.8 | 1.8 | 2.3 | 2.9 |
| NN-LineFit | perfect | 1x | 0.7 | 1.4 | 2.6 | 3.7 | 3.8 |
| NN-map | perfect | 1x | 0.5 | 0.9 | 1.7 | 2.3 | 4.1 |
| NN-map wide | perfect | 1x | 0.6 | 1.0 | 2.6 | 3.9 | 5.3 |
| PID | perfect | 2x | 0.9 | 1.2 | 2.3 | 2.5 | 2.8 |
| LineFit | perfect | 2x | 0.7 | 1.0 | 1.5 | 1.6 | 2.1 |
| LineFit-Hough | perfect | 2x | 0.7 | 1.0 | 1.5 | 1.6 | 2.1 |
| NN 5-8-2 | perfect | 2x | 0.8 | 1.0 | 1.9 | 2.3 | 2.9 |
| NN-LineFit | perfect | 2x | 0.9 | 1.5 | 3.0 | 3.5 | 3.9 |
| NN-map | perfect | 2x | 0.8 | 1.1 | 1.9 | 2.5 | 4.3 |
| NN-map wide | perfect | 2x | 0.9 | 1.2 | 3.0 | 4.0 | 5.2 |
| PID | errors | 0x | 0.8 | 1.5 | 2.5 | 2.8 | 3.4 |
| LineFit | errors | 0x | 0.9 | 1.5 | 1.9 | 2.2 | 99.3 |
| LineFit-Hough | errors | 0x | 0.9 | 1.3 | 1.7 | 1.9 | 3.3 |
| NN 5-8-2 | errors | 0x | 1.1 | 1.5 | 2.2 | 2.5 | 3.4 |
| NN-LineFit | errors | 0x | 1.1 | 1.6 | 2.5 | 3.9 | 5.0 |
| NN-map | errors | 0x | 0.7 | 1.1 | 1.9 | 2.6 | 4.2 |
| NN-map wide | errors | 0x | 1.1 | 1.4 | 2.6 | 4.1 | 5.9 |
| PID | errors | 1x | 1.3 | 1.8 | 2.6 | 2.9 | 3.3 |
| LineFit | errors | 1x | 1.5 | 1.9 | 2.2 | 2.5 | 3.4 |
| LineFit-Hough | errors | 1x | 1.3 | 1.7 | 1.9 | 2.3 | 3.1 |
| NN 5-8-2 | errors | 1x | 1.5 | 1.9 | 2.4 | 2.7 | 3.4 |
| NN-LineFit | errors | 1x | 1.5 | 1.9 | 3.1 | 4.0 | 4.9 |
| NN-map | errors | 1x | 1.2 | 1.6 | 2.2 | 2.8 | 4.8 |
| NN-map wide | errors | 1x | 1.5 | 1.8 | 2.9 | 4.5 | 6.0 |
| PID | errors | 2x | - | 2.5 | 3.0 | 3.2 | 3.5 |
| LineFit | errors | 2x | - | 2.5 | 2.7 | 3.1 | 3.2 |
| LineFit-Hough | errors | 2x | - | 2.3 | 2.5 | 2.7 | 3.2 |
| NN 5-8-2 | errors | 2x | - | 2.5 | 2.9 | 3.2 | 3.5 |
| NN-LineFit | errors | 2x | - | 2.3 | 3.5 | 4.5 | 5.1 |
| NN-map | errors | 2x | - | 2.4 | 2.8 | 3.4 | 5.5 |
| NN-map wide | errors | 2x | - | 2.5 | 3.7 | 5.2 | 6.4 |

## 4. Mean forward speed, m/s (distance along the corridor / time, non-crashed runs)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.107 | 0.107 | 0.107 | 0.107 | 0.107 |
| LineFit | perfect | 0x | 0.107 | 0.107 | 0.107 | 0.107 | 0.106 |
| LineFit-Hough | perfect | 0x | 0.107 | 0.107 | 0.107 | 0.107 | 0.106 |
| NN 5-8-2 | perfect | 0x | 0.099 | 0.101 | 0.104 | 0.106 | 0.106 |
| NN-LineFit | perfect | 0x | 0.100 | 0.099 | 0.084 | 0.100 | 0.102 |
| NN-map | perfect | 0x | 0.107 | 0.107 | 0.107 | 0.107 | 0.106 |
| NN-map wide | perfect | 0x | 0.106 | 0.106 | 0.105 | 0.102 | 0.102 |
| PID | perfect | 1x | 0.100 | 0.100 | 0.100 | 0.100 | 0.099 |
| LineFit | perfect | 1x | 0.102 | 0.102 | 0.102 | 0.102 | 0.102 |
| LineFit-Hough | perfect | 1x | 0.103 | 0.103 | 0.103 | 0.103 | 0.102 |
| NN 5-8-2 | perfect | 1x | 0.095 | 0.098 | 0.101 | 0.102 | 0.102 |
| NN-LineFit | perfect | 1x | 0.095 | 0.094 | 0.092 | 0.095 | 0.097 |
| NN-map | perfect | 1x | 0.103 | 0.103 | 0.102 | 0.103 | 0.102 |
| NN-map wide | perfect | 1x | 0.100 | 0.101 | 0.101 | 0.099 | 0.098 |
| PID | perfect | 2x | 0.093 | 0.093 | 0.093 | 0.093 | 0.092 |
| LineFit | perfect | 2x | 0.097 | 0.097 | 0.098 | 0.098 | 0.096 |
| LineFit-Hough | perfect | 2x | 0.097 | 0.098 | 0.098 | 0.098 | 0.097 |
| NN 5-8-2 | perfect | 2x | 0.090 | 0.093 | 0.097 | 0.098 | 0.098 |
| NN-LineFit | perfect | 2x | 0.088 | 0.088 | 0.089 | 0.091 | 0.092 |
| NN-map | perfect | 2x | 0.097 | 0.098 | 0.098 | 0.098 | 0.097 |
| NN-map wide | perfect | 2x | 0.094 | 0.094 | 0.096 | 0.095 | 0.093 |
| PID | errors | 0x | 0.106 | 0.106 | 0.106 | 0.105 | 0.105 |
| LineFit | errors | 0x | 0.106 | 0.105 | 0.105 | 0.104 | 0.080 |
| LineFit-Hough | errors | 0x | 0.106 | 0.106 | 0.106 | 0.105 | 0.104 |
| NN 5-8-2 | errors | 0x | 0.098 | 0.101 | 0.104 | 0.105 | 0.105 |
| NN-LineFit | errors | 0x | 0.099 | 0.098 | 0.085 | 0.099 | 0.100 |
| NN-map | errors | 0x | 0.106 | 0.106 | 0.106 | 0.106 | 0.105 |
| NN-map wide | errors | 0x | 0.104 | 0.105 | 0.104 | 0.102 | 0.102 |
| PID | errors | 1x | 0.099 | 0.099 | 0.098 | 0.098 | 0.098 |
| LineFit | errors | 1x | 0.101 | 0.101 | 0.100 | 0.099 | 0.099 |
| LineFit-Hough | errors | 1x | 0.101 | 0.101 | 0.101 | 0.100 | 0.100 |
| NN 5-8-2 | errors | 1x | 0.093 | 0.096 | 0.099 | 0.100 | 0.102 |
| NN-LineFit | errors | 1x | 0.093 | 0.090 | 0.087 | 0.094 | 0.097 |
| NN-map | errors | 1x | 0.101 | 0.102 | 0.101 | 0.101 | 0.101 |
| NN-map wide | errors | 1x | 0.098 | 0.099 | 0.099 | 0.097 | 0.097 |
| PID | errors | 2x | - | 0.091 | 0.090 | 0.090 | 0.091 |
| LineFit | errors | 2x | - | 0.095 | 0.094 | 0.094 | 0.095 |
| LineFit-Hough | errors | 2x | - | 0.096 | 0.095 | 0.095 | 0.096 |
| NN 5-8-2 | errors | 2x | - | 0.090 | 0.094 | 0.095 | 0.097 |
| NN-LineFit | errors | 2x | - | 0.088 | 0.084 | 0.087 | 0.092 |
| NN-map | errors | 2x | - | 0.094 | 0.095 | 0.095 | 0.097 |
| NN-map wide | errors | 2x | - | 0.090 | 0.092 | 0.090 | 0.092 |

## 5. Time to settle, s: median (in brackets: % of non-crashed runs that settled at all)

Settled = |distance from centre| <= 10 mm, held for 1 s. 'never' = more than half of the runs never settled.

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0.1 (100 %) | 0.1 (100 %) | 3.7 (100 %) | 3.7 (100 %) | 4.2 (100 %) |
| LineFit | perfect | 0x | 0.1 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 2.2 (100 %) | 3.7 (100 %) |
| LineFit-Hough | perfect | 0x | 0.1 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 2.1 (100 %) | 4.9 (100 %) |
| NN 5-8-2 | perfect | 0x | 0.1 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 1.8 (100 %) | 3.0 (100 %) |
| NN-LineFit | perfect | 0x | 0.1 (100 %) | 0.2 (100 %) | 5.4 (96 %) | never (30 %) | never (42 %) |
| NN-map | perfect | 0x | 0.1 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 2.0 (100 %) | 13.6 (60 %) |
| NN-map wide | perfect | 0x | 0.1 (100 %) | 0.1 (100 %) | 3.6 (100 %) | never (28 %) | never (4 %) |
| PID | perfect | 1x | 0.1 (100 %) | 0.1 (100 %) | 3.1 (98 %) | 3.6 (98 %) | 4.7 (100 %) |
| LineFit | perfect | 1x | 0.1 (100 %) | 0.1 (100 %) | 0.8 (100 %) | 2.0 (98 %) | 4.5 (97 %) |
| LineFit-Hough | perfect | 1x | 0.1 (100 %) | 0.1 (100 %) | 0.8 (100 %) | 2.4 (97 %) | 5.3 (97 %) |
| NN 5-8-2 | perfect | 1x | 0.1 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 1.7 (98 %) | 3.4 (98 %) |
| NN-LineFit | perfect | 1x | 0.1 (100 %) | 0.4 (97 %) | 7.3 (77 %) | never (30 %) | never (24 %) |
| NN-map | perfect | 1x | 0.1 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 2.0 (98 %) | 12.2 (60 %) |
| NN-map wide | perfect | 1x | 0.1 (100 %) | 0.1 (100 %) | 4.0 (96 %) | never (30 %) | never (7 %) |
| PID | perfect | 2x | 0.1 (100 %) | 0.1 (100 %) | 2.9 (91 %) | 3.7 (95 %) | 5.7 (90 %) |
| LineFit | perfect | 2x | 0.1 (98 %) | 0.1 (95 %) | 0.7 (100 %) | 2.4 (88 %) | 5.1 (87 %) |
| LineFit-Hough | perfect | 2x | 0.1 (98 %) | 0.1 (96 %) | 0.7 (100 %) | 2.8 (88 %) | 6.2 (87 %) |
| NN 5-8-2 | perfect | 2x | 0.1 (96 %) | 0.1 (95 %) | 0.7 (92 %) | 2.0 (92 %) | 4.2 (90 %) |
| NN-LineFit | perfect | 2x | 0.1 (100 %) | 0.4 (91 %) | 14.1 (52 %) | never (49 %) | never (24 %) |
| NN-map | perfect | 2x | 0.1 (100 %) | 0.1 (100 %) | 0.9 (95 %) | 2.4 (88 %) | 55.7 (53 %) |
| NN-map wide | perfect | 2x | 0.1 (98 %) | 0.1 (98 %) | 4.4 (88 %) | never (36 %) | never (10 %) |
| PID | errors | 0x | 0.1 (100 %) | 0.1 (100 %) | 1.6 (100 %) | 2.8 (100 %) | 4.5 (100 %) |
| LineFit | errors | 0x | 0.1 (100 %) | 0.1 (100 %) | 1.1 (100 %) | 1.7 (100 %) | 3.5 (100 %) |
| LineFit-Hough | errors | 0x | 0.1 (100 %) | 0.1 (100 %) | 1.1 (100 %) | 1.8 (100 %) | 4.1 (100 %) |
| NN 5-8-2 | errors | 0x | 0.1 (100 %) | 0.1 (100 %) | 0.6 (100 %) | 2.1 (100 %) | 4.0 (100 %) |
| NN-LineFit | errors | 0x | 0.1 (100 %) | 0.2 (100 %) | 1.5 (100 %) | never (16 %) | never (40 %) |
| NN-map | errors | 0x | 0.1 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 2.3 (100 %) | 13.2 (79 %) |
| NN-map wide | errors | 0x | 0.1 (100 %) | 0.1 (100 %) | 3.1 (100 %) | 39.1 (82 %) | never (4 %) |
| PID | errors | 1x | 0.1 (100 %) | 0.1 (100 %) | 1.2 (100 %) | 2.7 (100 %) | 4.7 (100 %) |
| LineFit | errors | 1x | 0.1 (100 %) | 0.1 (100 %) | 1.1 (100 %) | 1.9 (100 %) | 3.7 (100 %) |
| LineFit-Hough | errors | 1x | 0.1 (100 %) | 0.1 (100 %) | 1.1 (100 %) | 2.0 (100 %) | 4.2 (100 %) |
| NN 5-8-2 | errors | 1x | 0.1 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 2.1 (100 %) | 3.7 (100 %) |
| NN-LineFit | errors | 1x | 0.1 (100 %) | 0.1 (100 %) | 1.4 (100 %) | never (31 %) | never (38 %) |
| NN-map | errors | 1x | 0.1 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 2.7 (100 %) | 15.3 (91 %) |
| NN-map wide | errors | 1x | 0.1 (100 %) | 0.1 (100 %) | 3.1 (100 %) | 22.4 (88 %) | never (2 %) |
| PID | errors | 2x | - | 0.1 (100 %) | 1.2 (100 %) | 2.9 (100 %) | 5.0 (98 %) |
| LineFit | errors | 2x | - | 0.3 (100 %) | 1.6 (100 %) | 2.3 (100 %) | 4.5 (100 %) |
| LineFit-Hough | errors | 2x | - | 0.2 (100 %) | 1.6 (100 %) | 2.6 (100 %) | 4.5 (98 %) |
| NN 5-8-2 | errors | 2x | - | 0.4 (100 %) | 0.9 (100 %) | 2.4 (100 %) | 3.6 (98 %) |
| NN-LineFit | errors | 2x | - | 0.2 (100 %) | 3.5 (100 %) | 13.4 (87 %) | never (37 %) |
| NN-map | errors | 2x | - | 0.1 (100 %) | 0.7 (100 %) | 3.0 (100 %) | 11.8 (93 %) |
| NN-map wide | errors | 2x | - | 0.1 (100 %) | 2.7 (100 %) | 10.4 (92 %) | never (8 %) |

## Runs that did not crash and did not finish within 240 s (count)

| method | walls | noise | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|---|
| PID | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| LineFit | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-map | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | perfect | 0x | 0 | 0 | 0 | 0 | 0 |
| PID | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-map | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | perfect | 1x | 0 | 0 | 0 | 0 | 0 |
| PID | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-map | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | perfect | 2x | 0 | 0 | 0 | 0 | 0 |
| PID | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| LineFit | errors | 0x | 0 | 0 | 0 | 0 | 13 |
| LineFit-Hough | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-map | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | errors | 0x | 0 | 0 | 0 | 0 | 0 |
| PID | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-map | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | errors | 1x | 0 | 0 | 0 | 0 | 0 |
| PID | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| LineFit-Hough | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| NN 5-8-2 | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-LineFit | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-map | errors | 2x | 0 | 0 | 0 | 0 | 0 |
| NN-map wide | errors | 2x | 0 | 0 | 0 | 0 | 0 |
