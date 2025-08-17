# Recording a new test case for VirtuAlert

There are 3 major steps:

1. Record the video file
2. Record the numpad inputs
3. Record the curl log
4. Organize all the data into a test case

You'll need a binary release of VirtuAlert that has 
commit `d17ff7b545d2f50b7cfe20e096a25d9cdaf6efe4` as an ancestor, in order to
perform steps 2 and 3. For the most part, only descendents of this commit
can be used in automatic testing, because of the extra command-line arguments
used during testing.

## Recording the video file

You can do this on any Orbbec that has the `run-recorder.bash` script, even a 
production Orbbec. However, you cannot record while VirtuAlert is running. So
there will not be any audio or network events. The sensor's serial number or
cloud status is irrelevant to this step.

1. Run the `run-recorder.bash` script.
2. When you're done recording, hit Ctrl+C.
3. The script will leave a file on the SD card, in the ext4 partition (Not
readable by Windows), in the `recordings` folder.

After this step, you won't need the depth camera again. All the other steps
will use the video file as input.

## Recording the numpad inputs

1. Start the key recorder program, like this: 

    `run-key-recorder.bash > /media/ubuntu/VST_SD/alert-tester/temp/key-timing.csv`

2. In another terminal (or tab, or screen session), have VirtuAlert play back
the video file, like this:

    `./run-just-alert.bash 
    --oni-input /media/ubuntu/VST_SD/alert-tester/hash-repo/oni/8741c4f50a
    --timing-output /media/ubuntu/VST_SD/alert-tester/temp/timing.csv 
    --curl-output /media/ubuntu/VST_SD/alert-tester/temp/curl.csv`

3. Click on the black key recorder window to focus it. While VirtuAlert is 
running, use the numpad to record keypresses into the key recorder program.

4. VirtuAlert will close automatically when it runs out of video data. When
that happens, use Ctrl+C in the first terminal window to close the key recorder
program.

5. The key recorder program can't see the depth video timing that VirtuAlert
has, but both programs can see the monotonic time from the kernel. So we need
to run this script to synchronize the key presses to the depth video. This
will result in a synced key input file. After this, you can delete the original,
unsynchronized key timing file.

    `lua5.3 ~/eclipse-workspace/VirtuAlertOrbbec/sync-key-timings.lua 
    /media/ubuntu/VST_SD/alert-tester/temp/key-timing.csv 
    /media/ubuntu/VST_SD/alert-tester/temp/timing.csv 
    > /media/ubuntu/VST_SD/alert-tester/temp/synced-keys.csv`

This is the last step that requires human interaction.

## Recording the curl log

1. Launch VirtuAlert like this:

    `./run-just-alert.bash 
    --oni-input /media/ubuntu/VST_SD/alert-tester/hash-repo/oni/8741c4f50a3 
    --timing-output /media/ubuntu/VST_SD/alert-tester/temp/timing.csv 
    --curl-output /media/ubuntu/VST_SD/alert-tester/temp/curl.csv 
    --numpad-input /media/ubuntu/VST_SD/alert-tester/temp/synced-keys.csv`
    
This will use both the video file and synced key file as input, and produce
a synced curl log as output. You can walk away from the Orbbec once VirtuAlert
is launched. It will simulate key presses internally and close itself when
it runs out of video data. Because the key presses are generated inside VirtuAlert,
you can use the mouse and keyboard on other programs during this process.

During testing, VirtuAlert will run the same way. The only difference here is that
instead of checking the curl output automatically, we're going to check it manually
and then use it to build a test case.
