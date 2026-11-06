# robot_fw_run25: the exact firmware of the real runs 25 (NN), 28 (PID), 29 (LineFit)

All three drove the track perfectly with this build (6 Nov 2026, ~02:20 local). This folder is commit 28fc99e of
firmware/robot_fw, unchanged except the sketch file name (Arduino needs folder name = .ino name).

Flash it to compare with the current firmware/robot_fw on the same track and battery. Known limits of this build:
the run log rewrites flash in place (the web page lags during runs, the control loop runs at ~70 ms because of it),
the core WebServer (page can stall), logs download as CSV (slow). Driving code and settings: controllers, models,
smoothing 0.03/1.5/0.1, emergency off, model_vmax 0.156.
