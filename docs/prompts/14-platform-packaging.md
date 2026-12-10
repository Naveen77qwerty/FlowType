# Prompt 14 — Platform Packaging (On Hold)

Do not start until the owner resumes release work after reviewing the AI status. This task is packaging work only; it does not authorize publishing or creating a version release.

Read `docs/architecture.md` and the current `README.md`. First agree on supported operating systems, minimum versions, architectures, and package formats with the owner. Then add reproducible CMake packaging steps and document Qt runtime requirements.

For Linux, verify Qt's Wayland platform plugin, native Wayland launch, keyboard input, high-DPI sizing, close/reopen behavior, useful missing-plugin errors, and XWayland fallback. Test Hyprland when a suitable environment is available. Test Windows and macOS on their native builders; list any target that could not be checked instead of claiming support without evidence.

Acceptance:

- Build and packaging steps are reproducible from a clean checkout.
- The supported OS matrix lists only targets that were actually built and smoke-checked.
- No installer or package is published and no version release is prepared.
