# Hunk

Local merge-request diff for macOS and Linux. Qt 6, side-by-side, with review comments you can paste to an LLM agent.

Copyright © 2026 Peter Adrianov. Licensed under the [MIT License](LICENSE).

## Features

- Open a git repository and read the branch like a pull request. File → Open Recent lists repositories you opened, newest first. The toolbar shows the repository path in the normal text color. The dock and the app switcher on macOS show the Hunk icon sharp, in the system rounded shape, and the taskbar on Linux shows it
- File list grouped by folder, and the diff lists files in that same order. The list selects the file under the pointer. Filter files matches names. When no changed file matches that name, it lists matching paths from the rest of the repository, and choosing one opens that file. Search in files, under that, matches file content, highlights it in the diff, and leaves those lines unfolded. When the changeset has no match, that search lists files from the rest of the repository, and choosing one opens it at the matching line. Two panes with a draggable border (double-click evens it), wrapped lines, syntax colors (keywords, methods, variables, strings, comments, `.env` keys and values, ERB and Slim with Ruby inside the tags, and markdown headings, bold, italic, strike, code, and links), word highlights, sticky file header with the file's last modified time on disk. A markdown file has one title, with its added and removed counts, and that title switches between the diff and a GitHub-style document (headings, tables, task lists, highlighted code, and Mermaid diagrams); a change shows the old and new documents side by side, with changed blocks tinted red on the old side and green on the new, and only the changed lines tinted inside a code block. Neighbouring changed blocks share one full-width band with a colored left edge. In a markdown diff, Command-click, or Control-click on Linux, a link such as `[METRICS.md](OPENTELEMETRY/METRICS.md)` to open that repository file in the diff. In any file, a path such as `config/initializers/http.rb` in a comment or string opens the same way. In Ruby, `require_relative 'bot_task_id'` opens that file beside the one that names it, and `require 'rails_helper'` opens that file from the repository root or under `spec`, `test`, `lib`, or `app`. Right-click a file or folder in the list to copy its relative path. On a changed file in merge request, uncommitted, or staged mode, that menu also has Discard Changes, which puts the worktree and index back to the old side of the comparison after a confirm. On a folder, that menu also has Show All Files in the Directory, or Hide Unchanged Files. Shift-click, or Command-click on macOS and Control-click on Linux, selects more than one, and copying puts each path on its own line. A file you already reviewed is highlighted when its diff changes again. Lines from that review stay a lighter green and red; lines changed since then are stronger
- A changed block stays open when it has 200 unchanged lines or fewer, matching the diff's own context. Longer blocks collapse to a few lines beside each change, and lines outside the block stay folded. Click the bar to show them, or the side arrows to show 20 lines and leave the rest folded
- New files, and unchanged files opened beside the changeset, use one pane. Hover a `.env` or `env.*` key such as `PRODUCT_IMAGE_RETENTION_HOURS` to see the `ENV.fetch` or `ENV[]` line that reads it, and Command-click opens that line. Hover a Ruby call, class, constant, or local — including one inside an ERB or Slim template — to see where it is defined: the file and line, or Same file when it is in the file you are reading, the comment above it, the signature, and the whole body, using the free screen space and scrolling only when it still does not fit, colored and wrapped like the diff, with the shared indent removed. A call on a class, such as `Products::AdditionalFieldsFromPostgres.call`, shows that class's method. A call on a local, such as `io.write`, stays quiet. A local assigned from a method that returns a class, such as `parent = order_trigger.tpsl_exchanger` then `parent.store_leg_quantity!`, shows that method on the class. A scope or `has_many` chain counts too: `scope = current_user.exchanger_triggers.active` then `scope.public_find` shows `public_find` on `ExchangerTrigger`. A method in the same file, such as `settings.precision_for` where `def settings` returns `MarketSettings.for` and that returns a subclass of `Base`, shows `precision_for` on that class. A call such as `MarketSettings.precision` shows that method, even when a schema column has the same name. A model such as User opens `app/models/user.rb` even when that file has no diff and other files reopen the class. A nested class such as `Telemetry::KarafkaMonitor` shows the wrapping module around that class. A class declaration such as `has_many :comments`, `up_down(:active_requests, ...)`, or `counter(:missing_items, ...)` shows when you hover that name on the class, including `http.active_requests`. A chain such as `Telemetry::Metrics::VirtualProducts.errors.add` or `.operation_duration.measure` shows that method on the class the declaration builds. A method in that file that returns the class, such as `def metrics = Telemetry::Metrics::ProductFeeds`, does the same for `metrics.generate_duration.measure`. An endless method that only forwards, such as `def self.price(...) = new(...).price`, also shows that shortcut and the body of the method it calls. A method written as `memoize def cart_items` opens that method. A shorthand keyword such as `online_order:` opens that same-name method, including a `memoize def online_order` in the same file. A constant such as `DEFAULT_PAYMENT`, `:DEFAULT_PAYMENT`, or `ExchangerTrigger::ACCESSIBLE_EXTRA_DATA` shows its assignment, also inside `"#{...}"`, and an array value shows every element, and a heredoc such as `<<~SQL` every line through its closing tag. In a spec, `described_class` and `described_class::BATCH_SIZE` open the class from the enclosing `RSpec.describe`. An Active Record column such as `online_order.final_delivery_price`, `address.city`, `:product_gold_erp_id`, or `manzana_session_id` shows its type and options from `db/schema.rb` or another `db/*_schema.rb`. When several tables have that column, the popup shows the table named on the line, or the model file's table. Hovering super shows that method on the parent class, and lists each class that prepends the module. `include_context`, `include_examples`, `it_behaves_like`, and `it_should_behave_like` show the shared context or shared examples they name. A bare use such as `older_trade` or `request_params` shows that `let` or `let!`, including one from an included shared context. Grape `use :group` opens that `params :group` in named_params, not Rack middleware `use`. `helpers ::Module` opens that module, same as `include`. A bare local such as `no_notice` after `no_notice = ...` shows that assignment. Hovering that definition stays quiet, as does a name defined in several equally distant files, a hash key with a value, the assignment line itself, or a block parameter such as `|(key, value), normalized|`. When several files define the same name, the one under the closer folder opens, such as `api_v1/helpers` from `api_v1/endpoints`. Hold Command on macOS, or Control on Linux, and the pointer is a hand only when that click opens a place. Command-click, or Control-click on Linux, opens the definition. A name that exists only in the previous version still opens from that version, labeled (previous), on the old side. Hovering the class, module, or def itself shows a usage of that name when one exists, and that click opens it, including a short class name such as CatalogSource.model, and a bare call in the same module, or in a module that also defines that method. A field of that name on another class, such as Current.status_change_context, does not. The file stays in the list even when it has no added or removed lines
- Compare **merge request** (three-dot from the base, including uncommitted changes on the current branch; base defaults to the branch this work was cut from; the context menu on Base or Branch, or on a name in its list, copies that branch name), **uncommitted** (`git diff HEAD`, including a new file that is not committed yet), **staged**, or **last commit** (the HEAD commit against its first parent). That choice is kept the next time Hunk opens. A staged rename that was edited again stays one file, shown as the old name then the new name, in the uncommitted diff, in this branch's merge request, and in staged changes. Staged changes show the index copy of that rename. The status bar names the target when the merge request would conflict with it
- Switching back reloads the diff. Saves of tracked files from other programs, and a base that moves, show up while Hunk stays open. Ignored files are left alone. An unchanged diff stays put, including the scroll position. Refresh, and switching back, also reload the Base and Branch lists when a branch was added or removed
- Under the file list, each file's added and removed counts are green and red, and the total stays visible. A check on the right of a file marks it reviewed, hides it until that file changes, and selects the next file in the list. On a file opened beside the changeset, that check is labeled Close and only removes the file from the list. The file title in the diff has the same check on the left of the name. The totals bar has a button to unhide those files. The status bar says how many commits local `main` or `master` is ahead of or behind its origin
- Click a line number to comment. Double-click a comment in the review list to show that line in the diff. Comments stay in app settings, not in the repo
- Select text in either pane, or double-click a word and drag to grow that selection by words. Double-click that word again without pausing and the whole line is selected. Dragging past the top or bottom scrolls the file, and the selection continues. Ctrl+A (⌘A on macOS) selects the whole file in that pane. Shift+arrow extends the selection; Home, End, and the word and document keys follow the usual shortcuts. Copy from the pane menu or with Ctrl+C (⌘C on macOS). **Copy Diff** puts those rows on the clipboard as a unified diff with `-` and `+`, from either pane. A gap where that pane has no line is left out
- **Copy Reviews** writes markdown with `` `path:line` `` and the line text
- Diff flags match a review diff: `-w -W --no-prefix --diff-algorithm=histogram`. A line whose only change is its indent stays out of the red and green, and each side still shows its own spaces
- **About** (the application menu on macOS, **Help** on Linux) shows the app icon, the version, and the copyright. **View → Theme** follows the system, or switches to dark or light. Controls use Qlementine, so they match on macOS and Linux. Toolbar buttons use that filled button style. Open, Refresh, and Copy Reviews each show a matching icon. Tooltips use the window background and the normal text color. Diff code uses the theme monospace size; the rest of the window uses the theme text size

## Build

Needs CMake, a C++20 compiler, Qt 6.9 or newer (Widgets, Svg, Concurrent, WebEngine), and `git`. Qlementine and cmark-gfm are fetched when configuring.

macOS (Homebrew Qt):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
ctest --test-dir build --output-on-failure
```

Debian / Ubuntu:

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

## Run

```sh
./build/hunk
./build/hunk /path/to/repo
```

A path opens that repository as a merge request. With no path, Hunk opens the last repository, or the current directory.

The base box defaults to the branch this work was cut from (`origin/epic/...`), including when that tip has moved past the cut. Against main or master alone, the name is the tip (`origin/main`) or `origin/main^` / `origin/main~4` when the cut is older. It then lists upstream, `origin/main`, `main`, `origin/master`, and `master` when they exist. The branch box lists local branches with the newest change first, and the current branch selected. That list scrolls with a scrollbar on the menu background. The field accepts a typed ref, not only a picked branch. Typing in either box keeps that text and lists matching branches under the field. Type another ref and press Return.

Drop a repository folder on the window to open it.

## Review copy

**Copy Reviews** under the review list (⇧⌘C on macOS, Ctrl+Shift+C on Linux) puts this on the clipboard:

```markdown
# Review: feature vs origin/main

File references are `path:line` on the new side.

## `src/app.cpp:42`
> return value;

The nil check is missing when the user is blank.
```

A comment on the old side is marked `(old)`, and the copy then explains that marker. Comment with ⌘↩ / Ctrl+Enter on the selected line, or click the line number. One comment per line. Select several lines and click a line number beside that selection to comment the whole interval, copied as `path:first-last`. Each review line has its own delete control. Clear Reviews removes every comment. Auto cleanup, on by default, removes a review when that line's text changes or the line leaves the file. A line that only moves keeps its review, and the comment follows the new line when that text still identifies it. A span follows the same way when the whole interval still matches, even if its first line appears more than once. A span that leaves the diff but is unchanged in the file stays. The same text, or the same span, on another line does not take the review.

## Layout

- `src/DiffParse.cpp`, `DiffPath.cpp`, `WordDiff.cpp`, `DiffZip.cpp` — unified diff, paired lines, word highlights
- `src/GitRepo.cpp`, `GitCmd.cpp`, `GitGrep.cpp` — git subprocess and project search
- `src/DiffCanvas.cpp` and the other `Diff*.cpp` paint files — side-by-side view
- `src/ReviewStore.cpp` — comments in app settings
- `src/ReviewExport.cpp` — markdown for an agent
- `src/MainWindow.cpp` and the other `Main*.cpp` files — toolbar, file list, review dock
- `tests/parse_test.cpp` — parser and export checks

## License

Copyright © 2026 Peter Adrianov

[MIT License](LICENSE).
