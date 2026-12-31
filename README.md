<img src="icons/hunk.png" align="right" width="80" alt="">

# Hunk

Hunk is a desktop app for reviewing Git changes on macOS and Linux. It gives you a merge request view of your local branch, including edits you haven’t committed.

Compare versions side by side, follow a call into an unchanged file, and comment on a line or a range. Copy the review as Markdown for a teammate or a coding agent.

[Choose a comparison](#choose-a-comparison) · [Review changes](#review-changes) · [Share a review](#share-a-review) · [Navigation](#navigation) · [Languages](#languages) · [Build from source](#build-from-source)

![Hunk showing Today's Changes, a side-by-side diff, and a definition on hover](docs/screenshot.webp)

## Choose a comparison

Drop a Git repository folder onto Hunk or choose **“Open”**. Pick a mode in the toolbar:

| Mode | What you see |
| --- | --- |
| “Merge Request” | Changes since the branch diverged from its base, plus uncommitted edits if it’s the current branch. |
| “Uncommitted” | Staged and unstaged changes since `HEAD`, plus untracked files. |
| “Staged” | Only what you’ve staged for the next commit. |
| “Last Commit” | The latest commit compared with its first parent. |
| “Today's Changes” | Commits on the current branch since local midnight, plus uncommitted changes. |
| “Full Project” | Every tracked and untracked file in the worktree. Uncommitted changes are shown against `HEAD`. File bodies are read as those files come into view. |

In **“Merge Request”** mode, Hunk suggests a base. Use **Base** and **Branch** to compare other branches without checking them out. The status bar flags merge conflicts with the target.

A folder that has no Git repository is listed the same way as “Full Project”, straight from disk: every readable file, with hidden entries and very large files kept out. Wiki links in those notes open their target the same way.

## Review changes

Scan the added and removed line counts on the right of the file list. Select a file to compare the base on the left with the branch on the right. Hunk highlights changed words and folds long stretches of unchanged code. A very long line shows its start and an ellipsis, and copying the line still copies all of it. A changed function or Markdown section stays open. Click a fold to see more context. As you save edits, Hunk refreshes the diff without losing your place.

- **Find related code.** Filter files by name or search their contents. If nothing in the diff matches, Hunk searches the rest of the repository. In “Full Project”, that filter or search also keeps only the matching files in the diff. To search for a phrase in the diff, select it and choose “Find Selected Text in Files”.
- **Read a file in order.** Right-click a pane and choose “Show File as Written” to remove the blank rows that align the two versions. Choose “Align Changes” to restore them.
- **Check the history.** Choose “Show Git Blame” to see the date and author of each line’s last change in aligned columns sized to the dates shown. Drag the right edge of that column to change its width, and double-click the edge to restore the default. That width stays the next time Hunk opens. A binary file or picture shows the commit that last changed that file. That choice stays on for the file the next time Hunk opens. Each commit keeps its color across both panes. Amber marks uncommitted lines. Edits that only change spaces or move lines stay with the earlier commit. Hover over the author to see their name and email on the left, with the commit time and short hash on the right. The full Markdown message scrolls below that header. Named links show the address they open. Right-click that popup to choose “Copy Revision” or “Copy Revision and Description”.
- **See who changed a file.** The file title shows who created the file and when, and under that who last modified it and when. Names line up on the left, dates and clocks line up separately on the right, and that block stays on the right of the title. When the same person created and last modified the file, the name appears only on the first line. When the created and modified times are the same, that history is one line. Hovering it shows "Created by" and "Modified by", with each author's email. Those times follow the file across a rename. An uncommitted edit shows as the last modification.
- **Preview the result.** Switch a Markdown file from “Source” to “Rendered” to compare formatted text, tables, Mermaid diagrams, and pictures. An Obsidian picture embed like `![[Island.png]]` draws inline, resolved like wiki links: beside the note, at the root, or anywhere under it, and a plain `![alt](picture.png)` beside the note draws too. A man page such as `man/ls.1` has the same switch and shows the formatted page. That choice belongs to that file. The rendered document is drawn in that file panel and scrolls with the other files, and its title separates it from the previous file. Select text in that rendered page and copy it from the context menu. A png, jpg, gif, webp, avif, or svg file is shown as a picture. Changed images appear side by side. The heading shows each picture’s width, height, and file size. A small svg is drawn at a readable size. A picture wider than the pane is fitted smoothly, and can be opened at full size by a click or “Show Full Size”. A picture that already fits keeps the plain pointer. A picture that cannot be read shows “No picture”. A binary file shows its type and size. A compiled Interface Builder .nib shows its tree: the file's owner class, the views of each window, and the outlet connections. A minified JavaScript or CSS file keeps its opening comment, then shows its type and size.
- **Track your progress.** Click the checkmark beside a file or select several files and choose “Mark as Reviewed”. Reviewed files stay hidden until they change. When they return, Hunk highlights what changed since your review.

### Undo changes

Right-click selected text and choose **“Revert Selection”** to restore just that part from the left side. With nothing selected, the command restores the changed block under the pointer.

For whole files, right-click them in the file list and choose **“Discard Changes”**. After confirmation, Hunk restores both the working tree and the staging area to match the left side. Files that didn’t exist on the left are deleted.

## Share a review

Click a line number on either side to leave a comment. For a range, select the lines first, then click a line number in the selection. You can also right-click the text and choose **“Add Review”**, or use **“Comment”** (⌘↩ on macOS, Ctrl+Enter on Linux).

The review panel opens with the comment list beside the editor. Drag the divider to resize them. Double-click a comment to return to the code.

**“Copy Reviews”** (⇧⌘C on macOS, Ctrl+Shift+C on Linux) puts your comments on the clipboard as Markdown. Each one includes a `path:line` reference and the code you’re commenting on:

```markdown
## `app/models/user.rb:42`
> email.downcase

Can we handle a missing email address here and add a test for it?
```

Ranges use `path:first-last`. The `(old)` label marks line numbers from the left side. To share the patch instead of the comments, select text or files and choose **“Copy Diff”**.

Hunk saves comments locally, outside the repository. They follow unchanged lines when they move. By default, Hunk removes comments when the lines change or disappear. Turn off automatic cleanup in the review panel to keep them.

## Navigation

Hover over a name to preview its definition. The comment above it is shown as Markdown, with the comment marks and extra blank lines removed. **Command-click** on macOS or **Control-click** on Linux to open the target in Hunk, even if the file hasn’t changed. If the popup is already showing that target, the click opens it at once. Filter files narrows the list, and that click opens the definition file when the filter hides it. Hunk first looks for a file whose name matches, then searches file text, and keeps the result in memory until the next refresh. A class whose file matches the name can open before the text search finishes. A definition or call in the hovered file opens from that file before the repository search finishes. Code taken from inside a script region, such as a definition in an HTML file, colors as that embedded language even though the snippet shows no tags.

| In the diff | Opens |
| --- | --- |
| A Ruby method call, class, constant, or local variable | Its definition or assignment |
| A key in a constant hash | That key, or a use such as `CONST[:name]` or `CONST.fetch(:name)` |
| A Ruby method definition | A call to that method |
| A Rails model such as `User` | Its definition in `app/models/user.rb` |
| A Rails association, boolean field, or database column | The declaration or the column in the schema; a boolean predicate such as `active?` opens that field |
| An RSpec helper or shared example | The block that defines it |
| A Ruby name in an ERB, Slim, or Jbuilder template | The Ruby definition |
| A form `action:` name | That controller `def` or admin action |
| A Rails partial name | The partial’s template |
| A key in `.env` or another environment file | The Ruby line that reads it with `ENV.fetch` or `ENV[]`, or the whole `case` when that read is a `when` line |
| An `I18n.t` key | The translation in the locale file (hover to preview the message) |
| A Ruby `require` or `require_relative` path | The referenced file in the repository |
| A VCR cassette name in a spec | The recorded cassette file |
| A C, C++, or Rust function, type, or variable | Its definition or declaration |
| A C++ type the project does not define | The `#include` line that names it |
| A C++ function, type, or variable definition | A use of that name |
| A Rust `mod` name | The module file |
| A local Markdown link or a file path in code | The linked file in the repository |
| A Markdown link to a web page, like a GitHub issue | That page in the browser |
| An Obsidian wiki link, like [[Note Name]] | The linked note or picture in the folder: beside the file, at the root, or anywhere under it |

A name on the left pane opens the previous version of that definition or call, on the left. If a definition exists only in the previous version, Hunk labels it `(previous)` and opens it on the left.

## Languages

These files support syntax highlighting, hover previews, and jumps to related code:

| Language | Files |
| --- | --- |
| Ruby, Rails, and RSpec | `.rb`, `.arb`, `.rake`, `.ru`, `.gemspec`, `Gemfile`, `Rakefile`, `Brewfile`, `Vagrantfile`, `config.ru` |
| ERB | `.erb`, `.app` |
| Jbuilder | `.jbuilder`, `.json.jbuilder` |
| Slim | `.slim` |
| Environment files | `.env`, `.env.*`, `env`, `env.*`, `*.env` |
| C and C++ | `.c`, `.h`, `.hh`, `.cc`, `.cpp`, `.cxx`, `.hpp`, `.m`, `.mm` |
| Rust | `.rs` |
| Swift | `.swift` |
| Python | `.py`, `.pyi`, `.pyw` |
| Go | `.go` |
| JavaScript | `.js`, `.jsx`, `.mjs`, `.cjs`, `.ts`, `.tsx` — and the `<script>` bodies of `.html`, `.htm`, `.xml`, `.svg`, and `.vue` |

Hunk also highlights these languages and file formats:

| Language or format | Files |
| --- | --- |
| CMake | `CMakeLists.txt`, `.cmake` |
| CSS, SCSS, and Sass | `.css`, `.scss`, `.sass` |
| Desktop entries | `.desktop` |
| Elixir | `.ex`, `.exs` |
| Gherkin | `.feature` |
| HTML, XML, SVG, Vue, and property lists | `.html`, `.htm`, `.xml`, `.svg`, `.vue`, `.plist`, `.plist.in`, `.xcscheme`, `.xcworkspacedata`, `.entitlements`, `.xib`, `.storyboard` — a tag colors its name, brackets, attribute names, and attribute values separately, and `&amp;` entities as numbers; inside `.html`, `.vue`, and `.erb` files a `<script>` body colors as JavaScript and a `<style>` body as CSS; in `.html`, `.htm`, `.xml`, `.svg`, and `.vue` that script body also hovers and jumps to its JavaScript definitions |
| Old-style plist strings | `.strings` |
| Java | `.java` |
| JSON | `.json`, `Package.resolved` |
| Kotlin | `.kt`, `.kts` |
| Lua | `.lua` |
| Man pages | `.1` through `.8` |
| Markdown | `.md`, `.markdown`, `.mdc`, `.cursorrules` |
| PHP | `.php` |
| Shell and build scripts | `.sh`, `.bash`, `.zsh`, `Dockerfile`, `Dockerfile.*`, `Makefile`, `Makefile.*`, and a file whose first line is a shell shebang |
| SQL | `.sql` |
| TOML | `.toml`, `Cargo.toml`, `Cargo.lock` |
| Gemfile.lock | `Gemfile.lock` |
| Git and Docker ignore | `.gitignore`, `.dockerignore` |
| CODEOWNERS | `CODEOWNERS` |
| Alloy | `.alloy` |
| Scheme and tree-sitter queries | `.scm` |
| Xcode project | `project.pbxproj` |
| YAML | `.yml`, `.yaml` |

## Build from source

You need Git, CMake 3.22 or later, a C++20 compiler, Meson, Ninja, and Qt 6.9 or later with Widgets, SVG, Concurrent, and WebEngine Widgets. The first configure and build download dependencies, including libmagic, libwebp, libavif, dav1d, and mandoc.

From the Hunk source directory, configure the build for your platform.

**macOS** with Qt installed via Homebrew:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
```

**Linux:** install Qt separately and use the build tools for your distribution:

- Debian or Ubuntu: `sudo apt install build-essential cmake git meson ninja-build`
- Fedora: `sudo dnf install gcc-c++ cmake git meson ninja-build`

Replace the example path with your Qt installation directory:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/Qt/6.9/gcc_64
```

On either platform, build, run the tests, and open a repository:

```sh
cmake --build build --parallel 8
ctest --test-dir build --output-on-failure
./build/hunk /path/to/repo
```

Run `./build/hunk` without a path to reopen the last repository. On first launch, Hunk uses the current directory.

## License

[MIT License](LICENSE) · Copyright © 2026 Peter Adrianov
