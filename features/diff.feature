# Copyright © 2026 Peter Adrianov
# SPDX-License-Identifier: MIT

Feature: Diff view

  Scenario: Run hunk in a repository
    Given I run hunk in a git repository
    Then the window shows the last diff mode, or that repository's merge request
    And the window title shows the full path to that repository
    And the toolbar shows the path to that repository
    And toolbar labels use the normal text color
    And the Merge request menu uses the same arrow as Base and Branch
    And the dock or taskbar shows the Hunk icon
    And on macOS the dock and the app switcher show that icon sharp, in the system rounded shape

  Scenario: Opening with no path
    Given I run hunk with no path
    Then the last repository opens, or the current directory when none was opened

  Scenario: Open a repository from the File menu
    Given hunk is open
    When I choose Open and pick a repository folder
    Then that repository is on screen

  Scenario: Drop a repository on the window
    Given hunk is open
    When I drop a repository folder on the window
    Then that repository is on screen

  Scenario: Open Recent reopens a repository
    Given I have opened more than one repository
    When I open the File menu
    Then Open Recent lists those repositories, newest first
    When I choose one
    Then that repository is on screen

  Scenario: Opening another repository watches that one
    Given a repository is on screen
    When I open a different repository
    Then hunk watches the repository I opened

  Scenario: Base and branch selectors
    Given I open a repository
    Then the base selector shows the branch this work was cut from
    And that name stays the parent branch when its tip has moved past the cut
    And when the cut is only known against main or master, the name uses ^ or ~N for an older commit
    And the branch selector shows the current branch
    And the branch list puts the newest change first
    And the branch list scrolls with a scrollbar on the menu background
    And the field accepts a typed ref, not only a picked branch
    And typing in either box keeps that text in the field and lists matching branches under it
    And I can type a ref that is not listed and press Return to use it
    And Escape puts the previous ref back
    And a branch name stays readable on the toolbar, shortened only when it does not fit there
    And the context menu on either box, or on a branch in its list, copies that branch name
    And the diff is a merge request between them
    And uncommitted changes on the current branch are included
    When a new branch appears after hunk opened
    And I refresh, or switch back to hunk
    Then that branch is in the Base and Branch lists

  Scenario: Uncommitted, staged, and last commit diffs
    Given a repository is on screen
    When I choose Uncommitted
    Then the diff is staged and unstaged changes against HEAD
    And a new file that is not committed yet is listed
    And Uncommitted is still selected the next time hunk opens
    When I choose Staged
    Then the diff is staged changes only
    When I choose Last commit
    Then the diff is the HEAD commit against its first parent
    And Base and Branch are disabled
    And the panes are labeled with the parent and the HEAD commit
    And in a repository with one commit, every file of that commit is added

  Scenario: The file list shows added and removed lines
    Given a diff is on screen
    Then files are grouped by folder
    And hovering a folder shows its full path, even when the list cuts the name short
    And the diff lists those files in that same order
    And each file's added count is green and its removed count is red
    And under the file list the total added lines are green and the total removed lines are red
    And that total stays visible while the file list scrolls
    When I select a folder in the file list
    Then the diff scrolls to the first file under that folder

  Scenario: Copy a file path from the list
    Given a diff of "src/app.rb"
    When I open the context menu on that file in the file list
    Then I can copy its relative path
    And the clipboard contains "src/app.rb"
    When I open the context menu on the "src" folder in the file list
    Then I can copy its relative path
    And the clipboard contains "src"
    When I select more than one file, with Shift or with Command on macOS and Control on Linux
    And I copy their relative paths
    Then the clipboard contains each path on its own line

  Scenario: Discard changes to a file
    Given an uncommitted or merge-request diff of "src/app.rb"
    When I open the context menu on that file in the file list
    And I choose "Discard Changes"
    And I confirm Discard Changes
    Then the worktree and index match the old side of that comparison for "src/app.rb"
    And that file leaves the diff when it has no remaining changes

  Scenario: Show all files in a folder
    Given a diff with files under "src"
    When I open the context menu on the "src" folder in the file list
    Then I can choose "Show All Files in the Directory"
    And the list includes unchanged files in that folder
    When I open the context menu on that folder again
    Then I can choose "Hide Unchanged Files"
    And those unchanged files leave the list

  Scenario: Filter the file list
    Given a diff is on screen
    When I type in Filter files
    Then the list shows only files whose name matches

  Scenario: Find a file by name when the changeset has no match
    Given a diff is on screen
    When I type in Filter files
    And no file in the changeset matches that name
    Then the list shows files from the repository whose path matches
    When I choose one of those files
    Then the diff shows that file

  Scenario: Search the text of listed files
    Given a diff is on screen
    When I type in Search in files
    Then the list shows only files whose content matches
    And the diff highlights that text
    And matched lines are shown, not folded
    And Filter files still limits that list by name

  Scenario: Search the whole project when the changeset has no match
    Given a diff is on screen
    When I type in Search in files
    And no file in the changeset contains that text
    Then the list shows files from the repository whose content matches
    And Filter files still limits that list by name
    When I choose one of those files
    Then the diff shows that file at the matching line
    And the diff highlights that text
    And matched lines are shown, not folded

  Scenario: A new file uses one pane
    Given a diff of a file that was added
    Then that file is shown in one pane

  Scenario: An unchanged file uses one pane
    Given a file opened beside the changeset with no line changes
    Then that file is shown in one pane
    And its label is the branch name without a new-file marker

  Scenario: Mark a file reviewed hides it until it changes
    Given a diff is on screen
    Then each file in the changeset has a check mark on the right, labeled "Mark as Reviewed"
    And the diff file title has that check on the left of the name
    When I mark a file reviewed
    Then that file leaves the list and the diff
    And the next file in the list is selected
    And when that file was the last one, the file before it is selected
    And the totals under the list no longer include it
    When that file changes
    Then it shows in the list and the diff again
    When I open a review comment on a hidden file
    Then that file is shown again

  Scenario: Unhide reviewed files
    Given some files are marked reviewed
    Then the totals bar has a button to unhide those reviewed files, on the right
    When I unhide them
    Then the full diff is on screen again

  Scenario: Close a file that is not in the changeset
    Given a file is listed that is not part of the changeset
    Then its check mark is labeled Close
    And the check on its title is labeled Close
    When I close that file
    Then that file leaves the list and the diff
    And the next file in the list is selected
    And when that file was the last one, the file before it is selected
    And the totals bar does not offer to unhide it

  Scenario: The main branch differs from its origin
    Given local main or master is ahead of or behind its origin
    Then the status bar says how many commits ahead or behind it is

  Scenario: A merge request that conflicts with its target
    Given a merge request that cannot merge into its target
    Then the status bar names that target and the conflicting files

  Scenario: Switching back leaves an unchanged diff still
    Given the merge request is on screen
    When I switch back to hunk and the files are unchanged
    Then the diff stays as it was
    And the scroll position stays

  Scenario: A reviewed file stays marked after it changes
    Given I have reviewed a file in the list
    When that file changes
    Then that file is highlighted in the list
    And lines I already reviewed are a lighter green and red
    And lines that changed since then are a stronger green and red
    When I view that file again
    Then the highlight is gone

  Scenario: An update does not mark every reviewed file
    Given the file list remembers reviews from an older version
    When I open hunk after those marks are updated
    Then those files are not highlighted

  Scenario: A save in another program updates the diff
    Given the merge request is on screen
    When another program saves a tracked file
    Then the diff updates
    And the scroll position stays

  Scenario: A save of an ignored file leaves the diff still
    Given the merge request is on screen
    When another program saves a file git ignores
    Then the diff stays as it was

  Scenario: An incomplete watch retries then rests
    Given the merge request is on screen
    And hunk cannot watch every directory
    When a tracked file changes
    Then the diff updates within a few checks
    And hunk stops checking every second

  Scenario: A moved base updates the diff
    Given the merge request is on screen
    When the selected base moves to another commit
    Then the diff updates

  Scenario: A short changed block stays open
    Given a diff whose unchanged lines in the block are 200 or fewer
    Then those unchanged lines stay visible
    And unchanged lines outside that block are hidden

  Scenario: A hunk collapses when the rest of the file is missing
    Given a diff that only includes the lines git printed
    And an unchanged stretch beside a change is long
    Then that stretch collapses to a few lines beside the change

  Scenario: A long changed block collapses
    Given a diff whose unchanged lines in the block are more than 200
    Then those unchanged lines are hidden
    And a few lines stay visible beside the change
    When I click that bar
    Then the unchanged lines are shown

  Scenario: Lines above the hunk stay folded
    Given a changed file with many unchanged lines before the change
    Then the change's block stays visible
    And a bar counts the unchanged lines before that block
    When I show 20 lines from the side of that bar
    Then a bar remains for the lines still hidden

  Scenario: An indent-only line keeps each side's spaces
    Given a line whose only change is its indent
    Then the left pane shows the old indent
    And the right pane shows the new indent

  Scenario: A rewritten line stays one block
    Given a changed line where only spaces stay the same
    Then that line is shown as removed and added
    And individual words are not highlighted

  Scenario: Changed words are highlighted
    Given a changed line where a word differs
    Then that word is highlighted
    And the rest of the line is not

  Scenario: The file header stays put while scrolling
    Given a diff of a long file
    When I scroll inside that file
    Then its name stays at the top of the diff

  Scenario: The file header shows when the file was modified
    Given a diff is on screen
    Then each file title shows when that file was last modified on disk
    And the file list tip includes that time too

  Scenario: The file list follows the pointer
    Given a diff of several files
    When I move the pointer over a file that is not at the top of the diff
    Then that file is selected in the file list
    When I scroll and the pointer stays over that file
    Then that file stays selected in the file list

  Scenario: Copy text from a diff pane
    Given a diff is on screen
    When I double-click a word in the left or the right pane
    Then that word is selected
    When I drag while still holding
    Then the selection grows by whole words
    When I double-click that word again without pausing
    Then the whole line is selected
    When I select text in the left or the right pane
    And the selection crosses a gap where that pane has no line
    And I open the pane menu
    Then Copy is there, with the shortcut Ctrl+C
    And Copy Diff is there
    When I press Ctrl+C
    Then the clipboard contains that text
    And the gap is not an empty line
    When I choose Copy Diff
    Then the clipboard has those rows as a unified diff with - and +
    And a selection in either pane covers both sides of each row
    When I drag a selection past the top or the bottom of the diff
    Then the diff scrolls that way
    And the selection continues into the lines that come into view
    When I press Ctrl+A in that pane
    Then the whole file in that pane is selected
    And copying it puts that file's text on the clipboard
    When I hold Shift and press an arrow key in that pane
    Then the selection extends in that direction
    And an arrow key without Shift collapses it to that edge

  Scenario: A long line wraps inside the pane
    Given a changed line longer than the pane
    Then the rest of the line continues on the next lines in that pane
    And the other pane stays beside it

  Scenario: Drag the border between the panes
    Given a diff with a left and a right pane
    When I drag the border between those panes
    Then the border stays where I leave it
    And lines wrap inside each pane
    When I double-click that border
    Then the panes are equal again

  Scenario: Ruby names on an added line
    Given a diff of "lib/app.rb"
    When a line adds "def greet(name)"
    Then "def" is colored as a keyword
    And "greet" is colored as a method
    And "name" is colored as a variable

  Scenario: Ruby inside an ERB template
    Given a diff of "app/views/body.html.erb" or "app/views/body.app"
    When a line adds "<%= currency_format(volume) %>"
    Then "<%=" and "%>" are colored as keywords
    And "currency_format" is colored as a method
    And "volume" is colored as a variable
    And a "<%# … %>" tag colors its body as a comment
    And a comment that spans lines between "<%#" and "%>" stays a comment
    And Ruby that spans lines between "<%" and "%>" is colored the same way
    And "<%= currency_format(x) %>" inside an HTML attribute is colored and hoverable too
    When I hover "currency_format"
    Then a popup shows that helper, such as one under app/helpers, even when a decorator also defines it
    And Command-click, or Control-click on Linux, opens that definition

  Scenario: Ruby inside a Slim template
    Given a diff of "app/views/body.html.slim"
    When a line adds "= currency_format(volume)"
    Then "=" is colored as a keyword
    And "currency_format" is colored as a method
    And "volume" is colored as a variable
    And a "- if admin?" line colors the Ruby after "-"
    And a "/ note" line is colored as a comment
    And "p= currency_format(x)" colors that call too
    When I hover "currency_format"
    Then a popup shows where that helper is defined
    And Command-click, or Control-click on Linux, opens that definition

  Scenario: A Ruby call colors the method and its names
    Given a diff of "lib/app.rb"
    When a line adds "amount = ask_rate.zero?"
    Then "zero?" is colored as a method
    And "amount" and "ask_rate" are colored as variables

  Scenario: A regex with quotes inside stays one string
    Given a diff of "spec/xml_spec.rb"
    When a line adds "io.scan(/id="([^"]+)"/).flatten).to eq(ids)"
    Then the regex "/id="([^"]+)"/" is colored as a string
    And "flatten" is colored as a method
    And "ids" is colored as a variable
    And division such as "total / 2", "x /= 2", and tags such as "<Foo />" or "</p>" are not regexes

  Scenario: An env file colors keys and values
    Given a diff of "env.example"
    When a line adds "MANZANA_URL=http://manzana-api # local"
    Then "MANZANA_URL" is colored like a constant
    And "http://manzana-api" is colored as a string
    And "# local" is colored as a comment
    And ".env", ".env.production", "app.env", and other KEY=value files are colored the same way
    And a shell script or other non-assignment file stays uncolored
    And "env.rb" and "env.d.ts" keep their language coloring
    When I hover "PRODUCT_IMAGE_RETENTION_HOURS" on "PRODUCT_IMAGE_RETENTION_HOURS=48"
    Then a popup shows the ENV.fetch or ENV[] line that reads that key
    And Command-click, or Control-click on Linux, opens that line

  Scenario: Hover a Ruby method
    Given a diff of a Ruby file
    When I hover a call to a method
    Then a popup shows the file and line where that method is defined
    And a definition in this file is labeled "Same file" and the line
    And the popup shows the comment above it, its signature, and its whole body, using the free screen space and scrolling only when it still does not fit
    And that code is colored like the diff, and long lines wrap
    And shared leading spaces are removed
    And when I move the pointer off that name, the popup stays for a moment so I can reach it and scroll
    When I hover that method's definition
    Then a popup shows a call to that method
    And that call is in the application when one exists, not a spec
    And the popup does not show that method's own body, even when the diff line and the worktree line disagree
    And a call such as "Badges::AddPriceFromPricePriority.call(" shows every argument through the closing parenthesis
    When I hover a call such as ".zero_out" before its method is written
    And "def self.zero_out" is added and the diff reloads
    Then hovering or Command-clicking ".zero_out" opens that method
    When I hover a call that exists only in the previous version, such as "put_main_image_to_zip" on the old side
    Then a popup shows that method, labeled "(previous)"
    And Command-click, or Control-click on Linux, opens that definition on the old side

  Scenario: Jump to a Ruby definition
    Given a diff of a Ruby file
    When I hold Command on macOS, or Control on Linux, over a name that opens
    Then the pointer is a hand
    When I hold it over a name that does not open
    Then the pointer stays a text cursor
    When I Command-click a call to a method on macOS, or Control-click it on Linux
    Then the diff shows the file where that method is defined, at that line
    And that file stays listed even when it has no added or removed lines
    When I Command-click ":check_api_token" in "before_action :check_api_token"
    Then the diff shows "def check_api_token", not that before_action line
    And the same holds for other callbacks such as after_save, around_action, skip_before_action, validate, and helper_method
    When I Command-click the name in "include_context 'when the instance processes bot orders'"
    Then the diff shows that shared context
    And hovering that name, or include_context itself, shows the shared context, its comment, and its body
    And the same holds for include_examples, it_behaves_like, and it_should_behave_like
    And a call split over lines, such as it_behaves_like with the name on the next line, opens it too
    And a later argument, such as the path, does not
    And those open shared_examples and shared_examples_for the same way
    When I hover a use such as "older_trade" or "request_params"
    Then a popup shows that let or let!, its comment, and its body
    And Command-click opens that let
    And a let from an included shared context opens the same way
    And hovering the let line itself stays quiet
    When I Command-click ":bot_task" in "use :pagination_filters, :bot_task"
    Then the diff shows "params :bot_task" from named_params
    And hovering that name, or use itself, shows that params group, its comment, and its body
    And ":pagination_filters" on the same line opens its own params group
    And Rack middleware such as "use BotServiceMiddleware" does not
    When I Command-click "BotOrderAccess" in "helpers ::APIv1::BotOrderAccess"
    Then the diff shows that module
    And hovering that name, or helpers itself, shows the module, its comment, and its body
    And "helpers do" does not open a module
    When I Command-click a method name on its def on macOS, or Control-click it on Linux
    Then the diff shows a call to that method
    And that call is in the application when one exists, not a spec
    And a short class name such as CatalogSource.model counts
    And a bare call in the same module counts
    And a bare call in a module that also defines that method counts, such as Caching::Base calling cache_init_params
    And an unrelated class that defines and calls the same name, such as a controller cache_key, does not
    And a sole method on a concern counts, such as Exchangable#order_volume opening ask.order_volume
    And a callback such as "validate :possibility_creating_admin_user_with_roles" counts
    And the same holds for before_action, after_save, helper_method, and private :name
    And a method written as "memoize def cart_items" opens from "cart_items.filter_map"
    And "private def", "public def", and "protected def" open the same way
    And a line such as "use def things" does not
    And a field of that name on another class, such as Current.status_change_context, does not
    And a string such as 'http.response.status_code' or a longer name such as http_response does not
    And result.failure in another module that only shares a short class name such as Client does not
    And for initialize that call is .new on the class

  Scenario: Hover a call on a class
    Given a diff of a Ruby file that defines its own call method
    When I hover a call such as "Products::AdditionalFieldsFromPostgres.call"
    Then a popup shows that class's call method
    And it does not show the call method in the file I am reading
    When I hover a call on a local such as "io.write"
    Then no definition popup appears
    When this method assigned "parent = order_trigger.tpsl_exchanger" and I hover "parent.store_leg_quantity!"
    And tpsl_exchanger belongs to Exchanger, or that method returns Exchanger
    Then a popup shows store_leg_quantity! on Exchanger
    When this method assigned "scope = current_user.exchanger_triggers.active" and I hover "scope.public_find"
    And Member has_many exchanger_triggers and active is a scope
    Then a popup shows public_find on ExchangerTrigger
    And that still works through a query such as where or distinct, and through has_many :children as Child
    When this file defines settings as MarketSettings.for, that returns Local or Broken, and those inherit Base
    And I hover "settings.precision_for"
    Then a popup shows precision_for on MarketSettings::Base
    When I hover a call such as "MarketSettings.precision"
    Then a popup shows precision on MarketSettings
    And it does not show a schema column of the same name
    When I hover a call such as "Carts::Items.price" and that method is "def self.price(...) = new(...).price"
    Then the popup shows that shortcut and the body of "def price"
    When an endless method only calls another endless method, the popup follows it to the method that has a body
    And an endless method that is the whole implementation, such as "def bag = items.bag unless packed", stays that one line

  Scenario: Hover a class DSL declaration
    Given a diff of a Ruby file
    When I hover a call such as "Post.comments", "http.active_requests", or "Telemetry::Metrics::VirtualProducts.missing_items"
    Then a popup shows that declaration, such as has_many, up_down, or counter
    When I hover add or measure on a chain such as "Telemetry::Metrics::VirtualProducts.errors.add", "Telemetry::Metrics::VirtualProducts.operation_duration.measure", or "metrics.generate_duration.measure" where this file has "def metrics = Telemetry::Metrics::ProductFeeds"
    Then a popup shows that method on the class the declaration builds
    And that still opens when the mix is split, such as "Histogram.prepend (" with "Measure" on the next line
    When I hover a declaration such as "counter(:download, 'document')"
    Then the popup shows that declaration line, not the following lines of the class

  Scenario: Hover an ambiguous Ruby name
    Given a diff of a Ruby file
    When I hover a name that is defined in more than one file
    And no definition sits under a closer folder
    Then no definition popup appears
    When one definition sits under a closer folder, such as api_v1/helpers beside api_v1/endpoints
    Then that definition opens
    When I hover a call on an instance variable such as "@api.set_raven_context"
    And the closer folder still decides, such as api_v1/helpers beside api_v2/helpers
    Then that definition opens
    And a call such as "@exchanger.store_leg_quantity!" opens that method on Exchanger

  Scenario: Hover a Ruby class
    Given a diff of a Ruby file
    When I hover a class or module name, including one nested in a module such as "Telemetry::KarafkaMonitor"
    Then a popup shows the file and line where it is defined
    And the popup shows the comment above it, the class or module line, and the whole body, using the free screen space and scrolling only when it still does not fit
    And a nested class also shows the module around it
    And a bare name such as Fallback opens TimeSlots::Fallback when written as "class TimeSlots::Fallback"
    When I hover User and another file also reopens class User
    Then the popup shows app/models/user.rb
    When I Command-click that name on macOS, or Control-click it on Linux
    Then the diff shows that file at that line, even when it has no added or removed lines
    When I Command-click the class name on its class or module line on macOS, or Control-click it on Linux
    Then the diff shows a file that uses that class, at that line

  Scenario: Hover a Ruby constant
    Given a diff of a Ruby file
    When I hover a constant such as "DEFAULT_PAYMENT", ":DEFAULT_PAYMENT", or "ExchangerTrigger::ACCESSIBLE_EXTRA_DATA"
    Then a popup shows its assignment, such as "DEFAULT_PAYMENT = 'card'"
    And an array value shows every element, through the closing bracket
    And a heredoc value such as "<<~SQL.squish.freeze" shows every line, through the closing "SQL"
    And a line that opens several heredocs, such as "[<<~SQL, <<~OTHER]", shows through the last closing tag
    When I Command-click that constant on macOS, or Control-click it on Linux
    Then the diff shows that file at that line
    When I hover that constant on its assignment
    Then a popup shows a real use such as "SIZES.include?", not "private_constant :SIZES"
    And the popup shows only that use line, not other "::" lines from that file
    When the constant sits inside string interpolation, such as "COALESCE(quantum, #{DEFAULT_MIN_AVAILABLE_STOCK})"
    Then it is colored as code, and hover and Command-click work the same way
    When I hover "described_class::BATCH_SIZE" in a spec under "RSpec.describe Products::FindOrderedByGoldErpIds"
    Then a popup shows that constant on the described class
    And Command-click opens that assignment
    And hovering or Command-clicking "described_class" opens that class
    And a call such as "described_class.model" opens that class method

  Scenario: Hover an Active Record column
    Given a diff of a Ruby file
    When I hover a call such as "online_order.final_delivery_price" or "address.city"
    And I hover a column such as ":product_gold_erp_id" or "manzana_session_id"
    Then a popup shows that column from schema.rb, or from another schema file
    And the popup shows the column type and options such as precision
    And when several tables have that column, the popup shows the table named on the line, or the model file's table

  Scenario: Hover super
    Given a diff of a Ruby file
    When I hover super inside a method
    Then a popup shows that method on the parent class
    And when several classes prepend the module, the popup lists each of those methods

  Scenario: Hover a Ruby local
    Given a diff of a Ruby file
    When I hover a use of a local such as "no_notice" after "no_notice = bot_event? || ..."
    Then a popup shows that assignment, and the comment above it
    And when that assignment is "name = if ...", the popup shows the whole if through end
    And Command-click opens that line
    When I hover the assignment itself, a hash key with a value, or a block parameter such as "|(key, value), normalized|"
    Then no definition popup appears
    When I Command-click that assignment
    Then the diff shows a later use of that local in the same method
    When I hover a shorthand keyword such as "online_order:" in a file with "memoize def online_order"
    Then a popup shows that method in the same file
    And Command-click opens that method
    And hovering that name after the block opens the method

  Scenario: Markdown on an added line
    Given a diff of "README.md"
    When a line adds "# Hello"
    Then "#" is colored as a keyword
    When a line adds "see `code`"
    Then "`code`" is colored as a string
    When a line adds "[Hunk](https://example.com)"
    Then "Hunk" is colored as a method
    And "https://example.com" is colored as a string
    When a line adds "see **bold**, *italics*, and ~~gone~~"
    Then "bold" is bold
    And "italics" is italic
    And "gone" is struck through
    And the "**", "*", and "~~" marks are colored as keywords

  Scenario: Open a file a markdown link names
    Given a diff of "docs/README.md"
    When I hold Command on macOS, or Control on Linux, over "[METRICS.md](OPENTELEMETRY/METRICS.md)"
    Then the pointer is a hand
    When I Command-click that link on macOS, or Control-click it on Linux
    Then the diff shows "docs/OPENTELEMETRY/METRICS.md" from its first line
    And that file stays listed even when it has no added or removed lines
    And a link that starts with "/" is read from the repository root
    And a web link, an "#anchor" link, or a link to a missing file keeps the text cursor

  Scenario: Open a file a path in the code names
    Given a diff of "app/services/dixy_bitrix_api/base.rb"
    And a line reads "# global ssl_context in config/initializers/http.rb"
    When I hold Command on macOS, or Control on Linux, over "config/initializers/http.rb"
    Then the pointer is a hand
    When I Command-click that path on macOS, or Control-click it on Linux
    Then the diff shows "config/initializers/http.rb" from its first line
    And a path is read beside the file that names it first, then from the repository root
    And a path that starts with "./" or "../" is read only beside that file
    And a path to a missing file, or the blank space after a path, keeps the text cursor

  Scenario: Open a file require_relative names
    Given a diff of "app/api/api_v1/validations.rb"
    And a line reads "require_relative 'bot_task_id'"
    When I hold Command on macOS, or Control on Linux, over "bot_task_id"
    Then the pointer is a hand
    When I Command-click that name on macOS, or Control-click it on Linux
    Then the diff shows "app/api/api_v1/bot_task_id.rb" from its first line
    And require_relative with double quotes or parentheses opens the same way
    And a path with ".rb", or with "./" or "../", is read beside that file
    And a missing file keeps the text cursor

  Scenario: Open a file require names
    Given a diff of "spec/api/my_trades_spec.rb"
    And a line reads "require 'rails_helper'"
    When I hold Command on macOS, or Control on Linux, over "rails_helper"
    Then the pointer is a hand
    When I Command-click that name on macOS, or Control-click it on Linux
    Then the diff shows "spec/rails_helper.rb" from its first line
    And require with double quotes or parentheses opens the same way
    And a name is read from the repository root, then under spec, test, lib, and app
    And a path with ".rb", or with "./" or "../", follows the same rules as require_relative
    And a word such as my_require does not open a file
    And a missing file, such as a gem, keeps the text cursor

  Scenario: A markdown file can be read rendered
    Given a diff of "README.md"
    Then Source and Rendered sit on that file's title, beside its added and removed counts
    And that title is the only heading for the file
    When I choose Rendered
    Then that file is shown as a GitHub document
    And headings, tables, and code blocks are styled
    And a "mermaid" code block is drawn as its diagram
    And both sides are shown when the file changed on each side
    And a paragraph, heading, list item, or table row with a removed line is tinted red on the old side
    And one with an added line is tinted green on the new side
    And inside a code block only the changed lines are tinted, blank ones included
    And neighbouring changed blocks share one full-width band with a colored left edge
    When I choose Source
    Then the diff of that file is on screen again

  Scenario: A rendered file that leaves the diff returns to the source
    Given I am reading "README.md" rendered
    When that file is no longer in the diff
    Then the diff is on screen again

  Scenario: About Hunk
    Given hunk is open
    When I choose About from the application menu on macOS, or from Help on Linux
    Then a dialog shows the Hunk icon, the version, and the copyright

  Scenario: Theme follows the system
    Given hunk is open
    Then the colors follow the system theme
    And the View menu can switch to dark or light
    And buttons, fields, and menus have rounded corners
    And the toolbar buttons have a filled background
    And Open, Refresh, and Copy Reviews each show a matching icon
    And tooltips use the window background and the normal text color

  Scenario: Text sizes follow the theme
    Given a diff is on screen
    Then the code uses the theme monospace size
    And file names, labels, and the rest of the window use the theme text size

  Scenario: A rename keeps each side's language
    Given "app.rb" is renamed to "app.cpp"
    Then the old side colors Ruby
    And the new side colors C++

  Scenario: A renamed file stays one file
    Given a file was renamed and then changed
    When I view uncommitted changes or this branch's merge request
    Then the file list shows the old name and the new name
    And the diff is that one rename
    When I choose Staged
    Then the file list shows the old name and the new name
    And the diff is the staged copy of that rename
