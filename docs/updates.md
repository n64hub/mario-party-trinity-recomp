# Updates

The launcher looks for a newer release and can put it in place (decision 95). `src/updater.cpp` does the work and says at
its top what it takes and refuses, and how the files are swapped; `src/update_page.cpp` is its page.

What a release has to have for it, or players of older versions can't update to it:

- The tag `v<version>`, as a full release: a draft or a prerelease is passed over.
- The archives' usual names and their one top folder (`MarioPartyTrinityRecompiled-v<version>-windows-x64`), with the
  program under the name it has now.
- Only files and folders in them, with plain ASCII names: an archive with a link is refused.
- `--version`, which the new program is run with once before it is put in place: it prints the version and ends with 0,
  without a window.

An update starts the program again with the arguments it was started with. Exit to Launcher, in the question asked before
quitting a game, starts it with `--launcher` alone, which opens the launcher for a player who skips it too (decision 135).

## Testing it

Build a commit with a lower `COMBINED_VERSION`, and `UPDATE_TEST_SERVER="http://127.0.0.1:<port>"` defined for
`src/updater.cpp` (never in a release: it allows plain HTTP). It then asks that server for `/releases`, a list as GitHub's
API gives it, and `/download/v<version>/<archive>`. Unpack it in a folder of its own with a `portable.txt`, and let it
update itself to an ordinary build.
