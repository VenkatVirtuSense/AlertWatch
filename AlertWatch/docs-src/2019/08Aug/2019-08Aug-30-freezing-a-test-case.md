Re-running a previous test run

    ./AlertTester --use-test-case /media/ubuntu/VST_SD/alert-tester/temp/2019-08-29\ 15\:54\:37\ run\ b5855bbf.json

Freezing a test run into a test case in the hash repo

    ./AlertTester --freeze-test-case /media/ubuntu/VST_SD/alert-tester/temp/2019-08-29\ 15\:54\:37\ run\ b5855bbf.json

It will print something like "b5855bbf5e0f03ac0c0dbcf6fcc499fddc92e3bebb169611b3e48ee8a13603d3 frozen."

Addressing the frozen test case by its hash

    ./AlertTester --use-test-case-hash b5855bbf5e0f03ac0c0dbcf6fcc499fddc92e3bebb169611b3e48ee8a13603d3

Addressing the frozen test case by its 8-character prefix

    ./AlertTester --use-test-case-hash b5855bbf
