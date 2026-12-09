# Security policy

## Supported versions

Only the **latest release** receives security fixes. While the project is `0.x`, fixes are shipped as a new patch or minor release; older releases are not patched.

## Reporting a vulnerability

Please **do not open a public issue**. Use GitHub's Private Vulnerability Reporting:

<https://github.com/j0rd4nc0d3s/voodoo-osd/security/advisories/new>

Include the affected version, a description, and steps or a proof of concept to reproduce.

Target timelines (best effort, this is a volunteer project):

| Step | Target |
|------|--------|
| Acknowledge the report | 7 days |
| Initial assessment | 14 days |
| Fix or mitigation released | 90 days |

Reporters are credited in the advisory unless they prefer otherwise.

## Scope

The DLL is loaded **inside the process of a game**, so anything that lets an attacker run code or crash that process is in scope. In particular:

- Memory-safety bugs (buffer overflows, integer overflows, use after free) in the proxy, including in Glide call forwarding and overlay drawing.
- DLL loading: loading the real `glide2x.dll` / `glide3x.dll` from an unintended location (search-path or current-directory hijacking).
- Parsing of `glideovl.ini`: unbounded lengths, invalid ranges, malicious paths.
- Log file handling (unbounded growth, writing outside the DLL folder).
- File writes: the proxy writes only the log (next to the DLL) and into the validated `benchmarks_dir` and `screenshots_dir`. Writing anywhere else, getting a network or Windows folder accepted, or overwriting an existing file is a vulnerability.
- The configuration tool (`voodoo-osd.exe`, when released): it must write only the chosen `glideovl.ini`, its own `voodoo-osd.ini` and our DLLs and `glideovl.ini` in a folder the user chose, and delete only files that carry our version resource (plus `glideovl.ini` and `glideovl.log` on confirmation). Overwriting or deleting any other file, touching the Windows or system folders, accepting a network, UNC or CD-ROM path, following a path from `voodoo-osd.ini` without validating it again, or reading outside the bounds of a game `.exe` it parses is a vulnerability. The tool has no network code.
- Integrity of release artifacts (checksums, attestations, workflow supply chain).

Out of scope: bugs in games, in the real 3dfx driver, or in Windows 98 itself; and attacks that already require write access to the game folder, since that already allows replacing the DLL directly.
