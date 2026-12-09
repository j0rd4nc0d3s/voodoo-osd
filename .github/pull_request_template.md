## What and why

<!-- Short description. Link issues with "Closes #123". -->

## Checklist

- [ ] The title is a valid Conventional Commit (the PR is squash-merged)
- [ ] It builds (`make CPU=6r all`) with no warnings, and `cppcheck` is clean
- [ ] Tested on real hardware: **yes / no** — if yes, which game(s), card(s), Windows version:
- [ ] `CHANGELOG.md` updated under `[Unreleased]` (or not user-visible)
- [ ] I followed the security rules in `CLAUDE.md` (bounded strings, validated INI values, absolute DLL paths)
- [ ] If `README.md` changed: the five translations are updated, or this PR says which ones are still pending
