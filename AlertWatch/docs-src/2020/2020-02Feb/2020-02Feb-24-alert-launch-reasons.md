# Reasons to launch Alert:

1. AlertCrashed
2. PatientAdmitted
3. PowerCycle
4. AlertUpdated
5. AlertWatchRestarted

# User stories to generate each one

1. Plug in the sensor and wait for the heartbeat
2. Admit a patient
3. Wait for monitoring
4. Remote into the sensor and kill Alert

Alert should be relaunched with the reason "AlertCrashed"

1. Plug in the sensor and wait for the heartbeat
2. Admit a patient

Alert should be launched with the reason "PatientAdmitted"

1. Admit a patient
2. Plug in the sensor

Alert should be launched with the reason "PowerCycle"

1. Plug in the sensor and wait for the heartbeat
2. Admit a patient
3. Wait for monitoring
4. Send an update command

Alert should be relaunched with the reason "AlertUpdated"

1. Plug in the sensor and wait for the heartbeat
2. Admit a patient
3. Wait for monitoring
4. Remote into the sensor and kill AlertWatch
5. Re-launch AlertWatch manually

Alert should be relaunched with the reason "AlertWatchRestarted"

# Amalgamated quick test checklist

This list triggers every launch reason, 
but doesn't catch every possible state / state transition.

1.  Delete the last run file. (This simulates unplugging the sensor)
2.  Discharge the patient.
3.  Start AlertWatch and wait for the heartbeat.
4.  Admit a patient. (Reason PatientAdmitted)
5.  Kill VirtuAlert. (Reason AlertCrashed)
6.  Restart AlertWatch. (Reason AlertWatchRestarted)
7.  Stop AlertWatch.
8.  Delete the last run file.
9.  Start AlertWatch. (Reason PowerCycle)
10. Stop AlertWatch.
11. Change the version field in the last run file 
to anything but what it was before.
12. Start AlertWatch. (Reason AlertUpdated)

# Thorough test checklist

This exercises more possible states and state transitions.

1.  Delete last run file
2.  Discharge patient
3.  Start AlertWatch
4.  Admit patient (Reason PatientAdmitted)
5.  Kill VirtuAlert (Reason AlertCrashed)
6.  Stop AlertWatch
7.  Start AlertWatch (Reason AlertWatchRestarted)
8.  Kill VirtuAlert (Reason AlertCrashed)
9.  Discharge patient
10. Admit patient (Reason PatientAdmitted)
11. Kill VirtuAlert (Reason AlertCrashed)
12. Stop AlertWatch
13. Delete last run file
14. Start AlertWatch (Reason PowerCycle)
15. Repeat Steps 8-10
16. Stop AlertWatch
17. Change the version field in last run file
18. Start AlertWatch (Reason AlertUpdated)
19. Repeat Steps 8-10
20. Stop AlertWatch
21. Discharge patient
22. Start AlertWatch
23. Admit patient (Reason PatientAdmitted, not AlertWatchRestarted)
24. Discharge patient
25. Stop AlertWatch
26. Change the version field in last run file
27. Start AlertWatch
28. Admit patient (Reason PatientAdmitted, not AlertUpdated)
29. Discharge patient
30. Stop AlertWatch
31. Delete last run file
32. Start AlertWatch
33. Admit patient (Reason PatientAdmitted, not PowerCycle)



# How AlertWatch can differentiate each reason, given the "last run" file

The file is not used for the first few reasons.

The flag "patient_admitted_delta" is set when the server command changes from
"off" to "on", and cleared when AlertWatch sees a good heartbeat from VirtuAlert.

If patient_admitted_delta is true when we launch VirtuAlert, the reason
is PatientAdmitted.

If this instance of AlertWatch has launched VirtuAlert at least once before,
the reason is AlertCrashed.

If there's no last run file, the reason is PowerCycle.

If the last run file has a different version field, the reason is AlertUpdated.

Otherwise, the reason is AlertWatchRestarted.

# How AlertWatch will fail to differentiate when upgrading from an old version

AlertUpdated and AlertWatchRestarted will both alias to PowerCycle.
So we should treat PowerCycle the same as an update event for now.
