# Updating Omega Kit

- Update README.md in the same change as the code, assets, launcher or tools. State what changed and where players can find it. For internal changes, update the relevant verification or development note.
- Keep the quick start short. Replace stale instructions and move detailed controls, technical notes and test results to Controls.txt, GUIDE.md and TESTING.md.
- Run `python tools/build.py` to refresh the resource indexes and the plain-text Read me.txt, then `python tools/build.py --check` before committing. Check installed game and Workshop references when they change.
