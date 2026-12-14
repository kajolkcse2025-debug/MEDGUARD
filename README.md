# MEDGUARD — Self-Protecting Medical Device Runtime

MEDGUARD is a QNX-based security gateway prototype that validates commands before forwarding approved requests to a separate simulated device process.

## Repository layout

- `frontend/` — browser-based demonstration dashboard.
- `qnx/` — QNX C source (`medguard_x86.c`).
- `docs/` — architecture, test evidence, and demo notes.

## Frontend

Open `frontend/index.html` in a modern browser. It is a static demonstration dashboard.

**Important:** The displayed metrics are recorded results from one test run (1,005 inspected; 1,003 blocked; 2 approved). The dashboard is not yet connected to the QNX process or `/tmp/medguard_audit.log`, so it must not be described as live telemetry.

## QNX runtime

The QNX runtime was built for QNX SDP 8.0, x86_64, using QNX `qcc` and tested in a QNX virtual machine.

Typical build command from a QNX SDP environment:

```sh
qcc -Vgcc_ntox86_64 -o medguard_x86 qnx/medguard_x86.c
```

Copy the binary to the QNX target, then run:

```sh
/tmp/medguard_x86
cat /tmp/medguard_audit.log
```

The exact transfer command depends on the target IP and host environment.

## Scope and safety

This is a controlled software simulation. It is not connected to physical medical equipment, is not clinically validated or certified, and must not be used to control patient-care devices. The reported 99.80% blocked figure applies only to the recorded 1,005-command test workload; it is not a general security effectiveness claim.

## Before public submission

1. Verify build and run instructions from a clean environment.
2. Add a full open-source license file (for example, MIT) only if you are authorized to license all included code.
3. Replace illustrative dashboard event descriptions with exact audit-log evidence where available.
4. Record a demo showing the QNX terminal output and clearly identify the dashboard as a presentation frontend unless a real data bridge is implemented.
