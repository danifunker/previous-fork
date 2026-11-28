# Previous (fork with automation support)

This is a fork of [Previous](https://sourceforge.net/projects/previous/), the
NeXT computer emulator, which is developed in Subversion at
`svn://svn.code.sf.net/p/previous/code`. Upstream's own documentation is in
`readme.previous.txt`.

The command line options, remote control (`--cmd-fifo`, `--control-socket`),
serial port host connections and exit values for running Previous unattended
were contributed from this fork (ported from Hatari 2.6.1) and are now part of
upstream's `branch_filesharing` (r1874, reworked by Andreas Grabher). This
fork tracks that branch unmodified and adds:

- `automation.howto.txt`: step-by-step use of those features for automated
  tests and CI.
- `.github/workflows/release.yml` and `macos/previous.entitlements`: macOS
  (signed and notarized), Linux and Windows builds and releases.

## Branches

- `upstream`: unmodified snapshots of Previous (`branch_filesharing` since
  r1874; earlier snapshots are of trunk).
- `main`: `upstream` plus the files above.

To follow upstream, export a new revision onto `upstream` and merge it into
`main`.

## Releases

`.github/workflows/release.yml` builds macOS (universal app), Linux (x86_64,
arm64) and Windows (x86_64) archives. To publish a release:

- Actions tab > "Build and release" > "Run workflow": pick the branch, enter
  a new tag such as `r1862-1` in "release_tag", run. The workflow builds
  everything, creates the tag and publishes the release.
- Or push a tag (`git tag r1862-1 && git push origin r1862-1`).

A manual run with "release_tag" left empty only builds; the archives are
attached to the run (Summary page, "Artifacts").

Every macOS build, release or not, is signed with a Developer ID and
notarized by Apple, so the app opens without warnings. There is no ad-hoc
fallback: a run fails if signing or notarization isn't possible or isn't
accepted. It needs these repository secrets:

- `MACOS_CERTIFICATE` (Developer ID Application `.p12`, base64) and
  `MACOS_CERTIFICATE_PWD`
- for notarization either `MACOS_NOTARIZE_API_KEY` (App Store Connect `.p8`,
  base64), `MACOS_NOTARIZE_API_KEY_ID`, `MACOS_NOTARIZE_API_ISSUER`, or
  `MACOS_NOTARIZE_APPLE_ID` + `MACOS_NOTARIZE_PASSWORD` (app-specific
  password) + `MACOS_TEAM_ID`

The Mac App Store isn't an option for this project: its terms conflict with
the GPL.

## License

Previous is free software under the GNU General Public License, version 2 or
(at your option) any later version, and so is this fork. See `gpl.txt`.
