# Releasing

Releases are built and published **only** by the `Release` workflow (`.github/workflows/release.yml`) when a version tag is pushed. Nothing is built or uploaded by hand.

## Versioning

[Semantic Versioning](https://semver.org/). While the project is experimental, versions are `0.x.y` (breaking changes may happen in minor versions). Pre-release suffixes (`-rc.1`, `-beta.1`) are published as GitHub *pre-releases*.

## Steps

1. **Bring the README translations up to date.** `README.md` is the reference; `README.es.md`, `README.fr.md`, `README.de.md`, `README.it.md` and `README.nl.md` must be translated from its current text, with the hash on their first line updated. Run `tools/check-translations.sh --strict`: the release workflow runs it too, and a stale hash stops the release before anything is built (see [CONTRIBUTING.md](../CONTRIBUTING.md#translations)).
2. **Update the changelog in a PR.** In `CHANGELOG.md`, rename the contents of `[Unreleased]` into a new section `## [X.Y.Z] - YYYY-MM-DD` (leave an empty `[Unreleased]` above it). The workflow fails if the section for the tag version is missing or empty. Open the PR and wait for CI to pass.
3. **Merge the PR** (squash) into `main`.
4. **Tag the updated `main`:**

   ```sh
   git checkout main
   git pull --ff-only
   git tag -a vX.Y.Z -m "vX.Y.Z"
   git push origin vX.Y.Z
   ```

5. **Watch the workflow** (`Actions` → `Release`, or `gh run watch`). It will:
   - check that the tag is `vX.Y.Z[-suffix]`, that the commit is on `main`, that `CHANGELOG.md` has a section for the version and that the README translations are in sync with `README.md`;
   - build with the pinned toolchain (the two proxies and `voodoo-osd.exe`), check their version resources and package `voodoo-osd-X.Y.Z-win9x-i686.zip`, then check its contents (`tools/check-package.sh`: exactly the expected files, the DLLs and the tool byte for byte the built ones);
   - create a build-provenance attestation for the zip (which carries `voodoo-osd.exe`, so the attestation and `SHA256SUMS` cover it);
   - generate `SHA256SUMS`, create the release as a **draft** with the notes from the changelog, upload the assets, and then publish it.
6. **Verify the result:**

   ```sh
   gh release verify vX.Y.Z --repo j0rd4nc0d3s/voodoo-osd
   gh release download vX.Y.Z --repo j0rd4nc0d3s/voodoo-osd
   sha256sum -c SHA256SUMS
   gh attestation verify voodoo-osd-X.Y.Z-win9x-i686.zip --repo j0rd4nc0d3s/voodoo-osd
   ```

## Immutable releases

The repository uses immutable releases: once a release is published, its tag and assets can no longer be changed or deleted-and-recreated, and the tag name cannot be reused. **If something goes wrong, do not try to move or re-push the tag: publish the next patch version** (for example `v0.1.1`) with the fix.

If the workflow fails **before** the release is published (for example the changelog check), no immutable release exists yet: fix the problem on `main` through a PR, delete the tag (`git push origin :refs/tags/vX.Y.Z`, plus any leftover *draft* release) and tag again. Once the release is published, that is no longer possible.

## Adding the i586 variant

Uncomment the `cpu: 5r` / `arch: i586` entry in the `build` matrix of `release.yml`. The zip is then named `voodoo-osd-X.Y.Z-win9x-i586.zip`, attested together with the others and listed in the same `SHA256SUMS`.

## Maintenance

- Action versions and the pinned toolchain (Open Watcom release + SHA-256, Glide header commit + hashes) are updated deliberately: Dependabot covers Actions; the toolchain pins live in `.github/actions/setup-toolchain/action.yml` and `tools/fetch-glide-headers.sh`.
