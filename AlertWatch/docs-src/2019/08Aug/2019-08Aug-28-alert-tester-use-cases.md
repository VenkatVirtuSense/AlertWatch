# AlertTester use cases

1. Create a test case from input files
2. Create a test case from a base and different input files
3. Run a test case
4. Run a test case with different input files

## Create a test case from input files

1. Compute input file hashes
2. Run VirtuAlert
3. Compute expected output file hashes
4. Write the new test case JSON

## Create a test case from a base

1. Read the base test case JSON
2. Update the in-memory test case with different input files and compute their hashes,
if any. Any input files that haven't changed must have their hashes verified.
3. Run VirtuAlert
4. Compute expected output file hashes
5. Write the new test case JSON

## Run a test case

1. Read the test case JSON
2. Verify input file hashes
3. Verify expected output file hashes
4. Run VirtuAlert
5. Compare actual outputs to expected outputs

## Run a test case with different input files

1. Read the test case JSON
2. Update the in-memory test case with different input files,
if any. Any input files that haven't changed must have their hashes verified.
Don't bother computing hashes for the new files, since we aren't saving the test
case.
3. Verify expected output file hashes
4. Run VirtuAlert
5. Compare actual outputs to expected outputs

# Generalized process for creating / running test cases

- If there's a base JSON, read it into memory
- For every possible input field:
  - If it's specified by the command line, use that filename, and, if we're 
    creating, compute its hash
  - Else, if a base file is used, verify the hash
  - Else, the input field is blank and AlertTester panics
- If not creating, verify expected output file hashes
- Run VirtuAlert
- If creating, compute expected output file hashes and write the new JSON
- Else, compare actual outputs to expected output.
