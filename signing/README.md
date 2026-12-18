# Signing a DarkExcel release

The [Windows workflow](../.github/workflows/windows.yml) builds from source on a GitHub-hosted runner. Pushes to main produce only unsigned test artifacts. Signing is disabled by default and requires a separately approved SignPath project.

## One-time setup after acceptance

1. Enable MFA for all project members. Install the SignPath GitHub App for this repository only. Link the GitHub.com trusted build system to the project.
2. Configure [artifact-configuration.xml](artifact-configuration.xml) in SignPath. Confirm the Foundation's artifact preview selects exactly the two copies of DarkExcel.exe and the MSI. Require the product name and matching version. Check the installer subject and author.
3. Restrict signing in SignPath to the official repository, the Windows workflow, GitHub-hosted runners and reviewed release tags. Require explicit human approval for each request. The workflow's own checks cannot replace server-side policy.
4. Save the organization ID, project slug, signing policy slug and artifact configuration slug as GitHub Actions variables named `SIGNPATH_ORGANIZATION_ID`, `SIGNPATH_PROJECT_SLUG`, `SIGNPATH_SIGNING_POLICY_SLUG` and `SIGNPATH_ARTIFACT_CONFIGURATION_SLUG`. Store a submitter-only token in the GitHub Actions secret `SIGNPATH_API_TOKEN`. Never commit credentials or grant approval rights to the automation.

## Each release

1. Review the commit, including build scripts and pinned dependencies. Match the resources in `src/app.rc` to the MSI version in `installer/DarkExcel.wxs`. Create a matching reviewed tag such as `v0.1.1`.
2. Run **Windows build** on that tag with signing enabled. Verify the source, tag, artifact paths, metadata and build origin in SignPath before approving the request manually.
3. Download the **DarkExcel-signed** artifact only after the verification step succeeds. The workflow extracts the MSI and portable executable, checks both signatures and the outer MSI, requires timestamps and regenerates SHA-256 checksums. Inspect the result before publishing. The workflow has no release write permission.
4. Publish the verified files together with checksums and a **Code signing policy** link. Preserve the unsigned status of earlier releases.

See [SignPath's GitHub integration](https://docs.signpath.io/trusted-build-systems/github) and [artifact configuration examples](https://docs.signpath.io/artifact-configuration/examples).
