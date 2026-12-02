# Development workflow

Start major changes from the published main branch and use a development branch. Commit verified milestones and push them to the existing InvarWarp repository. Keep changes to IBM OS/2 and Workplace Shell reversible. Keep VM images, IBM system files, transfer media, credentials, and personal data outside the repository and release archives.

Use the development VM to verify the build and take native screenshots. Keep the backup VM separate. For changes that affect startup or window handling, take a development snapshot and test recovery. Update the README, architecture, and changelog with the tested scope and remaining limits.

Before a new version, build with the pinned Open Watcom toolchain and run the release packaging script with the intended version tag. Merge the verified branch into main through GitHub. Create the incremented tag on the merged commit, retain previous releases and the Apache-2.0 license, and publish alpha or beta builds as prereleases. Download the published archive and compare its SHA-256 with the tested local output.
