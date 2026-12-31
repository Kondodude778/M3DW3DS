# Measuring performance

R6 aims for 16.67 ms per frame at 60 FPS and 33.33 ms at 30 FPS. These are targets. No verified physical-console benchmark is included yet.

## Collect a run

1. Record the commit, console model, emulator settings if applicable, audio state and scene. Keep emulator and hardware results separate.
2. Back up the previous timing file. The recorder appends to **/WorldNative-R3-timing.csv** at the SD root. R6 retains the older filename.
3. Enter a course and let the intro and camera pan finish. Stay in gameplay for 600 consecutive frames. This takes about 10 seconds at 60 FPS or 20 seconds at 30 FPS.
4. Pause and resume to reset the recorder before the next sample. Changing levels also resets it. The recorder writes one row per uninterrupted window and stops until reset.
5. Repeat at least three times per scene. Compare runs with the same path and camera. Record startup failures separately.

| Test scene | What to observe |
| --- | --- |
| World 1 near the bridge | Animated miniatures, water and camera rotation |
| Super Bell Hill starting area | Stationary baseline, then sprint toward the first enemies |
| Koopa Troopa Cave | Camera changes and pipe transitions |
| Plessie after mounting | Water, steering and the waterfall drop |

## Read the log

The headerless CSV stores level ID, frame count, average FPS, mean CPU time in ms, mean GPU time in ms, worst frame in ms and count of frames longer than 34 ms. The last threshold is slightly above the 30 FPS budget. CPU and GPU work can overlap. Do not add those columns to estimate a frame time.

With Python 3, run the following command on a copied log.

```sh
python tools/timing.py WorldNative-R3-timing.csv
```

The summary weights FPS by elapsed time and reports the worst observed frame and total frames over 34 ms per level. Keep the original rows for comparisons. Averages can hide stutters, and these aggregates cannot establish percentile frame times or prove a minimum frame rate. The recorder covers gameplay only and can miss loading stalls.
