# Organizing files for automatic testing

## Types of files

We can divide the files into 3 layers, based on what files point to what other files.

1. At the bottom are **input** and **output** files. These are the .oni video, .csv numpad
inputs, and curl logs as well as the VirtuAlert binary packages. These don't link to
anything. They're mostly small enough that I think we can afford to copy them into a hash
repo. The videos are pretty big, so we might want to keep them separate. But I don't think
there is a real reason to not also copy them. The original file could be removed by hand
after copying.

2. Above inputs and outputs are **test run** files. A test run is a JSON file describing
the inputs and outputs from a single run of VirtuAlert. A 'test case' is just a test run
that's been marked as known-good. Right now we can use --create-test-case to create a 
test case instantly. However we might also want a way to 'promote' an existing test run
to a test case. Whenever a test case is created, either from scratch or by promotion,
it must be checked into the hash repo. They are small and we can afford it. I'll add
some metadata to them, such as the local calendar time and possibly machine ID in case
we ever need to know where they came from.

3. Above test cases are playlists. A playlist references many test cases and would allow
AlertTester to automatically run tests for several hours and compile the results without
any human interaction. These don't really need to live in the hash repo. There will only
be a few at a time. However, they should be versioned in Git so that we can share them.
They aren't implemented yet so the concept is fuzzy. Some day we will need them.

## Naming

"hash repo" is the term I use for folders that resemble the objects folder Git keeps inside
.git/objects. I copied this idea when creating the VsBalance updater, and it works well.
Hash repoes are easy for programs to work with and generally make distributed software
easier to write. Part of the advantage is that human-made file names are completely absent.
A file is named by its hash. If the file changes, it has to move to a new name. If a file
doesn't hash to its name, you know it's corrupt. Every file has the same name no matter
what computer it was created on, who created it, or where it moved to. If you have two copies
of the same file, they get de-duplicated even if their original names differed.

We can use a 'petname' mapping from human-usable names back to hashes. This is how Git tags
work. AlertTester itself doesn't have to support this. It could just be a text file or spreadsheet
that human users share.

Considering that, my question is, "What files absolutely need to have human-readable names?"
The playlists do. I'm not worried about playlists. There probably won't be more than 20 or 30
of them, and they're small enough to be kept in Git. So type 3 is easy - Don't check playlists
into the hash repo. They don't even exist yet.

Within type 2, test *cases* must be in the hash repo. That will make it easier for the 
playlists to find them, and for us to move them between computers. Test *runs* don't have to
be in the hash repo. I think AlertTester can name them by timestamp. Maybe I can put part
of the hash in there too as a safety. Since test runs will be created even during --use-test-case,
there will be a bunch of them and most of them will be garbage. So I don't want them checked in,
unless we're doing a --create-test-case or a promotion. If they're not checked in, they're
easier to delete.

Within type 1, I want everything copied into the hash repo, but the videos might need their
own hash repo since they're big.


