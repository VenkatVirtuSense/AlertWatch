# 2019 07Jul 02
# Ideas for automated testing

Yesterday I had some success with the automated testing branch of VirtuAlert.

I got this process to work:

1. Modify the VirtuAlert code to dump the inputs and outputs for the CVS_AlertGenerator::Update
function to a file, once a certain timestamp is reached.
2. Run VirtuAlert in a debugger and stop it once the file is written.
3. Run a test program which loads the input from the file, runs the function again, 
then loads the expected output and verifies that the actual output matches the expected output.

There is a lot more supporting things that need to be written to make this useful,
but I have a plan. People online call this "golden master testing", and it's just a specific
way to do regression testing when you can't type the expected outputs by hand:

## Folder layout for testing data

There are there 3 kinds of data we store:

1. Inputs
2. Actual outputs
3. Expected outputs

All 3 are specific to a certain function and there isn't usually any reason
to share them between functions, so imagine we have this kind of folder layout:

    assets/testing-data/ (Versioned by Git)
	  VirtuAlert/
	    CVS_AlertGenerator/
		  Update/
		    input/
			  6f27e8ddd8126f05.bin
			  3d88d1741cf6e3aa.bin
			expected-output/
			  6f27e8ddd8126f05.bin
			  3d88d1741cf6e3aa.bin
	      IsTotalForeAreaTooBig/
	    CVS_3D_Projector/
	  AlertWatch/
	testing-data/ (Working area, ignored by Git)
	  VirtuAlert/
	    CVS_AlertGenerator/
		  Update/
		    input/
			  2019-07Jul-02-1243-6f27e8ddd8126f05.bin
			  2019-07Jul-02-1243-3d88d1741cf6e3aa.bin
			actual-output/
			  2019-07Jul-02-1243-6f27e8ddd8126f05.bin
			  2019-07Jul-02-1243-3d88d1741cf6e3aa.bin
	      IsTotalForeAreaTooBig/
	    CVS_3D_Projector/
	  AlertWatch/

The principles are:

1. The data is stored in the assets folder so it will be tracked by Git but use up
space in the code repo itself.
2. The data is organized hierarchically by program, class, then function.
3. The inputs for a function are stored by the first 16 hex characters (64 bytes) of their SHA hash.
This way if the same input file is dumped twice, it won't overwrite a different file with the
same name.
4. The expected-output files have the same name as the inputs, so they can be tied together.
5. The actual-output files have a timestamp in their name before the hash. If we do
multiple test runs, a naive alphabetical sort will keep the runs grouped together while also
keeping them in the same order as the inputs and expected outputs, wihtin each run.
6. The expected outputs don't need a timestamp because they will be versioned by Git.
7. The actual outputs will be ignored by Git. They're only created as part of the testing process
and they're either discarded or frozen into expected outputs.

## Possible actions

1. Recording inputs
2. Testing 
3. Freezing

### Recording inputs (and maybe outputs)

In order to create the test data, technically we only need to record the inputs.
This can be done with a specially configured or specially compiled version of VirtuAlert
that dumps the inputs for the function of interest into a data file. This data file
should be created outside the main testing folder while we're debugging it.

We can also record the outputs, but this will take extra code and slow down the recording.
We may do this if we believe that the testing program is not generating the same outputs
as VirtuAlert itself is.

### Testing

The testing program reads an input file, either from the versioned assets folder,
or from the non-versioned working area, and produces a corresponding output file.

If the testing program finds an expected output file, it compares it with the actual
output file. If there is a difference, it throws an error and writes a human-readable
diff to help find the source of the discrepancy.

If there is no difference, then the test passes.

### Freezing

At first we won't have any expected outputs, because they are infeasible to create
by hand. So every test case begins with recording the inputs and running the test
program to create the actual outputs. The test program will fail without any expected
outputs, but that's okay on the first run of each test case. If this version of the
code has passed all our manual tests, we will "freeze" the actual output files into
expected output files, and commit them to the assets Git repo.

If the code changes in the future, and it causes a test to fail, we can repeat this
process of manually testing and diffing the outputs. When we are satisfied with the
results, we will delete the old expected output file and freeze the new ones. The
old ones will be stored in Git alongside the old version of the code.
