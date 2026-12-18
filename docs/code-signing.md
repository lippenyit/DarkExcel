# Code signing policy

**Status** — The published v0.1.0 preview is unsigned. DarkExcel is seeking approval for the SignPath Foundation program. Preparing the integration does not mean the Foundation has approved this project or signed a release.

The following attribution applies only to releases explicitly identified as signed through this program.

> Free code signing provided by [SignPath.io](https://about.signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).

## Responsibilities

| Role | Maintainer | Responsibility |
| --- | --- | --- |
| Author and committer | [lippenyit](https://github.com/lippenyit) | Maintain source, build scripts and the release workflow. |
| Reviewer | [lippenyit](https://github.com/lippenyit) | Review external contributions before merging, including dependency and workflow changes. |
| Signing approver | [lippenyit](https://github.com/lippenyit) | Check the source revision, build origin and files, then approve each signing request manually in SignPath. |

All maintainers must use multi-factor authentication on GitHub and SignPath. The same maintainer currently holds all three roles. External contributions require maintainer review. The maintainer will investigate reported signing issues and cooperate with the Foundation if a signature needs to be revoked.

## Scope and verification

Only the DarkExcel executable and installer built from this repository on GitHub-hosted Windows runners are eligible. The portable ZIP contains a copy of the executable. The ZIP itself is verified with SHA-256. No third-party binaries are submitted for signing. See the [build workflow](../.github/workflows/windows.yml), [signing configuration](../signing/artifact-configuration.xml) and [privacy policy](privacy.md).

For a release marked as signed, check **Properties → Digital Signatures** on the installer or extracted executable. Verify the signature and timestamp before relying on the publisher identity. A checksum alone does not authenticate the publisher. Report discrepancies through [GitHub Issues](https://github.com/lippenyit/DarkExcel/issues) with the version and download URL. Do not include workbooks, credentials or sensitive screenshots.
