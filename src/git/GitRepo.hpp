// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QMetaObject>
#include <QObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <functional>

// What to ask git for.
enum class DiffMode { MergeRequest, Uncommitted, Staged, LastCommit, Today, Project };

// Result of one git diff load. `error` is empty on success.
struct GitResult {
    QString root;
    QString branch;
    QString baseRef;
    QString headRef;
    QStringList bases;
    QStringList branches;
    QString leftLabel;
    QString rightLabel;
    QString title;
    QString conflict;
    QString drift;
    QString diffText;
    QString leftRev;
    QString rightRev;
    bool worktree = false;
    // True once the folder resolved to a git worktree; plain directory browsing
    // (no git) leaves it off, so repo-only menu items can hide themselves.
    bool repo = false;
    DiffMode mode = DiffMode::MergeRequest;
    QStringList untracked;
    QString workStatus;
    DiffDoc doc;
    QString error;
    QString diskStamp;
    QString stamp;
    QStringList ignored;
    bool ignoredReady = false;
    bool unchanged = false;
};

// Loading progress reported from the loader thread, one stage text at a time.
using GitProgress = std::function<void(const QString &)>;

// Runs git on a background thread and emits `ready` and `progress` on the GUI thread.
class GitRepo : public QObject {
    Q_OBJECT
public:
    explicit GitRepo(QObject *parent = nullptr);
    void load(const QString &startPath, DiffMode mode, const QString &baseRef, const QString &headRef,
              const QString &stamp, bool quiet, bool listIgnored, bool follow, bool pick,
              const QList<FileDiff> &prior = {});

signals:
    void ready(const GitResult &result);
    void progress(const QString &text);

private:
    std::atomic<int> generation {0};
};
