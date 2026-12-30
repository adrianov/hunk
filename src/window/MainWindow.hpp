// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"
#include "DiffRevert.hpp"
#include "GitBlame.hpp"
#include "MainDetail.hpp"

#include <QElapsedTimer>
#include <QFileSystemWatcher>
#include <QHash>
#include <QMainWindow>
#include <QStringList>
#include <QSet>
#include <QTimer>
#include <memory>

class DiffCanvas;
class GitRepo;
class QAction;
class QActionGroup;
class QCheckBox;
class QCloseEvent;
class QComboBox;
class QDockWidget;
class QDragEnterEvent;
class QDropEvent;
class QEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QMenu;
class QPlainTextEdit;
class QPoint;
class QPushButton;
class QShowEvent;
class QToolBar;
class QTreeWidget;

class QTreeWidgetItem;
class ReviewStore;

// Rows carry their diff path in this role so the list survives rebuilds, which shift row indexes.
constexpr int kTreePathRole = Qt::UserRole + 4;

// Where the file panel was pinned during the last rebuild: the current file's path and its viewport row top.
struct TreePin {
    QString path;
    int top = 0;
};
struct GitResult;
struct GitResultDeleter
{
    void operator()(GitResult *result) const;
};

// Merge-request window: file list, side-by-side diff, and review comments.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(bool smoke = false, QWidget *parent = nullptr);
    void openStart(const QString &path);

signals:
    void loaded(bool ok);

protected:
    void closeEvent(QCloseEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    bool eventFilter(QObject *object, QEvent *event) override;
    bool noteEvents(QObject *object, QEvent *event);

private:
    void wireStore();
    void notesChanged();
    void noteBodyEdited(int index);
    void buildChrome();
    QAction *makeOpen();
    QAction *makeRefresh();
    QAction *makeComment();
    QAction *makeCopy();
    QAction *makeQuit();
    void showAbout();
    void addAbout(QMenu *view);
    void addMenus(QAction *openAct, QAction *refreshAct, QAction *quitAct, QAction *commentAct, QAction *copyAct);
    void addThemeMenu(QMenu *view);
    void addThemeAction(QMenu *menu, QActionGroup *group, ThemePick pick, const QString &label);
    void chooseTheme(ThemePick pick);
    void repaintTheme();
    void watchSystemTheme();
    void fillBar(QToolBar *bar, QAction *openAct, QAction *refreshAct, QAction *commentAct, QAction *copyAct);
    void addModeBox(QToolBar *bar);
    void addRefBoxes(QToolBar *bar);
    void buildDiffPane();
    QWidget *makeFilePane();
    void buildReviews();
    QWidget *reviewPanel();
    void wireUi();
    void wireTree();
    void wireNotes();
    void wireMode();
    void restoreWindow();
    void openTreeItem(QTreeWidgetItem *item);
    void showNote(int row);
    void jumpNote(QListWidgetItem *item);
    void loadNote(int row);
    void saveNote();
    void reloadFresh();
    void openAt(const QString &path);
    void reload(bool keepScroll);
    void reloadQuiet();
    void askLoad(bool keepScroll, bool quiet);
    void showLoadProgress(const QString &text);
    void startLoad(const QString &path);
    void scheduleWatch(int msec = 400);
    void finishWatch();
    void watchApp(Qt::ApplicationState state);
    void clearDisk();
    void armDisk(const QStringList &ignored);
    void noteDisk(const QString &path);
    void markGap();
    bool growDisk(const QString &dir, const QString &skip);
    bool watchTree();
    bool watchRefs();
    void wireDisk();
    void growWatched(const QString &path);
    void rearmGitFile(const QString &path);
    void applyWatch(const GitResult &result);
    void reloadIfRangeChanged();
    void chooseRepo();
    void fillRecent();
    void addRecent(const QString &path);
    void rememberRecent(const QString &root);
    void openRecent();
    void onReady(const GitResult &result);
    bool takeStamp(const GitResult &result);
    void applyPicked(int mode);
    int loadMode(bool pick) const;
    bool sameDiff(const GitResult &result) const;
    bool stopForError(const GitResult &result);
    void rememberRoot(const QString &root);
    bool holdQuietDiff(const GitResult &result);
    void refreshSameDiff(const GitResult &result);
    void applyFreshDiff(const GitResult &result);
    void applyDeferred();
    bool listBusy() const;
    void applyBases(const GitResult &result);
    void showLoadError(const GitResult &result);
    void showLoadedDiff(const GitResult &result);
    void readyNotes();
    void showDiff(const GitResult &result, int scroll);
    QString emptyDiff() const;
    void showLoadedTitle();
    void keepOpened();
    void restoreLife(const DiffDoc &next);
    void openDefinition(const QString &path, int line, bool prior);
    void openHit(const QString &path);
    void dropOpened();
    void dropDirCache();
    void armDirTimer();
    void armDirs();
    void launchDirs();
    void fillDirFiles();
    void forgetDir(const QString &folder);
    void showDirFiles(const QString &folder);
    void hideDirFiles(const QString &folder);
    void toggleDirFiles(const QString &folder);
    void addDirToggle(QMenu *menu, QTreeWidgetItem *hit, QString *folder);
    void launchDir(const QString &folder, bool focus);
    void applyDir(int token, const QString &folder, const QList<FileDiff> &files, bool focus);
    void applyDirFiles(const QList<FileDiff> &files, bool focus);
    int takeOpened(const QString &path, const FileDiff &plain, bool prior);
    int plainIndex(const QString &path);
    int priorIndex(const QString &path);
    void showPlain();
    void showAt(int file, int line, bool prior);
    void keepShown(int file);
    void revealKept(const QString &path);
    void prepareRepoLabel();
    void showRepoPath();
    void tintRepoLabel();
    void rebuildTree();
    void filterTree();
    void fillTree(bool project);
    void resetTree(bool project);
    void fillGroups();
    void applyListFilter();
    void armFeed();
    QSet<int> feedSkip();
    void wireTreePin();
    void restoreTree(const QStringList &keep, const TreePin &pin, bool project);
    TreePin treePin(bool project) const;
    QStringList selectedTreePaths(bool project) const;
    bool projectSearch();
    void addHits();
    void dropHits();
    void dropLoad();
    void takeChangeset();
    void armHits(const QString &query, bool byName);
    void armGrepTimer();
    void launchHits();
    void applyHits(int token, const QStringList &hits);
    QString hitPath(const QTreeWidgetItem *item) const;
    void loadSeen();
    void markSeenFile(int file);
    void hideReviewed(int file);
    void hideReviewedFiles(const QStringList &paths);
    void closeOpened(int file);
    void finishClose(int listed);
    void noteReviewed(const FileDiff &diff);
    int firstShownFile(const QTreeWidgetItem *item) const;
    int nextListed(int file) const;
    QString stayListed(const QSet<QString> &gone) const;
    void showListed(int file);
    bool markReviewedPaths(const QStringList &paths, QSet<QString> *gone, QList<int> *opened);
    void closeOpenedFiles(QList<int> files);
    void unhideReviewed();
    void revealReviewed(int file);
    void applyHidden();
    bool fileCheckEvent(QObject *object, QEvent *event);
    bool takeCheck(QEvent *event);
    bool pressCheck(const QPoint &pos);
    bool releaseCheck(const QPoint &pos);
    void hoverCheck(const QPoint &pos);
    QString fileTip(const QTreeWidgetItem *item) const;
    void fillNotes();
    void refreshNotes();
    int keptNote(int slot, int oldCount, const QString &path, bool oldSide, int line, int end, const QString &body,
                 bool editing);
    void placeNoteRows();
    void addListedNote(int index);
    void restoreNoteRow(int row, bool editing);
    void commentSelection();
    void commentAt(int file, int row, bool oldSide);
    bool commentLine(int file, int row, bool *oldSide, int *line, QString *snippet) const;
    void copyReviews();
    void showStatus(const QString &text);
    int showLineStat();
    void updateStatus();
    void pushNoteKeys();
    void selectTreeFile(int file);
    void followTreeFile(int file);
    void filePathMenu(const QPoint &pos);
    QAction *reviewMenuAction(QMenu *menu, const QPoint &pos);
    void armDiscardRev(const GitResult &result);
    QAction *discardMenuAction(QMenu *menu, const QPoint &pos);
    void takeDiscard(QAction *action);
    void takeTrash(const QString &path);
    void discardFiles(const QStringList &paths);
    void revertSelection(int file, const QList<RevertPick> &picks);
    void showReverted(int file);
    bool restoreProjectFile(int file, const FileDiff &next);
    void paintReverted(int file, FileDiff next);
    void dropReverted(int file);
    void keepApplied();
    QAction *blameMenuAction(QMenu *menu, const QPoint &pos, const QString &path);
    void takeBlame(QAction *action);
    void toggleBlame(const QString &path);
    void keepWritten(const QStringList &paths);
    void keepBlame();
    void keepBlameWidth(int width);
    void loadBlameWidth();
    void wireAlign();
    void applyBlame(const QString &path, int token, const BlameSides &blame);
    void armBlame(const QString &path);
    void startBlame(const QString &path, const FileDiff &file);
    void forgetGoneBlame();
    void refreshBlame();
    void dropBlame();
    void armLife();
    void takeLife(int token, const DiffDoc &doc);
    void refreshLifeTips();
    void takePathAction(QAction *picked, const QString &path, const QString &folder);
    void finishPathMenu(QMenu *menu, const QPoint &pos, const QString &path, const QString &folder);

    GitRepo *m_git = nullptr;
    // False while browsing a plain folder: git-only menu entries (blame) hide.
    bool m_repo = false;
    ReviewStore *m_store = nullptr;
    DiffCanvas *m_diff = nullptr;
    QTreeWidget *m_tree = nullptr;
    QLineEdit *m_filter = nullptr;
    QLineEdit *m_search = nullptr;
    QHash<QString, QString> m_bodies;
    QString m_hitsQuery;
    QString m_hitsRoot;
    QStringList m_hits;
    bool m_hitsName = false;
    QSet<QString> m_changeset;
    int m_grepGen = 0;
    QSet<QString> m_blameWant;
    QHash<QString, int> m_blameToken;
    int m_lifeGen = 0;
    QComboBox *m_mode = nullptr;
    QComboBox *m_base = nullptr;
    QComboBox *m_head = nullptr;
    QMenu *m_recent = nullptr;
    QLabel *m_repoLabel = nullptr;
    QLabel *m_stat = nullptr;
    QLabel *m_dels = nullptr;
    QPushButton *m_unhide = nullptr;
    QListWidget *m_notes = nullptr;
    QPlainTextEdit *m_editor = nullptr;
    QPushButton *m_copy = nullptr;
    QPushButton *m_clear = nullptr;
    QCheckBox *m_cleanup = nullptr;
    QDockWidget *m_dock = nullptr;
    DiffDoc m_doc;
    QHash<QString, QString> m_seen;
    QHash<QString, QString> m_hidden;
    QString m_root;
    QStringList m_opened;
    QSet<QString> m_priorOpened;
    QSet<QString> m_kept;
    QSet<QString> m_fullDirs;
    QHash<QString, QList<FileDiff>> m_dirFiles;
    int m_dirGen = 0;
    QString m_startPath;
    QString m_title;
    QString m_conflict;
    QString m_drift;
    QString m_appliedBase;
    QString m_appliedHead;
    bool m_typedRefs = false;
    QString m_appliedStamp;
    QString m_appliedDiff;
    QString m_discardRev;
    QString m_leftRev;
    QString m_rightRev;
    QTimer m_watch;
    QTimer m_grep;
    QTimer m_dir;
    QTimer m_feed;
    QString m_listQuery;
    QString m_listSearch;
    bool m_hitsTree = false;
    std::unique_ptr<GitResult, GitResultDeleter> m_deferred;
    QFileSystemWatcher m_disk;
    QString m_gitDir;
    QString m_watchRoot;
    QSet<QString> m_ignored;
    bool m_diskGap = false;
    int m_gapLeft = 0;
    int m_scrollKeep = 0;
    bool m_loading = false;
    bool m_stampLoad = false;
    bool m_stampOnly = false;
    bool m_quiet = false;
    bool m_seenLoad = false;
    bool m_watchAgain = false;
    bool m_noteLock = false;
    bool m_navLock = false;
    QElapsedTimer m_listBusy;
    int m_treePinFile = -1;
    int m_checkFile = -1;
    bool m_smoke = false;
    bool m_pickMode = false;
    bool m_keepMode = true;
    int m_heldMode = -1;
    bool m_dockSized = false;
};
