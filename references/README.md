# References: robots like ours (two wheels with encoders, three distance sensors; PID, NN, LineFit)

Collected Nov 2026. No source found matches the exact setup; these are the closest, grouped by controller.
Most are student reports or labs: treat their numbers as starting points, not validated values.

## PID on the side-distance difference (our PID)

- Notre Dame senior design "Electric Vermin" (micromouse): three VL53L0X ToF (left, front, right); a wall-centering
  PID next to a per-wheel encoder speed PID - the same two-loop layout as ours.
  [Final report](https://seniordesign.ee.nd.edu/2026/DesignTeams/electricvermin/Final%20Report.pdf),
  [software design](https://seniordesign.ee.nd.edu/2026/DesignTeams/electricvermin/software_design.html)
- Notre Dame "Cheddar Chaser": found ToF too slow for side centering and moved the sides to analog IR (kHz rate),
  keeping ToF in front. Relevant: our control rate is limited by the ToF (~25 Hz).
  [Final report](https://seniordesign.ee.nd.edu/2026/DesignTeams/cheddarchaser/FinalReport.pdf)
- UB IEEE micromouse wiki: velocity loops rarely need D; tune P, I, D one at a time.
  [Robot control & navigation](https://ubieee.github.io/wiki/micromouse/software/robot-control-and-navigation)
- Sonar wall following: steer on (left - right), calibrate centred, I removes offset, D damps oscillation.
  [Guide](https://industrialmonitordirect.com/blogs/knowledgebase/arduino-servo-wall-following-sonar-pid-control-and-calibration-guide)
- Odometry + range fusion with a Kalman filter (Technion).
  [Optimal path planning in an unknown environment](https://crml.eelabs.technion.ac.il/?p=5479)

## Line fitting to the walls (our LineFit)

- US patent 5576947 "Robot hallway traveler" (1996): fits a line to each wall; heading = angle to the lines,
  offset = distance from the centre line; ~2-3 deg heading accuracy with at least three sensors. Essentially LineFit.
  [Justia](https://patents.justia.com/patent/5576947), [uspto.report](https://uspto.report/patent/grant/5576947)
- Correll, *Introduction to Autonomous Robots*, line recognition: least-squares (r, alpha) line fit, split-and-merge.
  [LibreTexts chapter](https://eng.libretexts.org/Bookshelves/Mechanical_Engineering/Introduction_to_Autonomous_Robots_(Correll)/07%3A_Feature_Extraction/7.03%3A_Line_Recognition)
- Outlier handling: RANSAC wall angle on a small robot ([bug-algorithm comparison, arXiv 1808.05050](https://arxiv.org/pdf/1808.05050));
  two-pass fit (fit, drop far points, refit) ([WallStalker-Lidar](https://github.com/SheldonFung98/WallStalker-Lidar)).
- Wall following with IR sensors on a wheeled robot (Inderscience 2009).
  [Paper page](https://www.inderscience.com/offer.php?id=25110)

## Neural network evolved with a genetic algorithm (our NN)

- Floreano & Mondada (1994): feed-forward net from IR sensors straight to the two wheel motors, weights evolved by a GA
  - the same idea as our NN. [Forum summary](https://forum.pololu.com/t/genetic-evolution-of-a-neural-network-driven-robot/27847),
  [EPFL RoboGen exercise](https://moodlearchive.epfl.ch/2022-2023/pluginfile.php/3059173/mod_resource/content/3/RoboGen-Exercise-Sheet-1.pdf)
- Evolving robust corridor-following controllers with three IR sensors (front, left, right), transferred to the real
  robot. [SciTePress 2010](https://scitepress.org/Papers/2010/25882/pdf/index.html)
- Sim-to-real gap: noise on the simulated sensors is the main reason transfer works (Jakobi et al.); the gap shrinks
  but does not vanish. [Swarthmore project](https://www.cs.swarthmore.edu/~meeden/cs81/f17/projects/AlisonEmma.pdf)
- Elmenreich 2007, GA-evolved NN on a four-wheeled robot.
  [Paper](https://mobile.aau.at/~welmenre/papers/elmenreich-2007-genetic-evolution-of-a-neural-network-for-the-autonomous-control-of-a-four-wheeled-robot.pdf)
- Residual policy learning (a NN correcting a working controller, e.g. LineFit): Johannink et al. 2019, "Residual
  Reinforcement Learning for Robot Control" (cited from memory, not from the searches above).

## VL53L1X / ESP32 practicalities

- XSHUT pins to give each sensor its own I2C address; range noise grows on dark / matte walls.
  [Cornell Fast Robots lab](https://cornell-cod8.github.io/fast-robots/lab3.html),
  [ECE 5160 lab](https://ivk1231.github.io/ece5160portfolio/labs/lab3.html)
- Without a rear sensor, reversing is blind (one more reason the robot no longer reverses).
  [MAE 4190 lab](https://rdex499.github.io/mae4190/labs/lab3)
- ESP32 maze robot with encoders (flood fill rather than wall following).
  [An-Najah report](https://repository.najah.edu/bitstreams/43824c6f-cd50-43a3-a552-4ee1871ce7ec/download)
