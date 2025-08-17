# Automatic testing

## Test cases

Hashes are truncated and broken up with spaces for readability.

### Tests that work pretty well:

`2d2ed3cb 990a4625e8ba2773060` - A 2-minute test that send one alert.

`205c5b6f 2e8aeac681e75d4c2d7` - A 90-second test.

### Tests that don't work well yet:

`7627 2fe2 b7a376e8e66cab26545`

A 27-minute test with many repeating alerts. It has trouble because there are many
places where the patient is near the edge of the bed and the alert may trigger
30 seconds or more too early or too late, because the patient is right on the threshold
of an alert.

### Tests that don't work well anymore:

`0797 2c27 667dc71cbc67658f6a5` - A simple 44-second test that calibrates and does one alert.
However, a recent change added a 3-minute timer for qualifying a blob as a patient,
which broke this test case.
