# 2019 06Jun 26
# Regarding a future merge of the VirtuAlert and AlertWatch repos

It is possible to merge two unrelated Git rpoes. You have to use a special
flag to opt in to it, I think it's called "allow-unrelated-histories".

In order for the folder layout to make sense after the merge, at least
one of the projects will have to move down a folder. I would like to move both,
but for simplicity I can probably move just AlertWatch.

It will be easier to move AlertWatch since nobody else works on the code
or compiles it right now.

For instance, right now everything on my dev Orbbec for AlertWatch is under
    
    ~/VirtuSense/alert-watch-qt

I'll move it down a folder to

    ~/VirtuSense/alert-watch-qt/AlertWatch

That way, when we merge, AlertWatch will be contained in its own folder 
and won't interfere with VirtuAlert's code. Nothing should change for VirtuAlert.

I'll have to make sure that all the scripts are updated to either be relative
or use the new path. This will mostly concern the make-release script.

Here's the rough plan:

1. Finish code changes for this week's sprint
2. Check out a new feature branch, "merge-repos"
3. Move all my stuff down a folder
3b. Except for the docs folder, which I want to merge with VirtuAlert's docs folder
4. Fix all resulting bugs and make a note of what will break more after the merge
5. Check out a feature branch on VirtuAlert, "merge-repos"
6. Merge AlertWatch's repo into VirtuAlert
7. Make sure both projects still build on all supported build systems and make
a test release which should hopefully have the same build ID
8. Run an incremental backup
9. Go to the AlertWatch folder and delete everything (It's in source control, so 
this is fine) and leave a README.md saying "This project has moved to $virtualert_url"
10. Fast-forward "merge-repos" into my master branch and ask Shashank and Mengyuan
to merge that into their dev branches.
