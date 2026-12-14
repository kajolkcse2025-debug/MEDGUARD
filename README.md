\# MEDGUARD — Self-Protecting Medical Device Runtime



\*\*MEDGUARD\*\* is a QNX-based security gateway prototype designed to protect a simulated medical-device runtime by validating incoming commands before forwarding approved requests to a separate device process.



\## Key Features



\- Command authorization validation.

\- Operational value-range validation.

\- Sequence-number validation.

\- Rejection and logging of unauthorized requests.

\- Separate gateway and simulated device processes.

\- Audit logging on the QNX virtual machine.

\- Browser dashboard connected to the QNX audit log through a local Python and SSH bridge.



\## Architecture



```text

Command Input

&#x20;    |

&#x20;    v

MEDGUARD Security Gateway (QNX)

&#x20;    |

&#x20;    +---- Authorization Validation

&#x20;    |

&#x20;    +---- Range Validation

&#x20;    |

&#x20;    +---- Sequence Validation

&#x20;    |

&#x20;    +---- Audit Logging

&#x20;    |

&#x20;    v

Approved Commands Only

&#x20;    |

&#x20;    v

Simulated Device Process

```



The dashboard retrieves recorded audit information from the QNX virtual machine through SSH using a local Python HTTP server.



\## Repository Structure



```text

MEDGUARD/

├── frontend/

│   └── index.html

├── qnx/

│   └── medguard\_x86.c

├── docs/

│   └── SUBMISSION\_CHECKLIST.md

├── server.py

├── README.md

└── LICENSE

```



\## Technology Stack



\- QNX SDP 8.0

\- C

\- QNX `qcc` compiler

\- Python 3

\- HTML, CSS and JavaScript

\- SSH

\- VirtualBox (QNX test environment)



\## Building the QNX Runtime



From a configured QNX SDP environment:



```sh

qcc -Vgcc\_ntox86\_64 -o medguard\_x86 qnx/medguard\_x86.c

```



Copy the compiled executable to the QNX virtual machine and run:



```sh

chmod +x /tmp/medguard\_x86

/tmp/medguard\_x86

```



The runtime writes audit information to:



```sh

/tmp/medguard\_audit.log

```



Inspect the audit log:



```sh

cat /tmp/medguard\_audit.log

```



\## Running the Dashboard



\### Prerequisites



\- Windows or another supported host environment.

\- Python 3.

\- A running QNX virtual machine.

\- SSH connectivity to the QNX target.

\- SSH key authentication configured for the QNX account.



\### Start the Python bridge



From the repository root:



```powershell

python server.py

```



The local dashboard server starts at:



```text

http://127.0.0.1:8765

```



Open that address in a browser.



The dashboard retrieves audit data through the `/api/status` endpoint.



To test the API:



```powershell

Invoke-RestMethod http://127.0.0.1:8765/api/status

```



The dashboard refreshes the retrieved audit information periodically.



\*\*Note:\*\* The dashboard displays recorded audit-log data. Periodic refresh does not mean the dashboard provides live medical-device telemetry.



\## Test Results



In the demonstrated test workload:



| Metric | Result |

|---|---:|

| Commands inspected | 1,005 |

| Commands blocked | 1,003 |

| Commands approved | 2 |

| Blocked percentage | 99.80% |



The test demonstrated the gateway's rejection of unauthorized command requests and its recording of security events.



These results apply only to this specific simulated test workload.



\## Scope and Safety



MEDGUARD is a controlled software prototype and simulation.



\- It is not connected to physical medical equipment.

\- It is not clinically validated or certified.

\- It must not be used to control patient-care devices.

\- The reported test results are not a general security-effectiveness guarantee.

\- The dashboard displays audit-log information rather than certified real-time device monitoring.



\## Future Improvements



\- Integration with physical or dedicated QNX target hardware.

\- Expanded security test coverage.

\- Additional authentication and audit-integrity mechanisms.

\- More comprehensive automated testing.

\- Enhanced monitoring and reporting.



\## Project Goal



MEDGUARD explores how a dedicated security gateway can validate commands and isolate a simulated medical-device process in a QNX environment.



