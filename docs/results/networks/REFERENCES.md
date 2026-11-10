# Where each network design comes from (references)

For every network in `nn_atlas.html`: does the idea exist in the literature, and how is ours the same or different.
Links checked on 2026-11-10.

## Old NN (3 ToF + 2 encoders -> 8 -> 2 wheels, trained by a GA)

* **Exists.** A small fully connected network driving a small robot from distance sensors, with its weights found by a
  genetic algorithm, is the classic *evolutionary robotics* setup: D. Floreano, F. Mondada, *Automatic Creation of an
  Autonomous Agent: Genetic Evolution of a Neural-Network Driven Robot*, SAB 1994 (Khepera robot, 8 infrared sensors).
  [PDF (ETH)](https://www.research-collection.ethz.ch/bitstream/handle/20.500.11850/82611/1/eth-8405-01.pdf)
* Learning to steer by imitating a driver with a small network: D. Pomerleau, *ALVINN: An Autonomous Land Vehicle in a
  Neural Network*, NIPS 1989.
* Same as ours: tiny network, sensor readings in, wheel speeds out, GA training. Different: they evolved on the real robot;
  ours is trained in the simulator (first imitating the PID, then GA).

## Old NN variants (JOB 10)

* **B1, speed + turn outputs instead of two wheel speeds.** Common in learned navigation: e.g. M. Pfeiffer et al., *From
  Perception to Decision: A Data-driven Approach to End-to-end Motion Planning for Autonomous Ground Robots*, ICRA 2017,
  maps 2D laser ranges to steering commands. [arXiv 1609.07910](https://arxiv.org/abs/1609.07910)
* **B2, + the previous tick's readings.** "Frame stacking": give the network the last few observations so it can see
  motion (how fast a wall approaches). V. Mnih et al., *Human-level control through deep reinforcement learning*, Nature
  2015 (the last 4 game frames as input).

## NN-map (committed; wide, deep, 24-24-24, 25 readings)

* **Exists: this is PointNet.** The same small network applied to every point, then a symmetric pooling (max) so the
  order of the points does not matter, then a fully connected head: C. R. Qi, H. Su, K. Mo, L. Guibas, *PointNet: Deep
  Learning on Point Sets for 3D Classification and Segmentation*, CVPR 2017. [arXiv 1612.00593](https://arxiv.org/abs/1612.00593)
  The theory of why "shared net per element + sum/mean/max pooling" is the right form for sets: M. Zaheer et al., *Deep
  Sets*, NeurIPS 2017. [arXiv 1703.06114](https://arxiv.org/abs/1703.06114)
* Same as ours: shared per-point net, max pooling, head. Different: PointNet classifies 3D shapes from ~1 000 points;
  ours drives a robot from 60 wall points built from 3 ToF readings with odometry, uses max **and** mean pooling, and adds
  age / valid per point and the wheel speeds to the head.
* **Wide / deeper per-point net (JOB 9).** PointNet itself uses a deeper and much wider shared per-point net (64-64,
  then 64-128-1 024). We tried 32-32 (best) and 24-24-24 (tie); bigger is limited by the ESP32 time budget.
* **Range sensor -> learned steering, trained in simulation, run on the real robot:** Pfeiffer et al. 2017 (above) is the
  closest whole-system match (2D laser scan, imitation of a planner in simulation, transferred to a real robot).
* **How it is trained.** Imitation with DAgger: S. Ross, G. Gordon, D. Bagnell, *A Reduction of Imitation Learning and
  Structured Prediction to No-Regret Online Learning*, AISTATS 2011. [arXiv 1011.0686](https://arxiv.org/abs/1011.0686)
  Then evolution strategies: T. Salimans et al., *Evolution Strategies as a Scalable Alternative to Reinforcement
  Learning*, 2017. [arXiv 1703.03864](https://arxiv.org/abs/1703.03864)

## NN-slot A / B (own node(s) per point, no pooling; `../nnslot`)

* **Exists: a "locally connected" layer.** Each output is wired to a small part of the input only, and unlike a
  convolution the weights are **not** shared between parts. Local connections without sharing are discussed in Y. LeCun,
  *Generalization and Network Design Strategies*, 1989; used at scale in Y. Taigman et al., *DeepFace: Closing the Gap to
  Human-Level Performance in Face Verification*, CVPR 2014 (locally connected layers, no weight sharing).
  [CVF](https://openaccess.thecvf.com/content_cvpr_2014/html/Taigman_DeepFace_Closing_the_2014_CVPR_paper.html)
* **The direct comparison was made in the PointNet paper** (ablation of "order-invariant" methods on ModelNet40): an MLP
  on the points in a fixed order reached 45.0 % accuracy (24.2 % unordered), max pooling 87.1 %, average pooling 83.8 %.
  [arXiv 1612.00593](https://arxiv.org/abs/1612.00593) So for 3D shapes, pooling won by far. But there the order was
  arbitrary (sorted points); ours is meaningful (slot = which sensor, how many cm ago), which is exactly the information
  pooling throws away. Whether that helps a robot is what `../nnslot` tests.

## NN-LineFit (LineFit's outputs -> 10 -> 16 -> 16 -> 2)

* **Related: "direct perception" / affordances.** First reduce the scene to a few driving indicators (e.g. the car's
  angle to the road, distances to the lane markings), then decide from those: C. Chen, A. Seff, A. Kornhauser, J. Xiao,
  *DeepDriving: Learning Affordance for Direct Perception in Autonomous Driving*, ICCV 2015.
  [CVF](https://openaccess.thecvf.com/content_iccv_2015/html/Chen_DeepDriving_Learning_Affordance_ICCV_2015_paper.html)
* Different: DeepDriving *learns* the indicators from camera images and computes the steering with a hand-made
  controller. NN-LineFit is the other way round: the indicators are computed by hand (LineFit: heading to the wall line,
  centre error, wall distances) and the controller is learned.

## Optimisers compared in JOB 5

* PSO: J. Kennedy, R. Eberhart, *Particle Swarm Optimization*, ICNN 1995. GA: J. Holland, *Adaptation in Natural and
  Artificial Systems*, 1975.
