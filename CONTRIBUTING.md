# Contributing

## Pull requests

* Target the `v3` branch. Pull requests are squash-merged.
* Add a bullet for each user-visible change under `## Unreleased` in [CHANGELOG.md](CHANGELOG.md). The clock shows these bullets when it offers an update, so write them for users.
* Do not change `ESPHamClock/version.h`. It always shows the last release, and a check fails pull requests that change it. Only `release/*` branches change the version.
* Build the firmware as described in the [README](README.md#building-the-firmware). The pull request check builds it too.

## Publishing a release

Pushing a version tag builds the firmware, signs it, creates a GitHub release and offers the update to all clocks. See [firmware.yml](.github/workflows/firmware.yml). The workflow refuses a tag that does not match `ESPHamClock/version.h`.

1. Create `release/3.12` from `v3`. In one commit, set the version to `3.12rc1` and rename `## Unreleased` to `## v3.12`. The clock shows the bullets from that section when it asks whether to update. Tag the commit `v3.12rc1` and install it over USB.
2. Add a commit that sets `3.12rc2`, tag it `v3.12rc2` and let the clock update itself. Only clocks running a release candidate are offered another one. Fix problems with pull requests to `v3`, then rebase the release branch onto `v3` and tag the next candidate.
3. Open a pull request from `release/3.12` to `v3` that sets the version to `3.12`, keeping the `## v3.12` section and adding an empty `## Unreleased` above it. Squash-merge it and tag the merged commit `v3.12`. Clocks running a candidate are offered this too.
4. Delete the release branch, the candidate tags and releases (`gh release delete v3.12rc1 --cleanup-tag`), and the candidate images in the S3 bucket.

A clock that can not start can not update itself, so do not skip the test.
