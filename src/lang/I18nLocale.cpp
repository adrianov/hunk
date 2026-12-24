// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "I18nKey.hpp"

#include "I18nYaml.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QRegularExpression>
#include <QSet>

namespace {

// One parsed locale file, kept with the modification time it was read at.
struct TreeEntry {
    QDateTime modified;
    I18nNode tree;
};

// Everything one repository's locale resolution needs, so a hover reads memory only.
struct Snapshot {
    QDateTime localesModified;
    QDateTime appModified;
    QStringList names;
    QString preferred;
    QHash<QString, TreeEntry> trees;
};

QMutex &mutex()
{
    static QMutex lock;
    return lock;
}

QHash<QString, Snapshot> &snapshots()
{
    static QHash<QString, Snapshot> table;
    return table;
}

I18nNode readTree(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return parseLocale(QString::fromUtf8(file.readAll()).split(QLatin1Char('\n')));
}

// The default locale `config.i18n.default_locale = :ru` declares in config/application.rb.
QString declaredLocale(const QString &path)
{
    QFile file(path);
    const QString text = file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    const auto match = QRegularExpression(QStringLiteral("config\\.i18n\\.default_locale\\s*=\\s*:(\\w+)")).match(text);
    return match.hasMatch() ? match.captured(1) : QString();
}

// Re-read the changed files; reuse the trees whose files did not move.
void refreshTrees(const QDir &locales, Snapshot &snap, Snapshot &fresh)
{
    for (const QString &name : fresh.names) {
        const QString path = locales.filePath(name);
        const QDateTime modified = QFileInfo(path).lastModified();
        auto it = snap.trees.constFind(name);
        if (it != snap.trees.constEnd() && it->modified == modified)
            fresh.trees.insert(name, *it);
        else
            fresh.trees.insert(name, TreeEntry {modified, readTree(path)});
    }
}

// Re-read the listing and the changed files; reuse the trees whose files did not move.
void refreshSnapshot(const QString &root, Snapshot &snap)
{
    const QDir locales(QDir(root).filePath(QStringLiteral("config/locales")));
    const QDir config(QDir(root).filePath(QStringLiteral("config")));
    Snapshot fresh;
    fresh.localesModified = snap.localesModified;
    fresh.appModified = snap.appModified;
    fresh.names = locales.entryList({QStringLiteral("*.yml"), QStringLiteral("*.yaml")}, QDir::Files, QDir::Name);
    fresh.preferred = declaredLocale(config.filePath(QStringLiteral("application.rb")));
    refreshTrees(locales, snap, fresh);
    snap = fresh;
}

// The snapshot of one repository, refreshed when either watched point moved on disk.
const Snapshot &snapshotFor(const QString &root)
{
    Snapshot &snap = snapshots()[root];
    const QDir config(QDir(root).filePath(QStringLiteral("config")));
    const QDateTime localesModified = QFileInfo(config.filePath(QStringLiteral("locales"))).lastModified();
    const QDateTime appModified = QFileInfo(config.filePath(QStringLiteral("application.rb"))).lastModified();
    if (snap.localesModified != localesModified || snap.appModified != appModified) {
        snap.localesModified = localesModified;
        snap.appModified = appModified;
        refreshSnapshot(root, snap);
    }
    return snap;
}

// Every locale code the files define, the repo's default first.
QStringList localeOrder(const Snapshot &snap)
{
    QSet<QString> codes;
    for (auto file = snap.trees.constBegin(); file != snap.trees.constEnd(); ++file)
        for (auto kid = file->tree.kids.constBegin(); kid != file->tree.kids.constEnd(); ++kid)
            codes.insert(kid.key());
    QStringList order = codes.values();
    order.sort();
    if (!snap.preferred.isEmpty() && codes.contains(snap.preferred)) {
        order.removeOne(snap.preferred);
        order.prepend(snap.preferred);
    }
    return order;
}

// The last file of one locale that defines `parts`, the way Rails loads its locale files.
I18nDef localeHit(const QDir &locales, const QString &root, const Snapshot &snap, const QString &name,
                  const QString &locale, const QStringList &parts)
{
    auto held = snap.trees.constFind(name);
    if (held == snap.trees.constEnd())
        return {};
    const I18nNode *node = &held->tree;
    auto top = node->kids.constFind(locale);
    node = top == node->kids.constEnd() ? nullptr : &top.value();
    for (const QString &part : parts) {
        if (!node)
            break;
        auto it = node->kids.constFind(part);
        node = it == node->kids.end() ? nullptr : &it.value();
    }
    if (!node || node->line <= 0)
        return {};
    return {QDir(root).relativeFilePath(locales.filePath(name)), node->line, node->value};
}

// The first locale of `order` that defines `parts`, walking its files the way Rails loads them.
I18nDef firstHit(const QDir &locales, const QString &root, const Snapshot &snap, const QStringList &order,
                 const QStringList &parts)
{
    for (const QString &locale : order) {
        I18nDef best;
        for (const QString &name : snap.names) {
            const I18nDef hit = localeHit(locales, root, snap, name, locale, parts);
            if (hit.found())
                best = hit;
        }
        if (best.found())
            return best;
    }
    return {};
}

} // namespace

I18nDef i18nDef(const QString &root, const QString &key)
{
    if (root.isEmpty() || key.isEmpty())
        return {};
    QMutexLocker lock(&mutex());
    const Snapshot &snap = snapshotFor(root);
    if (snap.names.isEmpty())
        return {};
    const QStringList order = localeOrder(snap);
    const QDir locales(QDir(root).filePath(QStringLiteral("config/locales")));
    return firstHit(locales, root, snap, order, key.split(QLatin1Char('.'), Qt::KeepEmptyParts));
}

// Drop one repository's snapshot so the next lookup re-reads it. A reload of the diff
// calls this, so a saved locale file reaches the tooltip without waiting for the
// directory's own modification time to move.
void i18nForget(const QString &root)
{
    if (root.isEmpty())
        return;
    QMutexLocker lock(&mutex());
    snapshots().remove(root);
}
