# Security policy

Security fixes target the current pre-1.0 beta and the development branch.
Older experimental builds and third-party forks may lack fixes. Report the
exact version, installation method and commit if available.

## Report privately

Use the repository’s [private vulnerability form](https://github.com/scolapvsta/WallpaperLab/security/advisories/new)
when available. If GitHub does not offer that option, open a public issue
asking only for a private security contact. Keep all technical details private
until a maintainer provides a private channel. See
[GitHub’s reporting guide](https://docs.github.com/en/code-security/how-tos/report-and-fix-vulnerabilities/report-privately).

Include affected features, the desktop and distribution, prerequisites, impact
and a minimal reproduction using synthetic data on systems you control. Mention
whether the issue requires a downloaded project, an enabled integration,
administrator access or a specific compositor. Remove passwords, tokens,
personal directories, private media and session identifiers from all evidence.

## Operational boundaries

- Run the app and its installers as a normal user. Review missing system
  packages before approving package-manager changes.
- Treat downloaded scenes, web projects and shell hooks as untrusted inputs.
  Review commands before enabling a hook. Use disposable profiles for testing.
- System login deployment is separate and privileged. Review the
  [recovery instructions](docs/LOGIN_SCREEN.md) before testing activation.
- Obtain binaries and checksums from the official release. Compare the
  embedded build commit with the release revision. A checksum distributed
  alongside a binary detects corruption but cannot authenticate the publisher.
