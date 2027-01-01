# Copyright © 2026 Peter Adrianov
# SPDX-License-Identifier: MIT

Feature: Diff view

  Scenario: Run hunk in a repository
    Given I run hunk in a git repository
    Then the window shows the last diff mode, or that repository's merge request
    And on main or master, opening selects "Uncommitted" when the worktree is dirty, "Today's Changes" when a commit was made today, and otherwise "Last Commit"
    And the window title shows the full path to that repository
    And the toolbar shows the repository path beside "Refresh"
    And toolbar labels use the normal text color
    And the "Merge Request" menu uses the same arrow as Base and Branch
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
    When I narrow the window with a long branch name selected
    Then Base and Branch shrink to keep the repository path and "Refresh" in view
    And the branch list can open wider than the field, even when I type to filter it
    When a new branch appears after hunk opened
    And I refresh, or switch back to hunk
    Then that branch is in the Base and Branch lists

  Scenario: Uncommitted, staged, and last commit diffs
    Given a repository is on screen
    When I choose "Uncommitted"
    Then the diff is staged and unstaged changes against HEAD
    And a new file that is not committed yet is listed
    And "Uncommitted" is still selected the next time hunk opens on a branch other than main or master
    When I choose "Staged"
    Then the diff is staged changes only
    When I choose "Last Commit"
    Then the diff is the HEAD commit against its first parent
    And Base and Branch are disabled
    And clicking either field does not leave its text selected
    And the left pane shows the parent commit and the right pane shows the HEAD commit
    And in a repository with one commit, every file of that commit is added
    When I choose "Today's Changes"
    Then the diff is today's commits and uncommitted changes against the last commit on this branch from before today
    And a new file that is not committed yet is listed
    And Base shows that commit as the tip minus today's commits, such as "origin/main~4" when four commits landed on origin/main today
    And Branch shows that tip
    And the panes use those same names
    And Base and Branch stay disabled
    And when every commit is from today, every file of those commits is added
    And when nothing was committed today, the uncommitted changes on this branch are still shown
    And Base and Branch still show branch names, not commit numbers
    And a branch stacked on another branch, with no commits of its own yet, shows that other branch as Base

  Scenario: Full Project lists every file
    Given a repository is on screen
    When I choose "Full Project"
    Then the list includes every tracked and untracked file
    And the window stays usable while those files open
    And a file's lines are laid out when that file is shown
    And showing a long file keeps the window usable
    And a picture is read when that file is shown
    And an unchanged file is shown in one pane
    And a file with uncommitted changes is shown against HEAD
    And Base and Branch are disabled
    And Discard Changes is not offered for an unchanged file
    And reverting a file so it matches HEAD leaves that file in the list
    And "Full Project" is still selected the next time hunk opens on a branch other than main or master
    When I open the context menu on a folder in the file list
    Then "Show All Files in the Directory" is not offered
    When I type in Search in files
    Then the list shows files from the repository whose content matches
    And the diff shows only those files
    And Filter files still limits that list by name
    When I type in Filter files
    Then the list and the diff show only files whose name and content match
    And the window stays usable while I type

  Scenario: A folder without git lists its files
    Given a folder that has no git repository is dropped on Hunk
    Then the list includes every readable file under that folder
    And hidden entries and very large files stay out of the list
    And a file's lines are laid out when that file is shown
    And an unchanged file is shown in one pane
    And a picture is read when that file is shown
    And Base and Branch are empty and disabled

  Scenario: A wiki link opens its note
    Given a diff of a Markdown note in a folder
    When I hover a [[Note Name]] link
    Then the pointer is a pointing hand
    And the target resolves beside that note, at the folder root, or anywhere under the folder root
    And a link with an alias or a heading part, like [[Note|alias]] or [[Note#Part]], opens the note
    And a picture target, like [[Pasted image 20260413094647.png]], opens that picture
    When I click that link
    Then that note opens in Hunk
    When I command-click a link to a web page in a Markdown file
    Then that page opens in the browser
    When a note embeds a picture with ![[Island.png]]
    Then the rendered page draws that picture inline

  Scenario: Right-click a file in the file panel
    When I right-click a file in the file panel
    Then the menu offers to reveal the file in the Finder with a copy of each path

  Scenario: Main or master opens on today's work
    Given I open a repository checked out on main or master
    When the worktree has uncommitted changes
    Then "Uncommitted" is selected
    When the worktree is clean and a commit was made today
    Then "Today's Changes" is selected
    When the worktree is clean and no commit is from today
    Then "Last Commit" is selected
    When I choose another mode
    Then that mode stays until I open the repository again

  Scenario: The file list shows added and removed lines
    Given a diff is on screen
    Then files are grouped by folder
    And hovering a folder shows its full path, even when the list cuts the name short
    And folders and files sort by name, with 64x64 before 256x256
    And the diff lists those files in that same order
    And each file's added count is green and its removed count is red
    And the counts line up on the right beside the review check
    And long names are shortened in the middle so I can see the file extension
    And the selected row has a blue edge
    And under the file list the total added lines are green and the total removed lines are red
    And that total stays visible while the file list scrolls
    When I select a folder in the file list
    Then the diff scrolls to the first file under that folder
    When I move through the file list with the up and down arrow keys
    Then the diff shows the file on the current row

  Scenario: Copy a file path from the list
    Given a diff of "src/app.rb"
    When I open the context menu on that file in the file list
    Then I can copy its relative path
    And the clipboard contains "src/app.rb"
    And I can copy its full path
    And the clipboard contains the full path to "src/app.rb"
    When I open the context menu on the "src" folder in the file list
    Then I can copy its relative path
    And the clipboard contains "src"
    And I can copy its full path
    And the clipboard contains the full path to "src"
    When I select more than one file, with Shift or with Command on macOS and Control on Linux
    And I copy their relative paths
    Then the clipboard contains each path on its own line
    And I copy their full paths
    Then the clipboard contains each full path on its own line
    When I open the context menu on that file in the file list
    And I choose "Copy Diff"
    Then the clipboard contains that file as a unified diff
    When I select more than one file, with Shift or with Command on macOS and Control on Linux
    And I open the context menu on one of those files
    And I choose "Copy Diff"
    Then the clipboard contains each selected file as a unified diff

  Scenario: Show git blame on a file
    Given a diff of "src/app.rb"
    When I open the context menu on that file in the file list
    And I choose "Show Git Blame"
    Then both gutters show each line's date and author
    And the next time hunk opens, that file still shows git blame if that was last used
    When I open the context menu on that file in the file list
    And I choose "Hide Git Blame"
    And I open the pane menu on that file
    And I choose "Show Git Blame"
    Then both gutters show each line's date and author
    And a line from today says "Today"
    And a line from yesterday says "Yesterday"
    And dates and author names line up in separate columns in both gutters
    And a single space separates the widest date from the author name
    When I drag the right edge of a blame gutter
    Then both gutters share the width I leave
    And a long author name can show in full
    And the next time hunk opens, that width stays
    When I double-click that edge
    Then both gutters return to the default width
    And the same commit has the same colored background and stripe in both gutters
    And the color fills the blame column even when the code wraps
    And neighboring commits have different colors even in a file with many commits
    And only uncommitted lines use amber
    And the newest commit's lines end with "*" even when the author name is shortened
    And other files keep the normal margin
    When I hover a blame line
    Then the popup header matches the file header
    And the author's name and email line up on the left
    And long names and email addresses wrap without clipping when I move between commits
    And the commit time and short hash line up on the right
    And the full commit message appears below the header
    And that commit message is formatted as Markdown
    And a named link in that message also shows the address it opens
    And headings, lists, and paragraphs use the window's text size
    And the subject and headings stand out in semibold
    And inline code uses a fixed-width font
    And a long message opens at the top and scrolls inside the popup
    And wrapped lines stay clear of the scrollbar when I hover another long message
    And the message is inset from the left and right of that area
    And in the dark theme the heading is lighter than the message and not white
    And in the light theme the heading background is darker than the window
    And a shorter message shrinks the popup to that text
    And the popup stays open while the pointer is on it
    When I open the context menu on that popup
    Then I can choose "Copy Revision"
    And I can choose "Copy Revision and Description"
    When I choose "Copy Revision"
    Then the clipboard contains that commit hash
    When I open the context menu on that popup again
    And I choose "Copy Revision and Description"
    Then the clipboard contains that hash and the commit message
    When a later commit only changes spaces on a line
    Then that line's blame still shows the earlier commit
    When a later commit only moves lines within the file or from another file
    Then those lines' blame still shows the earlier commit
    When I open the pane menu on that file
    Then "Hide Git Blame" is there
    When I choose "Hide Git Blame"
    Then that blame gutter is gone
    When I choose "Show Git Blame" on that file again
    And that file leaves the diff
    Then that blame gutter is gone
    And both margins are normal again
    When I choose "Show Git Blame" on a new file
    Then that gutter still shows each line's date and author
    When blame cannot be loaded for a file I showed
    Then that blame gutter is gone
    When I choose "Show Git Blame" on a binary file or a picture
    Then that file shows the date and author of the commit that last changed it
    When I hover that blame
    Then the full commit message appears

  Scenario: Discard changes to a file
    Given an uncommitted, merge-request, or today's changes diff of "src/app.rb"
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
    And the window stays usable while I type
    And adding a letter keeps only files that still match

  Scenario: Open a definition while Filter files is set
    Given a diff of a Ruby file
    And Filter files hides the file where a method is defined
    When I Command-click a call to that method on macOS, or Control-click it on Linux
    Then the diff shows that file at that line
    And the list shows that file
    And Filter files still limits the other files by name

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
    And a new binary file is shown in one pane
    And that pane shows the file type and size
    And a deleted binary file whose name contains spaces keeps that full name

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
    And no other files in the list are selected
    And when that file was the last one, the file before it is selected
    And the totals under the list no longer include it
    When that file changes
    Then it shows in the list and the diff again
    When I open a review comment on a hidden file
    Then that file is shown again

  Scenario: Mark files reviewed from the list menu
    Given a diff is on screen
    When I open the context menu on a file in the file list
    And I choose "Mark as Reviewed"
    Then that file leaves the list and the diff
    And the next file in the list is selected
    When I select more than one file, with Shift or with Command on macOS and Control on Linux
    And I open the context menu on one of those files
    And I choose "Mark as Reviewed"
    Then those files leave the list and the diff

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

  Scenario: Hover a translation key
    Given a diff with an `I18n.t` call on screen
    When I hover the key string of that call
    Then a tooltip shows the message the repository's locale files give that key
    And the default locale from config/application.rb is the one that answers
    And when the key is defined in more than one locale file, the last one that defines it wins
    And a key no locale file defines stays quiet

  Scenario: Open a translation key's locale line
    Given a diff with an `I18n.t` call on screen
    When I Command-click the key string of that call
    Then the locale file that defines that key opens at the line that defines it
    And a key no locale file defines does not open anything

  Scenario: A reload keeps the file being read and the list in place
    Given the merge request is on screen and a file is selected in the list
    When a save in another program adds a file that sorts before the selected one
    Then that file joins the list in its order
    And the selected file stays at the same place on screen, the list scrolling past the new file
    And the current file and its selection stay on the selected one
    And the diff stays on the file being read
    When a file that sorts after the selected one is added
    Then the list does not move

  Scenario: A reload that lands mid-scroll waits for the reader to stop
    Given a save in another program changes the diff while I am scrolling the pane
    Then the pane keeps the diff it had, and no reload interrupts the scrolling
    And scrolling by dragging the scrollbar or stepping its arrows holds the reload the same way
    And arrowing the file list holds the reload the same way
    And once the input has paused, the new diff lands with the file being read still in place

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
    And the window stays usable while the diff updates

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

  Scenario: Renaming the current branch updates the selector
    Given the merge request is on screen
    When I rename the current branch
    Then the branch selector shows the new name

  Scenario: A short changed block stays open
    Given a diff whose unchanged lines in the block are 200 or fewer
    Then those unchanged lines stay visible
    And unchanged lines outside that block are hidden

  Scenario: The block around a change stays open
    Given a change inside a function or another block
    And a comment sits above that block
    Then the whole block is shown
    And the comment is shown
    And unchanged lines outside that block are hidden
    When the change is inside a call in that function
    Then the function is still shown from its def through its end

  Scenario: A changed Markdown section stays open
    Given a change inside a Markdown heading section
    Then that whole section is shown, from its heading through the line before the next section
    And a long changed Markdown section stays open the same way
    And an unchanged Markdown section folds

  Scenario: A hunk collapses when the rest of the file is missing
    Given a diff that only includes the lines git printed
    And an unchanged stretch beside a change is long
    Then that stretch collapses to a few lines beside the change

  Scenario: A long changed block collapses
    Given a diff whose unchanged lines in the block are more than 200
    And the change is not inside a function or another block
    Then those unchanged lines are hidden
    And a few lines stay visible beside the change
    When the file is a long list of short blocks
    And one of those blocks has a change
    Then that block stays open
    And the unchanged blocks fold
    When I click that bar
    Then the unchanged lines are shown

  Scenario: Lines above the hunk stay folded
    Given a changed file with many unchanged lines before the change
    Then the change's block stays visible
    And a blue-tinted bar counts the unchanged lines before that block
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
    And the file name stands out from the folder path
    And the next file's header pushes that name up as it reaches the top

  Scenario: The file header shows git created and modified history
    Given a diff is on screen
    Then each file title shows who created it and when
    And each file title shows who last modified it and when
    And the last editor is under the creator
    And the creator and last editor names line up on the left
    And when the same person created and last modified the file, that name appears only on the first line
    And when the created and modified times are the same, that history is one line
    And the created and modified dates line up
    And the created and modified clocks line up on the right
    And a created or modified date from today says "Today"
    And a date from yesterday says "Yesterday"
    And that history stays on the right of the file title
    And the author names stay whole while the header has room for them and the file name
    And a name that fits that space is shown in full
    And a long author name is shortened when the file name needs that room
    And hovering that history shows "Created by" and "Modified by", each with that person's email
    And those times, names, and emails come from the first and last git revision of that file
    And a renamed file keeps the created time, author, and email of the original path
    And a file with uncommitted edits shows that edit as the last modification, by the current git user
    And a file that is not in git yet shows the time on disk
    And a deleted file shows the history of the revision that still has it
    And the file list tip includes the same created and modified lines

  Scenario: The file list follows the pointer
    Given a diff of several files
    When I move the pointer over a file that is not at the top of the diff
    Then that file is selected in the file list
    When I scroll and the pointer stays over that file
    Then that file stays selected in the file list
    When I select more than one file, with Shift or with Command on macOS and Control on Linux
    And I move the pointer over the diff or scroll the diff
    Then those files stay selected in the file list

  Scenario: Copy text from a diff pane
    Given a diff is on screen
    When I double-click a word in the left or the right pane
    Then that word is selected
    And selected code and comments stay readable in both dark and light themes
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

  Scenario: Search files for the selected text
    Given a diff is on screen
    When I select text on one line in the left or the right pane
    And I open the pane menu
    Then "Find Selected Text in Files" is there
    When I choose "Find Selected Text in Files"
    Then Search in files shows that text
    And the diff highlights that text
    When I select text that spans lines
    And I choose "Find Selected Text in Files"
    Then Search in files shows the first line of text in that selection
    When I open the pane menu with nothing selected
    Then "Find Selected Text in Files" is disabled

  Scenario: Revert selected text to the left side
    Given an uncommitted diff of "src/app.rb"
    When I select changed text in either pane
    And I open the pane menu on that change
    Then "Revert Selection" is there
    When I choose "Revert Selection"
    Then the diff stays on screen
    And that selected text on the right matches the left side
    And the rest of the file stays as it was
    And an opened fold stays open
    When I open the pane menu on a changed line with nothing selected
    And I choose "Revert Selection"
    Then that changed block on the right matches the left side
    When I open the pane menu on an unchanged line
    Then "Revert Selection" is disabled

  Scenario: Revert the last change in a file
    Given an uncommitted diff with two files
    And a fold is open in the second file
    When I revert the last change in the first file
    Then the first file leaves the list
    And the diff stays on screen
    And the opened fold stays open

  Scenario: Show one file as written
    Given a diff of two files, each with a change that has more lines on one side
    Then blank rows line each change up across the two panes
    When I open the pane menu on the left or the right pane of the first file
    And I choose "Show File as Written"
    Then each pane of that file shows its lines in order, without those blank rows
    And a removed line stays red and an added line stays green
    And the other file still lines its change up with blank rows
    And a long unchanged stretch still folds
    When I open the pane menu on that file
    And I choose "Align Changes"
    Then corresponding lines of that file sit on the same row again
    And the next time hunk opens, that file is still shown as written if that was last used

  Scenario: Line numbers fit the file
    Given a file with fewer than 100 lines
    Then the line numbers sit in a two-digit column
    And the code starts just after that column
    Given a file with 100 or more lines
    Then that file's line numbers use a wider column
    Given a file with 1000 or more lines
    Then every digit of those line numbers is visible in the gutter
    Given "Full Project" shows a file with 1000 or more lines
    Then that file's line numbers still fit the gutter after the file is read

  Scenario: A long line wraps inside the pane
    Given a changed line longer than the pane
    Then the rest of the line continues on the next lines in that pane
    And the other pane stays beside it
    When a line is thousands of characters long
    Then the pane shows the start of that line and an ellipsis
    And the window stays usable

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

  Scenario: Open a form action
    Given a diff of "app/views/users/new.html.erb"
    And a line reads "form_for" with "action: 'create'"
    When I hover "create"
    Then a popup shows that action, such as a controller "def create" or a "collection_action"
    And Command-click, or Control-click on Linux, opens that action
    And the same holds for "action: :create"
    And a "link_to" or "redirect_to" with that action name opens it too
    And an Arbre form with that action name opens it too
    And a permission hash such as "action: 'read'" stays quiet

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
    When a line adds "amount = rate.zero?"
    Then "zero?" is colored as a method
    And "amount" and "rate" are colored as variables

  Scenario: A TOML file colors keys, tables, and values
    Given a diff of "Cargo.toml"
    When a line adds "edition = "2022""
    Then "edition" is colored as a keyword
    And ""2022"" is colored as a string
    And "true" in "lockfile = true" is colored as a keyword
    And a "# note" line is colored as a comment
    When a line adds "[dependencies]"
    Then "[dependencies]" is colored as a type
    And "Cargo.lock" colors the same way

  Scenario: A Gemfile.lock colors sections, gems, and versions
    Given a diff of "Gemfile.lock"
    When a line adds "GEM"
    Then "GEM" is colored as a type
    When a line adds "  remote: https://rubygems.org/"
    Then "remote" is colored as a keyword
    And "https://rubygems.org/" is colored as a string
    When a line adds "    rails (7.1.0)"
    Then "rails" is colored as a variable
    And "(7.1.0)" is colored as a string
    When a line adds "  "rails", version: ">= 7.1""
    Then ""rails"" is colored as a string
    And "version" is colored as a keyword

  Scenario: A Sass file colors properties, values, and comments
    Given a diff of "app.sass"
    When a line adds "  width: 100% !important"
    Then "width" is colored as a variable
    And "100" is colored as a number
    And "important" is colored as a keyword
    And a "// note" line is colored as a comment
    And a ".scss" or ".css" file is colored the same way

  Scenario: A gitignore file colors comments, patterns, and negated rules
    Given a diff of ".gitignore"
    When a line adds "# note"
    Then "# note" is colored as a comment
    When a line adds "/tmp/*"
    Then "/tmp/*" is colored as a string
    When a line adds "!/tmp/.keep"
    Then "!" is colored as a keyword
    And "/tmp/.keep" is colored as a string
    And a ".dockerignore" file is colored the same way

  Scenario: CODEOWNERS colors comments, paths, and owners
    Given a diff of "CODEOWNERS"
    When a line adds "# note"
    Then "# note" is colored as a comment
    When a line adds "/app @user @org/team"
    Then "/app" is colored as a string
    And "@user" and "@org/team" are colored as variables
    And "docs@example.com" is colored as a variable
    And an inline "# note" is colored as a comment

  Scenario: A query file colors comments, captures, and predicates
    Given a diff of "queries/highlights.scm"
    When a line adds "; Function calls"
    Then "; Function calls" is colored as a comment
    When a line adds "(identifier) @function.method"
    Then "identifier" is colored as a variable
    And "@function.method" is colored as a type
    When a line adds "(#is-not? local)"
    Then "#is-not?" is colored as a keyword
    When a line adds "\"alias\""
    Then "\"alias\"" is colored as a string

  Scenario: An Alloy file colors comments, names, and strings
    Given a diff of "config.alloy"
    When a line adds "// note"
    Then "// note" is colored as a comment
    When a line adds "endpoint = \"0.0.0.0:4318\""
    Then "endpoint" is colored as a variable
    And "\"0.0.0.0:4318\"" is colored as a string
    And "true" in "enabled = true" is colored as a keyword

  Scenario: A JSON key colors as a keyword
    Given a diff of "server.json"
    When a line adds ""port": 8080"
    Then ""port"" is colored as a keyword
    And "8080" is colored as a number

  Scenario: A man page colors its requests
    Given a diff of "man/ls.1"
    When a line adds ".SH NAME"
    Then ".SH" is colored as a keyword
    And "NAME" is colored plainly
    And a ".\" note" line is colored as a comment

  Scenario: A property list colors its tags
    Given a diff of "Info.plist"
    When a line adds "<key>CFBundleName</key>"
    Then "<key>" is colored as a keyword
    And a ".plist.in" template is colored the same way
    And a ".xcscheme" scheme and a ".xcworkspacedata" workspace are colored the same way
    And an ".entitlements" file is colored the same way

  Scenario: A Package.resolved file colors as JSON
    Given a diff of "project.xcworkspace/xcshareddata/swiftpm/Package.resolved"
    When a line adds ""identity" : "cocoaimagehashing""
    Then ""identity"" is colored as a keyword
    And ""cocoaimagehashing"" is colored as a string

  Scenario: An XIB colors as XML
    Given a diff of "macosx/Base.lproj/MainMenu.xib"
    When a line adds "<button title="Hello"/>"
    Then "<button" is colored as a keyword

  Scenario: A tag colors its attributes and entities
    Given a diff of "index.html"
    When a line adds "<div class=\"card\" data-x=\"1\" disabled>"
    Then "<div" is colored as a keyword
    And "class" is colored as a type
    And "\"card\"" is colored as a string
    And "data-x" is colored as a type
    And "\"1\"" is colored as a string
    And "disabled" is colored as a type
    When a line adds "fish &amp; chips"
    Then "&amp;" is colored as a number

  Scenario: A script body colors as JavaScript and a style body as CSS
    Given a diff of "index.html"
    When a line adds "<script type=\"module\">"
    Then "<script type=\"module\">" is colored as a keyword
    When a line adds "const tank = { w: 34 };"
    Then "const" is colored as a keyword
    And "tank" is colored as a variable
    And "34" is colored as a number
    When a line adds "</script>"
    Then "</script>" is colored as a keyword
    When a line adds "<style>"
    Then "<style>" is colored as a keyword
    When a line adds "body { color: #fff; }"
    Then "body" is colored as a variable
    And "#fff" is colored as a number
    When a line adds "</style>"
    Then "</style>" is colored as a keyword

  Scenario: A strings file colors quoted keys values and comments
    Given a diff of "de.lproj/Localizable.strings"
    When a line adds ""Menu" = "Menü";"
    Then ""Menu"" is colored as a string
    And ""Menü"" is colored as a string
    And a "/* view title */" line is colored as a comment
    And a "// TODO rename" line is colored as a comment
    And an unquoted "key = value;" line colors nothing

  Scenario: An Xcode project colors its ids and keys
    Given a diff of "AIImageStudio.xcodeproj/project.pbxproj"
    When a line adds "B10000000000000000000001 /* App.swift in Sources */ = {isa = PBXBuildFile; fileRef = B20000000000000000000001; };"
    Then "B10000000000000000000001" is colored as a number
    And "isa" is colored as a keyword
    And "PBXBuildFile" is colored as a keyword
    And "App.swift in Sources" is colored as a comment

  Scenario: A desktop entry colors its keys and values
    Given a diff of "app.desktop"
    When a line adds "Name=Hunk"
    Then "Name" is colored as a keyword
    And "Hunk" is colored as a string
    And "Name = Hunk" colors the key and the value the same way
    And "[Desktop Entry]" is colored as a type
    And a "# note" line is colored as a comment

  Scenario: A regex with quotes inside stays one string
    Given a diff of "spec/xml_spec.rb"
    When a line adds "io.scan(/id="([^"]+)"/).flatten).to eq(ids)"
    Then the regex "/id="([^"]+)"/" is colored as a string
    And "flatten" is colored as a method
    And "ids" is colored as a variable
    And division such as "total / 2", "x /= 2", and tags such as "<Foo />" or "</p>" are not regexes
    And interpolation inside a regex, such as /#{name}/, is colored as code, and hover and Command-click open it

  Scenario: An env file colors keys and values
    Given a diff of "env.example"
    When a line adds a KEY=value assignment with a URL and a trailing comment
    Then the key is colored like a constant
    And the value is colored as a string
    And the comment is colored as a comment
    And ".env", ".env.production", "app.env", and other KEY=value files are colored the same way
    And a shell script is colored as shell, not as an env file
    And "env.rb" and "env.d.ts" keep their language coloring
    When I hover a key that the app reads with ENV.fetch or ENV[]
    Then a popup shows that read line
    And when that read is a "when ... then" line, the popup shows the whole case through end
    And Command-click, or Control-click on Linux, opens that line

  Scenario: Hover a C++ name
    Given a diff of a C++ file
    When I hover a call to a function
    Then a popup shows where that function is defined, with the comment above it as Markdown, its signature, and its body
    When I hover a class, a struct, an enum, or an enumerator
    Then a popup shows that definition
    When I hover a type that the project does not define
    Then a popup shows the "#include" line that names that type, in this file, the paired header or source, or a header this file includes
    And a type the project defines still opens that definition
    And an unresolved lowercase name stays closed, even when an "#include" uses that word
    When I hover a local, a parameter, or a field
    Then a popup shows the line that declares it
    When a function-shaped line sits inside a "/* … */" comment
    Then that name stays closed
    And a brace inside such a comment never cuts the function's popup, its body, or the locals after it
    When I hover a call such as text.indexOf and that method is not in the project
    Then the popup stays closed
    When I hover that function on its definition
    Then a popup shows a call to that function
    And Command-click, or Control-click on Linux, opens a C++ definition the same way it opens a method

  Scenario: Hover a Rust name
    Given a diff of a Rust file
    When I hover a const or a static
    Then a popup shows that definition, with the comment above it as Markdown and its value
    When I hover that const or static on its definition
    Then a popup shows a use of it
    When I hover a struct or an enum on its definition
    Then a popup shows a use of it, and a block such as an impl shows through the closing brace
    When I hover a call to a function
    Then a popup shows where that function is defined, with the comment above it as Markdown, its signature, and its body
    When I hover a struct, an enum, a trait, a type alias, or an enum variant
    Then a popup shows that definition
    When I hover a local, a parameter, or a field
    Then a popup shows the line that declares it
    When I hover a method on a value whose type is in the project
    Then a popup shows that method
    When I hover a method on a value whose type is not in the project
    Then the popup stays closed
    When I hover a module name from mod
    Then a popup shows that module file
    And Command-click, or Control-click on Linux, opens a Rust definition the same way it opens a method

  Scenario: Hover a JavaScript name
    Given a diff of a JavaScript file
    When I hover a call to a function
    Then a popup shows that definition, with the comment above it as Markdown
    When I hover a class
    Then a popup shows that definition
    When I hover a const, a let, or a var
    Then a popup shows that declaration
    When I hover an object key or a shorthand method inside a class or an object
    Then a popup shows that definition
    When I hover a call before its function is written
    Then hovering or Command-clicking the call opens that function
    When I hover that function on its definition
    Then the popup shows a use, and Command-click, or Control-click on Linux, opens it
    And a script body in an .html, .htm, .xml, .svg, or .vue file hovers the same names, while the markup stays plain
    And a popup opened from a script body colors its code as JavaScript, though the snippet shows no script tag

  Scenario: Hover a Python name
    Given a diff of a Python file
    When I hover a call to a function
    Then a popup shows where that def is defined, with its docstring as Markdown, or the comment above it
    When a def's signature spans lines
    Then the popup joins them into one signature
    When I hover a class
    Then a popup shows that definition
    When I hover a module constant or a class attribute
    Then a popup shows that assignment
    When I hover a local inside a def
    Then the popup stays closed
    When a name is written inside a string or a comment
    Then that line never indexes, and hovering it stays closed
    When I hover that def on its definition
    Then a popup shows a use of it
    And Command-click, or Control-click on Linux, opens a Python definition the same way it opens a method

  Scenario: Hover a Go name
    Given a diff of a Go file
    When I hover a call to a function
    Then a popup shows where that func is defined, with its doc comment as Markdown
    When a func's signature spans lines
    Then the popup joins them into one signature
    When I hover a call to a method
    Then a popup shows the func its receiver type owns
    When I hover a type, or a package var, const, field, or alias
    Then a popup shows that declaration
    When I hover a local inside a func
    Then the popup stays closed
    When a name is written inside a string or a comment
    Then that line never indexes, and hovering it stays closed
    When I hover that func on its definition
    Then a popup shows a use of it
    And Command-click, or Control-click on Linux, opens a Go definition the same way it opens a method

  Scenario: A shell script without an extension is colored
    Given a diff of "bin/deploy"
    And that file starts with "#!/bin/bash"
    When a line adds "if [ -n $NUM_LINES ]; then"
    Then "if" and "then" are colored as keywords
    And "$NUM_LINES" is colored as a variable
    And a "# note" line is colored as a comment
    And a ".sh" file is colored the same way
    And a "Dockerfile.development" or "Makefile.ci" file is colored the same way
    And a file that starts with "#!/usr/bin/env ruby" stays uncolored as shell

  Scenario: A CMake file colors commands and variables
    Given a diff of "CMakeLists.txt"
    When a line adds "set(CMAKE_CXX_STANDARD 20) # c++"
    Then "set" is colored as a keyword
    And "20" is colored as a number
    And "# c++" is colored as a comment
    When a line adds "target_include_directories(core PUBLIC ${CMAKE_SOURCE_DIR}/src)"
    Then "PUBLIC" is colored as a keyword
    And "${CMAKE_SOURCE_DIR}" is colored as a variable
    And a ".cmake" file is colored the same way
    And "SET" and "ON" are colored as keywords
    And a ".txt" file that is not CMakeLists.txt stays uncolored

  Scenario: A Gherkin file colors steps and strings
    Given a diff of "features/diff.feature"
    When a line adds "Given a diff of \"README.md\""
    Then "Given" is colored as a keyword
    And "\"README.md\"" is colored as a string
    When a line adds "Feature: Diff view"
    Then "Feature" is colored as a keyword
    When a line adds "# a note"
    Then "# a note" is colored as a comment
    When a line adds "@wip"
    Then "@wip" is colored as a variable
    And "Scenario", "When", "Then", and "And" are colored as keywords
    And the rest of the step stays uncolored
    And a file that is not ".feature" stays uncolored

  Scenario: Hover a Ruby method
    Given a diff of a Ruby file
    When I hover a call to a method
    Then a popup shows the file and line where that method is defined
    And the window stays usable while that definition is looked up
    And that lookup searches the repository for the hovered name
    And a call on an object built with new, including one whose arguments span lines, opens that method
    And the same holds for &.call and for .call on the next line
    And a definition in this file is labeled "Same file" and the line
    And that same-file popup appears before the repository search finishes
    And the popup shows the comment above it, its signature, and its whole body, using the free screen space and scrolling only when it still does not fit
    And that comment is formatted as Markdown, with comment marks and extra blank lines removed
    And that code is colored like the diff, and long lines wrap
    And shared leading spaces are removed
    And when I move the pointer off that name, the popup stays for a moment so I can reach it and scroll
    When I hover that method's definition
    Then a popup shows a call to that method
    And a call in this file appears before the repository search finishes
    And that call is on the same class, not another call of that name in the same file
    And that call is in the application when one exists, not a spec
    And the popup does not show that method's own body, even when the diff line and the worktree line disagree
    And a multi-line .call( shows every argument through the closing parenthesis
    And a call on a "when ... then" line shows the whole case through end
    When I hover a call before its method is written
    And that def is added and the diff reloads
    Then hovering or Command-clicking the call opens that method
    When I hover a call that exists only in the previous version on the old side
    Then a popup shows that method, labeled "(previous)"
    And Command-click, or Control-click on Linux, opens that definition on the old side
    When I hover a method definition on the left pane
    And that method is called from a different line in the previous version
    Then a popup shows that earlier call
    And Command-click, or Control-click on Linux, opens that call on the left pane

  Scenario: Jump to a Ruby definition
    Given a diff of a Ruby file
    When I hold Command on macOS, or Control on Linux, over a name that opens
    Then the pointer is a hand
    When I hold it over a name that does not open
    Then the pointer stays a text cursor
    When I Command-click a call to a method on macOS, or Control-click it on Linux
    Then the diff shows the file where that method is defined, at that line
    And that file stays listed even when it has no added or removed lines
    And the same click on the left pane opens that file from the previous revision
    And a reload keeps that previous-revision file on screen
    When I Command-click a symbol in before_action or another callback
    Then the diff shows that method's def, not the callback line
    And the same holds for after_save, around_action, skip_before_action, validate, and helper_method
    When I Command-click the name in an include_context string
    Then the diff shows that shared context
    And hovering that name, or include_context itself, shows the shared context, its comment, and its body
    And the same holds for include_examples, it_behaves_like, and it_should_behave_like
    And a call split over lines, with the name on the next line, opens it too
    And a later argument, such as a path, does not
    And those open shared_examples and shared_examples_for the same way
    When I hover a bare let or let! use
    Then a popup shows that let or let!, its comment, and its body
    And Command-click opens that let
    And a let from an included shared context opens the same way
    And hovering the let line itself stays quiet
    When I Command-click a symbol in Grape use :group
    Then the diff shows that params :group from named_params
    And hovering that name, or use itself, shows that params group, its comment, and its body
    And another symbol on the same use line opens its own params group
    And Rack middleware use does not
    When I Command-click a module name in helpers ::Module
    Then the diff shows that module
    And hovering that name, or helpers itself, shows the module, its comment, and its body
    And "helpers do" does not open a module
    When I Command-click a method name on its def on macOS, or Control-click it on Linux
    Then the diff shows a call to that method
    And on the left pane that call is the one from before the edit
    And that call is in the application when one exists, not a spec
    And a short class name on a receiver counts
    And a bare call in the same module counts
    And a bare call in a module that also defines that method counts
    And an unrelated class that defines and calls the same name does not
    And a sole method on a concern counts
    And a callback such as validate :name counts
    And the same holds for before_action, after_save, helper_method, and private :name
    And a method written as memoize def opens from a later call
    And "private def", "public def", and "protected def" open the same way
    And a line such as "use def things" does not
    And a field of that name on another class does not
    And a method name inside a quoted string, or a longer name that only shares a prefix, does not, unless that string is a form `action:` name
    And result.failure in another module that only shares a short class name does not
    And for initialize that call is .new on the class

  Scenario: Hover a call on a class
    Given a diff of a Ruby file that defines its own call method
    When I hover a call on a class
    Then a popup shows that class's call method
    And it does not show the call method in the file I am reading
    When I hover a call on a local such as "io.write"
    Then no definition popup appears
    When a local is assigned from a method that returns a class, and I hover a call on that local
    Then a popup shows that method on the returned class
    When a scope or has_many chain returns a model, and I hover a call on that scope
    Then a popup shows that method on the model
    And that still works through a query such as where or distinct, and through has_many :children as Child
    And &:name passed to map on that chain opens that method on the model
    And hovering a scope in that chain opens its declaration, including one from an included module
    And a query such as where(...).finished in an included module opens that enum value on the class
    And a method from an included module opens the same way when the receiver is a local named after that class
    And a same-named declaration on another class does not
    When a same-file helper returns a subclass of Base, and I hover a call through that helper
    Then a popup shows the method on Base
    When I hover a call on that settings class itself
    Then a popup shows that method on the class
    And it does not show a schema column of the same name
    When I hover a call on an endless method that only forwards
    Then the popup shows that shortcut and the body of the method it calls
    When an endless method only calls another endless method, the popup follows it to the method that has a body
    And an endless method that is the whole implementation stays that one line

  Scenario: Hover a class DSL declaration
    Given a diff of a Ruby file
    When I hover a name declared with has_many, gauge, or counter
    Then a popup shows that declaration
    When I hover a method on a chain built from that declaration, or through a helper that returns that class
    Then a popup shows that method on the class the declaration builds
    And that still opens when the mix is split across lines
    When I hover the declaration line itself
    Then the popup shows that declaration line, not the following lines of the class
    When I hover a call to a method declared with define_method, including a name built from a word list
    Then a popup shows that define_method
    And a predicate declared as define_method :ready? opens that line
    And a boolean field such as "active?" opens that field declaration, including when the type is on the next line
    And a call on a local whose name matches that class opens the same method, including one from an included module

  Scenario: Hover an ambiguous Ruby name
    Given a diff of a Ruby file
    When I hover a name that is defined in more than one file
    And no definition sits under a closer folder
    Then no definition popup appears
    When one definition sits under a closer folder
    Then that definition opens
    When I hover a call on an instance variable
    And the closer folder still decides
    Then that definition opens
    And a call on an instance variable that resolves to a class opens that method the same way

  Scenario: Hover a Ruby class
    Given a diff of a Ruby file
    When I hover a class or module name, including one nested in a module
    Then a popup shows the file and line where it is defined
    And a class whose file matches that name can open before the file text search finishes
    And the popup shows the comment above it, the class or module line, and the whole body, using the free screen space and scrolling only when it still does not fit
    And a nested class also shows the module around it
    And a bare short name opens the nested class that ends with it
    And a nested path that leaves out the outer module opens that class
    And when a top-level class has that same name, the popup shows that class
    When I hover User and another file also reopens class User
    Then the popup shows app/models/user.rb
    And class_name: 'User' opens that class, including when the option is on its own line
    And belongs_to :user opens that class, including when class_name is on the next line
    And a column of that name on another table does not
    When I Command-click that name on macOS, or Control-click it on Linux
    Then the diff shows that file at that line, even when it has no added or removed lines
    And Command-click, or Control-click on Linux, opens the definition the popup already shows
    When I Command-click the class name on its class or module line on macOS, or Control-click it on Linux
    Then the diff shows a file that uses that class, at that line

  Scenario: Hover a Ruby constant
    Given a diff of a Ruby file
    When I hover a constant, a symbol of that name, or a nested constant
    Then a popup shows its assignment
    And an assignment that interpolates a name shows only that assignment, not the following lines
    And Class::CONST opens that assignment when CONST is assigned on a module the class includes
    And an array value shows every element, through the closing bracket
    And a heredoc value shows every line, through its closing tag
    And a line that opens several heredocs shows through the last closing tag
    When I Command-click that constant on macOS, or Control-click it on Linux
    Then the diff shows that file at that line
    When I hover that constant on its assignment
    Then a popup shows a real use, not private_constant
    And the popup shows only that use line, not other "::" lines from that file
    When I hover a key in a constant hash, including a key on a later line of that hash
    Then a popup shows a use of that key, such as a fetch or index of that constant
    And Command-click opens that use
    When I hover that symbol on a fetch or index of the constant
    Then a popup shows that key in the constant hash
    And Command-click opens that key
    And the same key on another constant hash opens that other hash
    When the constant sits inside string interpolation, a regex, or a heredoc
    Then it is colored as code, and hover and Command-click work the same way
    And interpolation that continues on the next line stays code through the closing brace
    When I hover described_class::CONST in a spec under RSpec.describe
    Then a popup shows that constant on the described class
    And Command-click opens that assignment
    And hovering or Command-clicking described_class opens that class
    And a call such as described_class.model opens that class method

  Scenario: Hover an Active Record column
    Given a diff of a Ruby file
    When I hover a column on a model, or a symbol that names a column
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
    When I hover a use of a local after its assignment
    Then a popup shows that assignment, and the comment above it
    And a local in a block with no enclosing method, or at the top of the file, opens that assignment the same way
    And when that assignment is "name = if ...", the popup shows the whole if through end
    And Command-click opens that line
    When I hover a use of a method parameter
    Then a popup shows that method's def line
    And it does not show a schema column of the same name
    When I hover the assignment itself, an ordinary hash key with a value, a block parameter, or a method parameter on the def line
    Then no definition popup appears
    When I Command-click that assignment or that method parameter
    Then the diff shows a later use of that local in the same method
    When I hover a bare attr_reader or attr_accessor name, including that name before a dot
    And that class assigns the matching instance variable
    Then a popup shows that assignment
    And Command-click opens that line
    And a name listed on a later line of that reader opens the same way
    And a bare name without that reader stays a normal call
    And the same hover on the left pane opens that assignment from the previous version
    When I hover that name on the attr_reader or attr_accessor line, including a later symbol on the same line or on a following line
    Then a popup shows a call to it
    And that popup does not show the reader line, even when the diff line and the worktree line disagree
    And it does not show the instance-variable assignment
    When I hover a shorthand keyword for a same-file method, including memoize def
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
    And a ".cursorrules" or ".mdc" file is colored the same way

  Scenario: Open a file a markdown link names
    Given a diff of "README.md"
    When I hold Command on macOS, or Control on Linux, over "[guide.md](docs/guide.md)"
    Then the pointer is a hand
    When I Command-click that link on macOS, or Control-click it on Linux
    Then the diff shows "docs/guide.md" from its first line
    And that file stays listed even when it has no added or removed lines
    And a link that starts with "/" is read from the repository root
    And a web link, an "#anchor" link, or a link to a missing file keeps the text cursor

  Scenario: Open a file a path in the code names
    Given a diff of a Ruby file
    And a line names "config/initializers/http.rb"
    When I hold Command on macOS, or Control on Linux, over "config/initializers/http.rb"
    Then the pointer is a hand
    When I Command-click that path on macOS, or Control-click it on Linux
    Then the diff shows "config/initializers/http.rb" from its first line
    And a path is read beside the file that names it first, then from the repository root
    And a path that starts with "./" or "../" is read only beside that file
    And a path to a missing file, or the blank space after a path, keeps the text cursor

  Scenario: A Jbuilder file colors as Ruby
    Given a diff of a ".json.jbuilder" file
    When a line adds "json.partial! 'shared/item'"
    Then "json" is colored as a variable
    And "partial!" is colored as a method
    And the quoted path is colored as a string
    And a ".jbuilder" file is colored the same way

  Scenario: Open a Jbuilder partial
    Given a diff of a Jbuilder file
    And a line reads "json.partial! 'shared/item'"
    When I hold Command on macOS, or Control on Linux, over "shared/item"
    Then the pointer is a hand
    When I Command-click that path on macOS, or Control-click it on Linux
    Then the diff shows "app/views/shared/_item.json.jbuilder" from its first line
    And a name with no slash opens the matching partial beside that file
    And the same click in an ERB, Slim, or Arbre template opens that partial
    And the same click on a "render partial:" name in an admin file opens that partial
    And a missing partial keeps the text cursor

  Scenario: A YAML cassette colors as YAML
    Given a diff of "spec/cassettes/payments/success.yml"
    When a line adds "  method: get"
    Then "method" and "get" are colored as variables
    And a quoted value is colored as a string
    And a comment is colored as a comment

  Scenario: Open a VCR cassette
    Given a diff of a spec file
    And a line reads "VCR.use_cassette 'payments/success'"
    When I hold Command on macOS, or Control on Linux, over "payments/success"
    Then the pointer is a hand
    When I Command-click that name on macOS, or Control-click it on Linux
    Then the diff shows "spec/cassettes/payments/success.yml" from its first line
    And a cassette name with no slash opens the matching YAML file
    And a name: entry in a use_cassettes list opens the same way
    And a missing cassette keeps the text cursor

  Scenario: Open a file require_relative names
    Given a diff of a Ruby file beside another
    And a line reads "require_relative 'helper'"
    When I hold Command on macOS, or Control on Linux, over "helper"
    Then the pointer is a hand
    When I Command-click that name on macOS, or Control-click it on Linux
    Then the diff shows that helper file beside it from its first line
    And require_relative with double quotes or parentheses opens the same way
    And a path with ".rb", or with "./" or "../", is read beside that file
    And a missing file keeps the text cursor

  Scenario: Open a file require names
    Given a diff of a spec file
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
    Then Source and Rendered sit on that file's title as one segmented control, beside its added and removed counts
    And that title shows who created the file and who last modified it, with the same dates and clocks
    And a ".cursorrules" or ".mdc" file offers the same switch
    And that title is the only heading for the file
    And that title stays in the scroll and separates the file from the previous file
    When I choose Rendered
    Then that file is shown as a GitHub document in the same file panel
    And the whole rendered document is shown
    And another Markdown file in the same diff stays as source
    And that title still separates the rendered file from the previous file
    And the main scroll moves through that rendered document the same way it moves through a source file
    And headings, tables, and code blocks are styled
    And a "mermaid" code block is drawn as its diagram
    And both sides are shown when the file changed on each side
    And a paragraph, heading, list item, or table row with a removed line is tinted red on the old side
    And one with an added line is tinted green on the new side
    And inside a code block only the changed lines are tinted, blank ones included
    And neighbouring changed blocks share one full-width band with a colored left edge
    And that rendered file stays in the main scroll, with the other files
    And I can select text in that rendered page and copy it from the context menu
    When I choose Source
    Then the diff of that file is on screen again

  Scenario: A man page can be read rendered
    Given a diff of "man/ls.1"
    Then Source and Rendered sit on that file's title as one segmented control, beside its added and removed counts
    When I choose Rendered
    Then that file is shown as a man page in the same file panel
    And section headings, bold names, and italic arguments are styled
    And a blank line starts a new paragraph
    And each option in an indented list stays its own entry
    And a bullet in the source is shown as a bullet
    And both sides are shown when the file changed on each side
    And I can select text in that rendered page and copy it from the context menu
    When I choose Source
    Then the diff of that file is on screen again

  Scenario: A picture file is shown in the diff
    Given a diff of "docs/screenshot.webp"
    When I select that file
    Then the picture is in the diff, and the diff scrolls through it like a text file
    And a picture wider than the pane is fitted smoothly into that pane
    And the heading shows the picture's width and height and its file size, beside when the file was created and last modified
    And a changed picture shows the old and new images side by side
    And a new picture uses one pane
    And a changed binary file shows each side's type and size
    And a minified JavaScript or CSS file shows its opening comment, then its type and size
    And a compiled Interface Builder nib shows its owner class, the views of each window, and the outlet connections
    And an unchanged picture opened beside the diff uses one pane
    And a picture wider than the pane shows a zoom-in pointer
    When I click the picture
    Then the picture is shown at its full size, and I can scroll to the rest of it
    And the pointer is a zoom-out glass while the full-size picture is shown
    When I press Escape
    Then the picture fits the pane again
    When I open the pane menu on the picture
    And I choose "Show Full Size"
    Then the picture is shown at its full size
    When I open the pane menu
    And I choose "Fit Picture"
    Then the picture fits the pane again
    And a picture that already fits the pane keeps the plain pointer
    And a click on that picture leaves it fitted
    And the pane menu on that picture has no "Show Full Size"
    And the same holds for png, jpg, gif, webp, and avif
    And an svg file is shown as a picture, scaled to a readable size when the drawing is small
    And a picture that cannot be read shows "No picture"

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
    And "Open", "Refresh", and "Copy Reviews" each show a matching icon
    And the file filter and content search have distinct icons
    And the toolbar and the file header share a background color
    And tooltips use the window background and the normal text color
    And in the light theme, keywords, strings, comments, numbers, types, methods, and names use strong colors that stay readable on the code background and on changed lines

  Scenario: Text sizes follow the theme
    Given a diff is on screen
    Then the code uses the theme monospace size
    And file names, blame labels, and the rest of the window use the theme text size

  Scenario: A rename keeps each side's language
    Given "app.rb" is renamed to "app.cpp"
    Then the old side colors Ruby
    And the new side colors C++

  Scenario: A renamed file stays one file
    Given a file was renamed and then changed
    When I view uncommitted changes or this branch's merge request
    Then the file list shows the old name and the new name
    And the diff is that one rename
    When I choose "Staged"
    Then the file list shows the old name and the new name
    And the diff is the staged copy of that rename
