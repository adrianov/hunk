# Hunk

<p>
  <img src="icons/hunk.png" width="96" alt="Hunk">
</p>

Hunk is a merge-request diff for the repository on your computer. It runs on macOS and Linux.

Open a branch and you get the view a GitHub or GitLab merge request gives you: the files that changed, the old and new sides, and a comment on the line you are reading. The request stays local, so it includes edits you have not committed yet. A name in the diff opens the definition it points at, including a file this request never touched.

![Hunk with a file list and a side-by-side diff](docs/screenshot.png)

Copyright © 2026 Peter Adrianov. Licensed under the [MIT License](LICENSE).

## At a glance

- A merge-request view on your machine, in the shape of a GitHub or GitLab request
- The same window on macOS and Linux
- A side-by-side diff with word highlights, folding, and syntax color
- Hover and Command-click navigation through the project
- Navigation in Ruby with Rails and RSpec, Jbuilder, ERB, Slim, C++, Rust, and env files
- Review comments you can copy as `` `path:line` `` markdown

## A branch, as a merge request

The toolbar chooses how to read the repository. **"Merge Request"** is the work on this branch since it was cut, plus anything still uncommitted. The base starts as the branch that work was cut from, and you can type another ref. **"Uncommitted"** is the worktree against HEAD, including a new file. **"Staged"** is the index. **"Last Commit"** is HEAD against its parent. **"Today's Changes"** is what changed since local midnight, including uncommitted work on this branch. Base shows that tip minus today's commits, such as `origin/main~4`. Hunk remembers the choice. On main or master, opening the repository prefers a dirty worktree, then today's commits, then the last commit.

The branch list shows local branches, newest change first, with the current one selected. Typing in Base or Branch narrows that list, and a ref you type is accepted when you press Return. Right-click the field, or a name in the list, and choose **"Copy Branch Name"**. Renaming the current branch updates the field while Hunk stays open.

The status bar names the target when this request would conflict with it, and it says how many commits local main or master is ahead of or behind its origin.

Open a repository with **"Open"**, from **"Open Recent"**, by dropping its folder on the window, or by passing a path when you start Hunk. With no path, Hunk opens the last repository, or the current directory.

## The diff

Each changed file has two panes. Drag the border between them, or double-click it to split the space evenly. Long lines wrap. Changed words are marked inside the line. A line that only changes its indent keeps each side's own spaces, outside the red and green. The comparison follows a review diff: `-w -W --no-prefix --diff-algorithm=histogram`. Blank rows keep corresponding lines on the same row. Right-click the left or right pane of a file and choose **"Show File as Written"** to drop those blank rows for that file only, so each pane reads as that file, with the same red and green. **"Align Changes"** puts the blank rows back. Hunk remembers the choice.

The function around a change stays open, and so does a short block, with a comment above that block. A long block that is not a function folds, and so do other long unchanged stretches, down to a few lines beside the edit. Click the bar to open it, or the arrows to reveal 20 lines at a time. The file header stays put while you scroll, and it shows when the file was last saved.

Syntax color follows the language, including Ruby inside an ERB or Slim template, keys and values in an env file, keys in a JSON file, and markdown. A `.json.jbuilder` file colors as Ruby. A `.yml` cassette colors as YAML. A `.cursorrules` file colors as markdown. A `CMakeLists.txt` file colors as CMake. A `.feature` file colors as Gherkin. A markdown file can switch from the diff to a rendered document. A png, jpg, gif, or webp file shows the picture in the diff, old and new side by side when it changed, with its size and modified time in the file heading. Changed blocks are tinted red on the old side and green on the new, and a change inside a code block tints those lines. A new file, or an unchanged file you open beside the request, uses one pane.

Select text the way you would in an editor. Double-click a word and drag to grow the selection by words; double-click that word again and the whole line is selected. Dragging past the pane scrolls the file and the selection continues. Copy with **"Copy"**, or choose **"Copy Diff"** to put those rows on the clipboard as a unified diff. **"Find Selected Text in Files"** puts the selection into search. **"Revert Selection"** writes the selected text on the right back to the left side, or reverts the changed block under the pointer when nothing is selected. The diff stays on screen while that text is replaced. A file that then matches the left side leaves the list. **"Show Git Blame"** on that menu adds the blame gutter for the file under the pointer.

Right-click a changed file and choose **"Discard Changes"** to put that whole file back to the old side. Hunk asks first.

## Languages

Hunk indexes the repository on disk. Hover a name to see where it is defined, and Command-click on macOS, or Control-click on Linux, to open that file at the line. A key in an env file opens the `ENV.fetch` or `ENV[]` line that reads it.

### Navigation

| Language | Files |
| --- | --- |
| Ruby, with Rails and RSpec | `.rb`, `.rake`, `.ru`, `.gemspec`, `Gemfile`, `Rakefile`, `Brewfile`, `Vagrantfile`, `config.ru` |
| Jbuilder | `.jbuilder`, `.json.jbuilder` |
| ERB | `.erb`, `.app` |
| Slim | `.slim` |
| C and C++ | `.c`, `.h`, `.hh`, `.cpp`, `.hpp`, `.cc`, `.cxx`, `.m`, `.mm` |
| Rust | `.rs` |
| Env | `.env`, `env.example`, `app.env`, and other files named `env` or `env.*` |

In a Jbuilder, ERB, or Slim file, hover opens the Ruby name. In a view, a partial name opens that template.

Ruby navigation includes Rails and RSpec: a model, an association, a schema column, a helper, a `let`, `described_class`, a shared example, and a constant assigned on a module a class includes open the place they name.

### File jumps

Command-click, or Control-click on Linux, also opens:

- a markdown link
- a path written in a comment or a string
- `require_relative 'helper'`
- a Rails partial
- a VCR cassette named in a spec

### Syntax color

Every language in the navigation table is colored. These languages are colored as well:

| Language | Files |
| --- | --- |
| Python | `.py`, `.pyi`, `.pyw` |
| JavaScript and TypeScript | `.js`, `.jsx`, `.mjs`, `.cjs`, `.ts`, `.tsx` |
| Go | `.go` |
| Java | `.java` |
| Kotlin | `.kt`, `.kts` |
| Swift | `.swift` |
| Shell | `.sh`, `.bash`, `.zsh`, `Dockerfile`, `Makefile` |
| CSS | `.css`, `.scss` |
| HTML | `.html`, `.htm`, `.xml`, `.svg`, `.vue` |
| JSON | `.json` |
| TOML | `Cargo.toml`, `Cargo.lock`, `.toml` |
| Man pages | `ls.1`, other files named `*.1` through `*.8` |
| YAML | `.yml`, `.yaml` |
| SQL | `.sql` |
| PHP | `.php` |
| Lua | `.lua` |
| Elixir | `.ex`, `.exs` |
| Markdown | `.md`, `.markdown`, `.cursorrules` |
| CMake | `CMakeLists.txt`, `.cmake` |
| Gherkin | `.feature` |

An unknown file whose lines are only `KEY=value` colors as env. A markdown file can switch from the diff to a rendered document.

## Navigation

The diff is somewhere to read code, so a name opens.

Hover a method, class, constant, or local. The popup shows the file and line, the comment above the definition, the signature, and the body, colored and wrapped like the diff. A definition in the file you are reading is labeled Same file. Command-click on macOS, or Control-click on Linux, opens that file at the line, and the file stays in the list beside the request. The pointer is a hand when that click opens a place.

A call on a class shows that class's method, including a chain built from a declaration such as `has_many`. A `define_method` declaration opens the same way, including a name built from a word list. A call on a local named after that class opens the method too, including one from an included module. A model such as User opens `app/models/user.rb`, and so does `belongs_to :user`. A column name shows its line in the schema. A constant shows its assignment, including inside `"#{...}"` and `/#{...}/`. A local shows the assignment in that method, and a method parameter shows that def line. An attr_reader name shows that instance-variable assignment. The same hover works in an ERB or Slim template, and for a name inside a string or a regex.

In a C++ file, a function call opens that function. A type opens its class, struct, or enum, and an enumerator opens that value. A local, a parameter, or a field opens the line that declares it. A call on a value, such as `text.indexOf`, opens a method only when that type is in the project.

In a Rust file, a function call opens that function. A type opens its struct, enum, trait, or alias, and an enum variant opens that value. A const or static opens its definition, and the definition opens a use. When that use opens a block, the popup shows the whole block. A local, a parameter, or a field opens the line that declares it. A call on a value opens a method only when that type is in the project. A `mod` name opens that module file.

Command-click a markdown link, a path written in a comment or a string, or `require_relative 'helper'` to open that repository file. In a view, a partial name such as `shared/item` opens that template. In a spec, a cassette name such as `payments/success` opens that VCR file. Hover a key in an env file to see the `ENV.fetch` or `ENV[]` line that reads it. Hover the key inside an `I18n.t` call to see the message the repository's locale files give that key: the default locale from `config/application.rb` wins, then the rest, and the last file that defines the key wins within one locale. Command-click that key to open the locale file at the line that defines it.

A name that exists only in the previous version is labeled (previous) and opens on the old side. When several files define the same name, the one in the closer folder opens.

## Review comments

Click a line number to comment. **"Comment"** (⌘↩, or Ctrl+Enter on Linux) does the same for the selected line. Select several lines and click a line number to comment the whole interval. Double-click a comment to jump back to that line. Each comment has its own delete control. Comments stay with the app, on this computer, and they follow a line when it moves and the text still matches.

**"Copy Reviews"** (⇧⌘C, or Ctrl+Shift+C on Linux) writes markdown an agent can read:

```markdown
# Review: feature vs origin/main

File references are `path:line` on the new side.

## `src/app.cpp:42`
> return value;

The nil check is missing when the user is blank.
```

A span is `` `path:first-last` ``. A comment on the old side is marked `(old)`. **"Clear Reviews"** removes every comment. Auto cleanup, on by default, drops a review when that line's text changes or the line leaves the file.

## The file list

Files are grouped by folder, in the same order as the diff, and the list follows the pointer. Each file shows how many lines were added and removed. The totals stay visible at the bottom.

**Filter files** matches names. **Search in files**, under that, matches text, highlights the hits, and leaves those lines unfolded. When the request itself has nothing to show, both searches list files from the rest of the repository, and choosing one opens it.

Right-click a file or folder for **"Copy Relative Path"**, **"Copy Full Path"**, or **"Copy Diff"**. **"Copy Diff"** copies the unified diff of that file, or of every selected file. On a folder, **"Show All Files in the Directory"** lists every file there, and **"Hide Unchanged Files"** returns to the request. On a file, or from the pane menu, **"Show Git Blame"** adds a gutter on both sides with the date and author of each line, in a color shared by that commit. Hover a line for the email and the commit message. **"Hide Git Blame"** turns the gutter off.

A check on a file marks it reviewed and hides it until that file changes. The file-list menu has **"Mark as Reviewed"** for the file under the pointer, or for every selected file. Lines from that review stay a lighter red and green; lines changed since then are stronger. The bar under the list brings those files back. On a file that is not part of the request, the check is Close and only removes it from the list.

## While Hunk is open

Switch back to the window and the diff reloads. A save in another program, a base that moves, and a renamed branch show up on their own. A reload that lands while you are still reading waits until you stop scrolling, so the pane never re-renders under the pointer. An unchanged diff keeps its place, including where you had scrolled. When the diff changes, the file you are reading stays where it was, and the file list stays stuck to it: rows added before it or after it leave the scroll alone. Ignored files are left alone.

**"View → Theme"** follows the system, or switches to **"Dark"** or **"Light"**. The code uses the theme's monospace size; the rest of the window uses the theme's text size. The Dock, the app switcher, and the Linux taskbar show the Hunk icon. **"About Hunk"** (the application menu on macOS, **"Help"** on Linux) shows that icon, the version, and the copyright.

## Build

Hunk needs CMake, a C++20 compiler, Qt 6.9 or newer (Widgets, Svg, Concurrent, and WebEngine), and git. Configuring the build downloads the interface theme and the markdown library.

macOS, with Qt from Homebrew:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
ctest --test-dir build --output-on-failure
```

Debian or Ubuntu:

```sh
sudo apt install build-essential cmake git
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/Qt/6.9/gcc_64
cmake --build build
```

Fedora:

```sh
sudo dnf install gcc-c++ cmake git
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/Qt/6.9/gcc_64
cmake --build build
```

Run it:

```sh
./build/hunk
./build/hunk /path/to/repo
```

A path opens that repository as a merge request.

## License

Copyright © 2026 Peter Adrianov

[MIT License](LICENSE).
