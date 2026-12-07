# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Pass-through `glide2x.dll` proxy: loads the real Glide 2.x runtime by absolute path and forwards all 163 exports (no overlay yet). Optional `glideovl.ini` / `glideovl.log` (size-limited).
- Repository scaffolding: community files, CI, CodeQL, workflow linting and a verifiable release workflow.
