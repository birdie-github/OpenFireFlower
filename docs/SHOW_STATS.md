# Automatic show statistics

Run `../build/show_stats` after the [standard build](../README.md#build-and-test). This snapshot uses sampler v1, seed 2027, Linux and GCC 14.2. The generator samples 1,000 independent recipes per row in table order using one continuous stream. These are conditional rates per launch, without time weighting or capacity limits.

All five [estimated properties](EFFECTS.md#family-calibration) stayed within ten percentage points of the reference estimates. The largest difference was 6.5 points for Low selector 4 carriers and Maximum selector 4 companions. The three random comets in this sample give little information about the true rate. A separate forced fixture checks their behavior.

Rates are percentages. Companion counts the enabled switch even when its count draw gives zero. Trails include comet sprays. Min and max are observed primary counts across ordinary launches, including overrides. These figures check the sampler only. Native playback and rendering remain unverified.

| Detail | Selector | Trails | Carriers | Companion | Glitter | Slow | Override | Comet | Min | Max |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Low | 0 | 0.9 | 1.7 | 60 | 9.5 | 0.2 | 4.2 | 0 | 1 | 714 |
| Low | 1 | 2.2 | 96.2 | 63.6 | 9.6 | 1 | 6.4 | 0.1 | 1 | 608 |
| Low | 2 | 96.8 | 1.8 | 59 | 11.7 | 0.5 | 5.1 | 0 | 1 | 647 |
| Low | 3 | 97.1 | 97.6 | 59.1 | 9.5 | 0.6 | 5.2 | 0.1 | 1 | 701 |
| Low | 4 | 96.4 | 24.5 | 40.4 | 95.8 | 95.4 | 5.4 | 0 | 1 | 688 |
| Low | 5 | 32.4 | 39.1 | 81.4 | 15.7 | 8.1 | 5.2 | 0 | 1 | 713 |
| Low | 6 | 30.5 | 43.1 | 78.7 | 16.6 | 7.6 | 4.4 | 0 | 1 | 714 |
| Medium | 0 | 1.5 | 1.5 | 60.3 | 10.6 | 0.7 | 5 | 0 | 1 | 1070 |
| Medium | 1 | 1.9 | 96.6 | 60.8 | 10.9 | 0.3 | 5.7 | 0 | 1 | 1048 |
| Medium | 2 | 96.8 | 1.6 | 60.9 | 11.7 | 0.7 | 4.6 | 0 | 1 | 320 |
| Medium | 3 | 95.6 | 95.8 | 62.2 | 10.7 | 0.5 | 5.8 | 0 | 1 | 1062 |
| Medium | 4 | 96.5 | 20.5 | 42.5 | 96.2 | 95.5 | 5.2 | 0 | 1 | 1067 |
| Medium | 5 | 32.2 | 40.1 | 81.6 | 17.1 | 7.9 | 4.9 | 0 | 1 | 1071 |
| Medium | 6 | 33.9 | 37.8 | 78.3 | 19.1 | 9.5 | 5.6 | 0 | 1 | 1065 |
| High | 0 | 2.8 | 2.2 | 60.7 | 11.1 | 0.8 | 6.2 | 0 | 1 | 1069 |
| High | 1 | 1 | 97.2 | 58.5 | 9.7 | 0.2 | 4.8 | 0 | 1 | 1043 |
| High | 2 | 95.7 | 2.6 | 62.1 | 10.6 | 0.4 | 6.2 | 0 | 1 | 1070 |
| High | 3 | 96.6 | 97.1 | 60.9 | 9.4 | 0.3 | 4.9 | 0.1 | 1 | 1032 |
| High | 4 | 95.8 | 20.7 | 40.2 | 95.1 | 94.5 | 6 | 0 | 1 | 974 |
| High | 5 | 30 | 37.9 | 79.9 | 19.4 | 9.5 | 6.5 | 0 | 1 | 1066 |
| High | 6 | 33.1 | 38.3 | 79.9 | 19 | 10.1 | 5.8 | 0 | 1 | 1062 |
| Maximum | 0 | 1.6 | 2.1 | 62.1 | 11 | 0.4 | 5.6 | 0 | 7 | 2444 |
| Maximum | 1 | 1.8 | 97.1 | 59.2 | 9.6 | 0.4 | 5.8 | 0 | 3 | 2328 |
| Maximum | 2 | 96.5 | 1.8 | 61.7 | 10.1 | 0.3 | 4.7 | 0 | 7 | 2176 |
| Maximum | 3 | 97.1 | 97.3 | 61.5 | 9.7 | 0.2 | 4.6 | 0 | 1 | 2388 |
| Maximum | 4 | 96.1 | 19.3 | 43.5 | 95.5 | 95.3 | 5.2 | 0 | 3 | 2429 |
| Maximum | 5 | 32.5 | 38.4 | 79.6 | 19.5 | 10 | 4.4 | 0 | 1 | 2439 |
| Maximum | 6 | 30.3 | 40.4 | 82.2 | 16.9 | 8 | 4.9 | 0 | 1 | 2443 |
