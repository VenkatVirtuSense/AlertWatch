# Friday, I:

1. Worked on automated testing more. We may not use it for much for a while, but in theory
it does work. The trouble is, VirtuAlert is not deterministic, so small differences
end up looking like huge issues (Like a slight threshold difference turning into an alert 
being 2 seconds too late)

2. Added onto Hithesh's GPIO code for reading IR input directly from the Orbbec's builtin
IR receiver. With this, we won't need to add the FLIRC receiver at all. Also, instead of 
showing up as a keyboard, we have to acquire it explicitly, so there's no conflict with
non-VirtuAlert programs. It will require a change in the VirtuAlert code and the udev rules
that ship with AlertWatch.

    The repo is here: https://virtusense-dev.com/git/hitheshr/ir-gpio-driver I just ended up
	pushing directly to master since Gitea let me.

# Monday, I intend to:

1. Integrate Hithesh's GPIO remote control input into VirtuAlert. Since I know all 
of the input code now, I don't think it will take long. The biggest change is that I
want to support epoll. I've used epoll at home before so it should be fine.

2. Continue automatic testing.

# Details for remote control input:

I intend to re-arrange the input handling in key-input-context.cpp to make the GPIO input
fit in nicely.

I'll do this based on Mengyuan's new merged version of the code.

Currently we have this loop:

    OpenCV half-wait for 20 ms
	Check if evdev buffered anything for the numpad
	Check if evdev buffered anything for FLIRC

But since OpenCV is only used for debugging, and evdev and GPIO both use file descriptors,
I can use epoll to half-wait on both the evdev devices and the GPIO at the same time,
and poll OpenCV less often.

    OpenCV half-wait for 1 ms (It won't let you _not_ wait, which is stupid)
	epoll half-wait for 50 ms on numpad, FLIRC, and GPIO

The reason I can't half-wait on OpenCV for 20 ms is that we have to have a thread running
and accepting interrupts when the GPIO signal comes in, so I think if we're waiting on OpenCV,
we'll miss the start signal and we won't be able to decode the messages.

I'll have to rewrite the existing evdev code somewhat to expose it to epoll, but I've
used epoll before, so I think I can do it. The idea with epoll is that anything in Linux
that uses a file descriptor can be added to a set of file descriptors, and you half-wait on
them all at once. The kernel wakes your thread up from epoll when the timer is up or when 
an fd has new data to read. The fd can be a pipe, a network socket, standard input, or in
our case the device files for the numpad and FLIRC, and the GPIO file for the builtin IR
receiver. OpenCV is the only odd one out because it annoyingly doesn't integrate with epoll.

This will also mostly remove the 20 ms of latency on the numpad and FLIRC, because they won't
have to wait for OpenCV's half-wait to expire before they can be polled.