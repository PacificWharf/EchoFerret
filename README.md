# Echo Ferret

**Trust nothing. Verify everything.**

Echo Ferret is an open-source, policy-driven security monitoring daemon for Linux. It is designed to continuously verify that a system operates within explicitly defined security boundaries, detect unauthorized configuration changes, identify suspicious runtime activity, and report software maintenance requirements.

Rather than relying exclusively on known attack signatures or vulnerabilities, Echo Ferret compares the observed state and behavior of a system against its intended state and behavior. Its purpose is to identify when something has changed, determine whether that change violates an established policy, and provide actionable information to the system administrator.

## Project Status

Echo Ferret is in early development. The CLI currently prints the application version. The monitoring capabilities and daemon architecture described below are planned.

### Try the version command

Building the CLI requires GNU Make, CMake and a C++20 compiler. On Debian or Ubuntu, install the build dependencies with APT.

```sh
sudo apt install build-essential cmake
```

From the project root, build and run the CLI as your regular user.

```console
$ make build
$ ./build/echoferret version
0.1.0
```

The build stays in the project directory. Run `make doctor -- --build` to check just the build requirements. The full `make doctor` report also checks test dependencies. To review and install missing packages for just the build, run `make doctor fix -- --build`. Press Enter to decline. See [DEVELOPMENT.md](DEVELOPMENT.md#installing-missing-packages) for details.

## Objectives

- Detect unauthorized changes to system configuration, permissions, privileges, and exposed services.
- Verify the effective filesystem access of users and service accounts against administrator-defined policies.
- Detect suspicious or unauthorized runtime activity through host-based intrusion detection.
- Identify available software updates, including security updates, across supported package ecosystems.
- Provide clear, actionable findings with sufficient context to investigate their causes.
- Operate as a lightweight, independently useful Linux daemon without requiring a centralized management server or web interface.
- Provide a modular and extensible foundation for additional security monitoring capabilities.

## Design Philosophy

### Authorization is explicit

An action or configuration is not considered authorized simply because it is technically permitted by the operating system, has existed for a long time, or has not previously caused a problem. Authorization is defined by an administrator-controlled policy.

Echo Ferret must distinguish between observed state, previously observed state, and authorized state. Discovering a new configuration must not automatically add it to an allowlist or otherwise establish it as trusted.

### Monitor state and behavior

Security monitoring requires more than periodic configuration checks. A system may appear correctly configured while an application is performing unauthorized actions. Conversely, a configuration change may create a security exposure before anyone attempts to exploit it.

Echo Ferret is intended to monitor both:

- **System state:** What permissions, accounts, services, packages, and other configuration currently exist?
- **Runtime behavior:** What actions are users, applications, and processes actually performing?

### Observe before intervening

Echo Ferret is initially a detection and reporting system, not an enforcement mechanism. It should not modify permissions, terminate processes, block network traffic, disable services, or install updates in response to a finding.

Intrusion prevention and automated remediation may be considered in the future, but they are outside the initial scope and must not become implicit behavior.

### Prefer transparency over complexity

Policies and findings should be human-readable, deterministic where practical, and explainable. Echo Ferret should report why a finding was generated, what was observed, and which policy was violated rather than relying on unexplained risk scores.

### Minimize overhead and dependencies

Echo Ferret is intended to run continuously on systems with different workloads and resource constraints. Monitoring should be configurable, use event-driven mechanisms where appropriate, and avoid unnecessary filesystem traversal, process polling, network traffic, and data collection.

## Planned Capabilities

The following capabilities describe the planned project scope. They are not necessarily scheduled for the first release.

### Filesystem Permissions and Access Monitoring

Filesystem security is a foundational capability of Echo Ferret. The objective is to verify what users and service accounts can actually access, not merely whether permission bits on individual files have changed.

Planned functionality includes:

- Monitoring changes to file and directory ownership, group ownership, and Unix permission bits.
- Inspecting POSIX access control lists (ACLs), including default ACLs where applicable.
- Evaluating account access to explicitly monitored filesystem paths.
- Detecting unexpected grants of read, write, execute, or directory traversal permissions.
- Detecting the loss of access required for legitimate application operation.
- Identifying access changes resulting from group membership, inherited permissions, or changes to parent directories.
- Monitoring security-relevant filesystem attributes, file capabilities, and setuid/setgid permissions.
- Accounting for symbolic links, mount boundaries, and filesystem-specific behavior where supported.

For example, an administrator may authorize a service account to read application data and write to its own working directory while prohibiting access to sensitive data elsewhere on the system. Echo Ferret should generate a finding if that account unexpectedly acquires access to a prohibited path, even if the underlying file permissions themselves have not changed.

Effective access evaluation must distinguish between account-level permissions and the actual security context of a running process. Linux capabilities, supplementary groups, mount namespaces, mandatory access control, and systemd sandboxing may affect runtime access. Initial implementations may support a limited subset of these mechanisms, but unsupported or indeterminate access must not be reported as definitively denied or secure.

Filesystem monitoring must support explicit path scopes and exclusions. A default-deny policy applies only within its defined monitoring scope; it is not a claim that every path on the host has been evaluated.

### Identity and Privilege Monitoring

Planned functionality includes:

- Detecting the creation, modification, or removal of user and group accounts.
- Monitoring changes to supplementary group memberships.
- Detecting unexpected administrative privileges and changes to sudo configuration.
- Identifying unexpected authentication or login activity involving service accounts.
- Monitoring changes to SSH authorized keys and other security-relevant authentication configuration.
- Detecting unexpected privilege escalation and changes to process credentials where observable.

### Network and Port Monitoring

Echo Ferret is intended to verify that network services and connections operate within defined network policies.

Planned functionality includes:

- Enumerating TCP listening sockets and UDP bound sockets.
- Identifying associated processes, users, and services where available.
- Monitoring unexpected socket creation, removal, or binding changes.
- Validating permitted protocols, ports, local addresses, and associated service identities.
- Distinguishing loopback-only bindings from bindings to external interfaces or wildcard addresses.
- Monitoring unauthorized outbound connections and unexpected network destinations where supported.
- Detecting unauthorized changes to firewall rules and network configuration.

A bound or listening socket does not necessarily imply that the corresponding port is reachable from another machine. Echo Ferret should distinguish local socket state from verified network exposure and avoid claiming reachability unless it has actually been established.

### Software Inventory and Update Monitoring

Echo Ferret is intended to monitor installed software and report maintenance requirements without automatically installing or removing packages.

Initial package ecosystems of interest are:

- **APT:** Installed packages, available upgrades, and security-related updates on supported Debian-based distributions.
- **npm:** Explicitly tracked packages or project dependencies, including installed versions, compatible updates, and newer published releases.

Planned functionality includes detecting unexpected software installations or removals, distinguishing security updates when reliable metadata is available, and reporting failed or stale update checks. Additional package managers and software ecosystems may be supported through independent monitoring modules.

Update availability is a maintenance advisory unless a separate policy establishes it as a violation. Refreshing package metadata, contacting external registries, and the frequency of update checks should be explicitly configurable. Echo Ferret must not install upgrades on its own.

### File and Configuration Integrity Monitoring

Planned functionality includes:

- Monitoring designated system configuration files, executables, scripts, and other security-sensitive files.
- Detecting unexpected content changes using cryptographic hashes and metadata comparisons.
- Detecting file creation, deletion, replacement, and ownership changes within monitored locations.
- Monitoring systemd units, cron jobs, timers, SSH configuration, and other common persistence mechanisms.
- Maintaining administrator-approved integrity baselines without silently accepting subsequent changes.

A detected change is not necessarily malicious. Findings should distinguish between an observed change, a policy violation, and an indication of potential compromise.

### Host-Based Intrusion Detection (HIDS)

Echo Ferret is intended to detect suspicious activity on the host through configurable rules and behavioral policies, including activity that does not immediately change persistent system configuration.

Planned detection capabilities include:

- Repeated authentication failures and unexpected successful logins.
- Unauthorized process execution or unexpected child processes launched by monitored applications.
- Attempts to access prohibited files and directories where supported by the event source.
- Unexpected privilege escalation or changes in process security context.
- Suspicious modifications to system configuration and persistence mechanisms.
- Unexpected network connections initiated by monitored processes.
- Abnormal resource utilization or other configurable behavioral indicators.
- Attempts to disable security monitoring, alter audit configuration, or tamper with security records.

An application behavioral policy may, for example, specify which directories a service account may access, which executables it may launch, which sockets it may bind, and which network destinations it may contact. Activity outside those boundaries should be evaluated against the policy and reported when appropriate.

Detection should use documented operating system events and explicitly defined rules rather than assume that unusual activity is necessarily an intrusion. Detection coverage will depend on the available telemetry, kernel features, configuration, and privileges.

### Event Correlation and Incident Detection

Individual security events do not always provide sufficient context to identify a potential intrusion. Echo Ferret is intended to correlate related findings using information such as timestamps, process identities, process ancestry, account identities, service identities, and affected resources.

Related events may be grouped into a potential security incident to reduce alert fatigue and provide a more useful account of what occurred. Correlation should preserve the underlying evidence and distinguish direct observations from inferred relationships.

### Network-Based Intrusion Detection (NIDS)

Network intrusion detection is a longer-term capability. Echo Ferret may integrate with established network monitoring and intrusion detection engines, such as Suricata, to ingest network security events and correlate them with host activity.

Potential use cases include detecting port scanning, suspicious DNS activity, known malicious traffic patterns, unexpected communication between systems, and indications of data exfiltration.

Developing a comprehensive packet inspection or signature engine from scratch is not an initial project objective. Network visibility will depend on sensor placement, available traffic, and encryption.

### Additional System Monitoring

The modular architecture should allow future monitoring of additional security-relevant system state, including running and enabled services, scheduled tasks, storage mounts and mount options, kernel modules, security subsystem configuration, and the health of the monitoring daemon itself.

## Policy Model

Policies describe the system state and behavior that an administrator considers authorized. Echo Ferret evaluates observations against these policies to determine whether findings should be generated.

The intended policy system should support:

- Explicit allowlists and denylists, with configurable default behavior and documented rule precedence.
- Rules scoped by user, group, service, process, filesystem path, protocol, port, or other relevant resource.
- Required conditions in addition to prohibited conditions, allowing the loss of expected access or services to be detected.
- Configurable severity, monitoring frequency, and exclusions.
- Human-readable, version-controllable policy files.
- Policy validation before activation and clear reporting of invalid or unsupported rules.
- Explicit approval of policy and baseline changes; no automatic authorization of observed drift.

Resources outside the configured monitoring scope should be distinguishable from resources that have been evaluated. A check that cannot be performed or whose result is indeterminate must not be treated as compliant.

The policy syntax and configuration format have not yet been finalized. Any configuration examples introduced during development should be identified as proposals until a schema is implemented and documented.

## Proposed Architecture

Echo Ferret should be organized around independent monitoring modules and a shared policy evaluation and reporting pipeline. Modules should collect observations without each implementing its own unrelated policy, persistence, or notification framework.

```mermaid
flowchart TD
    OS[Linux operating system] --> FS[Filesystem and identity]
    OS --> NET[Network and services]
    OS --> PKG[Software inventory and updates]
    OS --> EVT[Runtime and integrity events]
    FS --> OBS[Observation and event normalization]
    NET --> OBS
    PKG --> OBS
    EVT --> OBS
    POL[Administrator-defined policies] --> ENG[Policy evaluation]
    OBS --> ENG
    ENG --> FIND[Findings and event correlation]
    FIND --> HIST[Local state and history]
    FIND --> REPORT[CLI, logs and notifications]
```

| Component | Responsibility |
| --- | --- |
| Daemon core | Lifecycle management, scheduling, configuration, and coordination of monitoring modules. |
| Monitoring modules | Collection of system state and runtime events through defined interfaces. |
| Observation layer | Normalization of observations and events, including source and collection status. |
| Policy engine | Evaluation of observations against administrator-defined authorization rules. |
| State and history | Storage of relevant observations, approved baselines, findings, and incident history. |
| Correlation engine | Association of related security events into potential incidents. |
| Reporting layer | Presentation of findings through the command-line interface, system logs, and future notification integrations. |

Echo Ferret should support a hybrid monitoring model: event-driven collection for supported real-time changes and periodic reconciliation to establish current state, detect missed events, and check sources that do not provide reliable event notifications. Initial scans are necessary to establish current state; event streams alone are not sufficient.

Monitoring capabilities should be independently configurable. A failed or unavailable monitoring module should be reported as a coverage or health issue rather than silently ignored or allowed to invalidate unrelated checks.

## Findings and Reporting

A finding should provide sufficient context to understand and investigate a detected condition. Where applicable and available, it should include:

- A timestamp and stable finding identifier.
- The originating monitoring module and observation source.
- The affected user, process, service, file, or network resource.
- The observed state or activity and the expected or authorized state.
- The violated policy rule and assigned severity.
- Previous state, suspected cause, and supporting evidence when available.

Reporting should distinguish informational events, maintenance advisories, policy violations, monitoring failures, and potential security incidents. Persistent violations should be deduplicated or summarized appropriately rather than generating an identical alert every monitoring interval. Resolved findings should remain distinguishable from active findings.

Local operation should be sufficient for initial deployments. Structured output, notifications, remote event forwarding, and centralized multi-host management are potential future capabilities, not prerequisites for using the daemon.

## Technical Direction

Echo Ferret uses C++20 and targets Debian and Ubuntu on x86-64. CMake is the intended build system. Minimum supported operating system versions remain open.

Potential Linux interfaces and supporting technologies include:

| Technology | Intended use |
| --- | --- |
| POSIX and Linux system interfaces | File metadata, account information, process credentials, and operating system state. |
| libacl | Inspection of POSIX filesystem ACLs. |
| inotify | Event-driven monitoring of filesystem metadata and content changes. |
| fanotify | Broader filesystem event and access monitoring where supported. |
| Linux Audit | Security-relevant system events and attribution. |
| Netlink and procfs | Socket, network, and process information. |
| systemd journal and D-Bus APIs | Authentication, service, and system event collection. |
| APT interfaces and npm registries | Software inventory and update information. |
| SQLite | Potential embedded persistence for observations, findings, and history. |
| eBPF | Potential future kernel-level runtime monitoring. |

These technologies are candidates, not mandatory dependencies. Implementations should prefer stable, documented interfaces and established libraries over unnecessarily recreating operating system functionality. More advanced monitoring mechanisms should be introduced when they provide a clear benefit over simpler approaches.

## Security and Reliability

As a security monitoring application, Echo Ferret must be designed with its own attack surface and failure modes in mind.

- Run with the minimum privileges necessary for enabled monitoring capabilities, using privilege separation where appropriate.
- Protect policy files, approved baselines, persistent state, and communication interfaces against unauthorized modification.
- Treat collected data, external package metadata, and configuration input as untrusted; validate inputs and avoid unsafe shell command construction.
- Require no public network listener by default. Any remote integration must be explicitly configured.
- Avoid unnecessary collection of credentials, file contents, and other sensitive information. Apply appropriate access controls and retention limits to collected data.
- Detect and report monitoring failures, event loss, stale data, insufficient privileges, and unsupported checks. Silence must not be interpreted as proof of compliance.
- Bound resource consumption through configurable monitoring scopes, intervals, queue limits, and retention policies.
- Preserve administrator configuration and approved policy across application upgrades.

Echo Ferret is not a substitute for operating system access controls, firewall rules, timely security updates, backups, or established security practices. A compromised kernel or sufficiently privileged attacker may disable, modify, or deceive a local monitoring daemon. Echo Ferret cannot guarantee detection of all attacks, and remote reporting may improve visibility without eliminating this limitation.

## Development Direction

Development should be incremental, with each capability implemented, tested, and documented before expanding the scope. Correctness, predictable behavior, and a maintainable architecture take priority over the number of supported checks.

The following is a proposed order of development, not a fixed release schedule:

| Stage | Focus |
| --- | --- |
| Foundation | CMake build, daemon and CLI lifecycle, logging, configuration, monitoring interfaces, observation and finding models, and automated tests. |
| Filesystem and identity | Scoped effective-access evaluation, ownership and permission checks, account and group monitoring, policy evaluation, and reconciliation. |
| Network and software | Socket and service inventory, network policy checks, APT and npm update reporting. |
| System integrity | Approved integrity baselines, configuration and persistence monitoring. |
| Host intrusion detection | Security event collection, runtime behavioral policies, process attribution, and incident correlation. |
| Distribution and deployment | Stable systemd integration, Debian packages, release automation, and signed APT distribution. |
| Extended capabilities | Network IDS integrations, remote reporting, and optional centralized multi-host management. |

Packaging and deployment work may proceed earlier as needed for testing and distribution.

### Initial Development Priorities

The first implementation should establish the foundation required for a working, testable security daemon rather than attempt to implement the entire planned feature set.

A useful first end-to-end milestone is to define a scoped filesystem policy for an existing Linux account, evaluate the account's supported effective permissions against that policy, and report both authorized and unauthorized access accurately. The implementation should handle missing paths, insufficient inspection privileges, unsupported cases, and invalid policies explicitly.

The initial monitoring model should also establish how a finding is created, identified across subsequent checks, reported, and resolved. Unit tests should cover policy evaluation and permission logic; integration tests should use controlled temporary files, directories, and test identities on an isolated Linux environment where practical. Production accounts and data should not be modified as part of testing.

New modules should build on the shared architecture instead of introducing incompatible configuration, logging, or policy systems. External dependencies and architectural decisions should be justified and documented as they are introduced. Features that are not implemented must be clearly distinguished from working functionality.

## Deployment and Distribution

Echo Ferret is intended to operate as a native Linux systemd service with an accompanying command-line interface. A graphical interface, container runtime, centralized server, and external database should not be required for normal standalone operation.

The proposed package and executable naming conventions are:

| Identifier | Proposed name |
| --- | --- |
| Package | `echoferret` |
| Command-line interface | `echoferret` |
| Daemon | `echoferretd` |
| Systemd service | `echoferret.service` |
| Configuration directory | `/etc/echoferret/` |
| Persistent state directory | `/var/lib/echoferret/` |
| C++ namespace | `echoferret` |

The long-term distribution goal is to provide native Debian packages (`.deb`) through a signed APT repository, enabling standard package management commands such as `sudo apt install echoferret` once the appropriate repository is configured. Official distribution repository inclusion may be pursued in the future.

Echo Ferret should require explicit initial policy configuration before reporting a system as compliant. Installation and upgrade procedures should not silently replace administrator-approved policies or authorize previously unauthorized state.

Build instructions, installation procedures, command-line usage, configuration reference, and platform support details will be added as these interfaces become available.

## Contributing

Contributions, bug reports, and technical discussions are welcome. Changes should align with the project's goals of correctness, transparency, modularity, security, and minimal operational overhead.

Please include relevant tests and documentation when introducing new capabilities or changing existing behavior. Security findings should be reported responsibly and must not include credentials, sensitive system configuration, or private user data in public issue reports.

## License

Echo Ferret is released under the [MIT License](LICENSE).

---

A [Pacific Wharf](https://www.pacificwharf.dev) project.
