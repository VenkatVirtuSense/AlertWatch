As of August 28th, this document has been superceded by newer documents.
This may be deleted eventually.

Imagine that something which makes sense exists.

input/
	alert_package/
		VirtuAlert-v20.0.0.tar.gz
	oni/
		2019-08-20_sleeping_during_work_hours.oni
	numpad/
		2019-08-20_pressing_resume_for_eight_hours.csv
	dynamic_settings/
		2019-01-01_regular.xml
	alert_settings/
		2019-07-01_different_bed_size.xml
outputs/
	1e/
		1e6350026576c494f54d1977d99223790320ce30c9e8d317c373da2509be11f7
	39/
		3993be658b58014b51996e7c573ec0294f53abf3d9b35f38a8aa94a1b1ebf0c5
cases/
	something_interesting/
		2019-08-20_nothing.json

Files are addressed by both a human-readable name and a SHA256 hash.

Why the SHA256 hash? Because if we only used a name, the files might get mixed
up and tests would fail for unknowable reasons. When we add more automation
and have a battery of Orbbecs loading test data over the network, the hash
will make it easier to make sure they have the right data.

We can also use it as a de-dupe key in case people accidentally copy files around.

Why the human-readable name? Because people love them.

If the file with the human-readable name doesn't have the hash in the test case,
the test fails immediately without starting VirtuAlert.

Why is everything divided into folders based on file type? Because the settings,
video files, and numpad inputs, are likely to be mixed and matched with each
other, on purpose, resulting in different expected outputs. And there is no 
need to duplicate them. So it's easier to keep track of duplicates if all your
settings are in one folder, all your videos are in another, etc.


