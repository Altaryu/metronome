# metronome
Title: Assignment 2 - Metronome

Author: Elizabeth Garland - elizgar252@gmail.com

Status: Program meets all requirements of the specification. 'metronome' contains a Timer that is configured
to send a Pulse when it goes off according to an interval computed on secs/beat, only 1 Timer is created 
(start, stop, set, and pause simply modify the existing one instead of destroying/re-creating it each time),
follows POSIX standard for thread creation, outputs 1 measure per line, set start and stop are implemented.
Source code is formatted, and Acceptance test passes with success;

Metronome resmgr supports 2 devices including metronome-help, metronome-help is read-only and will output an error
if writing is attempted, Acceptance test includes unit tests for 'cat /dev/local/metronome-help' and 
'echo Writes-Not-Allowed > /dev/local/metronome-help';

On set, metronome will change run-time behavior to the given bpm in the given time inputted by the user; the bpm
can be whatever amount the user specifies (ex. 100, 120, 200, etc), but the values given for the time must match
the 1st and 2nd sub-items in one of the t[][] arrays items (ex. 2 4; the 3rd sub-items refer to the number of intervals 
needed to complete a measure), otherwise the metronome will continue running with the previous set bpm and time; 
if the time matches an array item, it will complete the measure it is on with the previous set bpm and time, before 
switching to the new measure with the new bpm and time. Acceptance test includes unit tests of this method;

On stop, metronome will cease running until start is entered, after which it will continue running on the same
bpm and time, Acceptance test includes unit tests of these methods;

On pause <int>, Timer is set to <int> seconds and continues on the next beat, if <int> is not between 1-9,
an error message will be displayed, Acceptance test includes unit tests for valid and invalid inputs;

On quit, metronome gracefully terminates with EXIT_SUCCESS, and Acceptance test includes unit test for
'echo quit > /dev/local/metronome';

On 'cat /dev/local/metronome', information about the metronome device appears on stdout: '[metronome: %d
b-p-m, time signature %d/%d, sec-per-beat: %.2f, nanoSecs: %ld]', Acceptance test includes unit tests of 
this method;

Entering './metronome' will display a usage message, 'echo bogus > /dev/local/metronome' will display an error
message, Acceptance test includes unit tests of all error states;

Acceptance test script named acceptance-test.sh, script runs on Neutrino, script covers all test scenarios
outlined in the Assignment 2 help document.
