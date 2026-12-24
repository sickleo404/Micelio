# Publishing Micelio

Use English for all new interface strings, parameter labels, presets, documentation, examples, release notes and GitHub content. Keep the product name Micelio. Preserve stable identifiers and verify older projects before publishing.

1. Update the version in the application, resources, plugin, tests, packaging script and guide links. Update CHANGELOG.md and release/NOTE.md. Start the notes with a level-two heading containing Micelio, the version and a space.
2. Follow BUILD.md. Review the English interface, refresh screenshots and keep USER-GUIDE.txt identical in the repository root and dist.
3. Replace the three ZIP files in release with the new archives. Copy the corresponding digest list to release/SHA256.txt. Set release/VERSION to the numeric version.
4. Run `python3 tools/verify.py "v$(cat release/VERSION)"`. Review the staged files for private data. Push the version change together with the verified release files to main.
5. The release workflow checks the archives and runs the field and Lab tests before publishing. Verify the public downloads, tag, notes and checksums. Keep past release assets intact.
