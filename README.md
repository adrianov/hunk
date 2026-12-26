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
- A side-by-side diff with word highlights, folding, and syntax color
- Hover and Command-click navigation through the project
- Navigation in Ruby with Rails and RSpec, Jbuilder, ERB, Slim, C++, Rust, and env files
- Review comments you can copy as `` `path:line` `` markdown

## Open a repository

Open a repository with **"Open"**, from **"Open Recent"**, by dropping its folder on the window, or by passing a path when you start Hunk. With no path, Hunk opens the last repository, or the current directory.

The toolbar chooses how to read the repository:

- **"Merge Request"** is the work on this branch since it was cut, plus anything still uncommitted. The base starts as the branch that work was cut from.
- **"Uncommitted"** is the worktree against HEAD, including a new file.
- **"Staged"** is the index.
- **"Last Commit"** is HEAD against its parent.
- **"Today's Changes"** is what changed since local midnight, including uncommitted work on this branch.

Hunk remembers the mode. On main or master, opening the repository prefers a dirty worktree, then today's commits, then the last commit. You can type another base or branch. The status bar says when this request would conflict with its target, and how far local main or master is from its origin.

## The diff

Each changed file has two panes. Drag the border between them, or double-click it to split the space evenly. Long lines wrap. Changed words are marked inside the line. Blank rows keep corresponding lines on the same row. Right-click a pane and choose **"Show File as Written"** to read that file in order; **"Align Changes"** puts the blank rows back.

Unchanged stretches fold. Click the bar to open a fold. The file header stays put while you scroll.

Syntax color follows the language. A markdown file can switch from the diff to a rendered document. A picture file shows the image in the diff. A new file, or an unchanged file you open beside the request, uses one pane.

Select text the way you would in an editor. Copy with **"Copy"**, or choose **"Copy Diff"** for a unified diff. **"Find Selected Text in Files"** puts the selection into search. **"Revert Selection"** writes the selected text on the right back to the left side. **"Show Git Blame"** adds the date and author of each line. **"Discard Changes"** puts a whole file back to the old side; Hunk asks first.

## Languages

Hunk indexes the repository on disk. These files support hover and jump:

| Language | Files |
| --- | --- |
| Ruby, with Rails and RSpec | `.rb`, `.rake`, `.ru`, `.gemspec`, `Gemfile`, `Rakefile`, `Brewfile`, `Vagrantfile`, `config.ru` |
| Jbuilder | `.jbuilder`, `.json.jbuilder` |
| ERB | `.erb`, `.app` |
| Slim | `.slim` |
| C and C++ | `.c`, `.h`, `.hh`, `.cpp`, `.hpp`, `.cc`, `.cxx`, `.m`, `.mm` |
| Rust | `.rs` |
| Env | `.env`, `env.example`, `app.env`, and other files named `env` or `env.*` |

### Syntax color

Every language in the table above is colored. These languages are colored as well:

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

Hover a name to see where it is defined, and Command-click on macOS, or Control-click on Linux, to open that file at the line.

| You point at | Opens |
| --- | --- |
| A method, class, constant, or local | That definition |
| A call on a class, such as `has_many` | That class's method |
| A model such as `User` | `app/models/user.rb` |
| A name in an ERB, Slim, or Jbuilder template | The Ruby definition |
| A key in an env file | The `ENV.fetch` or `ENV[]` line that reads it |
| An `I18n.t` key | The locale line that defines it |
| A markdown link, or a path in the file | That repository file |
| `require_relative 'helper'` | That file beside the one that names it |
| A Rails partial | That template |
| A VCR cassette named in a spec | That cassette file |
| A C++ or Rust call | That function |
| A C++ or Rust type | That definition |

A name that exists only in the previous version is labeled (previous) and opens on the old side.

## Review comments

Click a line number to comment. **"Comment"** (⌘↩, or Ctrl+Enter on Linux) does the same for the selected line. Select several lines and click a line number to comment the whole interval. Double-click a comment to jump back to that line.

**"Copy Reviews"** (⇧⌘C, or Ctrl+Shift+C on Linux) writes markdown an agent can read:

```markdown
# Review: feature vs origin/main

File references are `path:line` on the new side.

## `src/app.cpp:42`
> return value;

The nil check is missing when the user is blank.
```

A span is `` `path:first-last` ``. A comment on the old side is marked `(old)`. **"Clear Reviews"** removes every comment. Auto cleanup, on by default, drops a review when that line's text changes.

## The file list

Files are grouped by folder, in the same order as the diff. Each file shows how many lines were added and removed.

**Filter files** matches names. **Search in files** matches text. When the request itself has nothing to show, both searches list files from the rest of the repository.

Right-click a file or folder for **"Copy Relative Path"**, **"Copy Full Path"**, or **"Copy Diff"**. On a folder, **"Show All Files in the Directory"** lists every file there. A check on a file marks it reviewed and hides it until that file changes. **"Mark as Reviewed"** does the same from the file-list menu.

## While Hunk is open

Switch back to the window and the diff reloads. A save in another program, a base that moves, and a renamed branch show up on their own.

**"View → Theme"** follows the system, or switches to **"Dark"** or **"Light"**.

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
