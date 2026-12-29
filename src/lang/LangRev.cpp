// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

#include <QProcess>
#include <QProcessEnvironment>

namespace {

void gitEnv(QProcess *process)
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("GIT_TERMINAL_PROMPT"), QStringLiteral("0"));
    process->setProcessEnvironment(env);
}

void gitArgs(QProcess *process, const QString &root, const QStringList &args)
{
    QStringList full{QStringLiteral("-c"), QStringLiteral("core.quotepath=false"), QStringLiteral("-C"), root};
    full << args;
    process->setProgram(QStringLiteral("git"));
    process->setArguments(full);
}

bool gitWait(QProcess *process, const QByteArray &input)
{
    process->start();
    if (!process->waitForStarted(5000))
        return false;
    if (!input.isEmpty())
        process->write(input);
    process->closeWriteChannel();
    if (process->waitForFinished(120000))
        return true;
    process->kill();
    return false;
}

int gitBytes(const QString &root, const QStringList &args, const QByteArray &input, QByteArray *out)
{
    QProcess process;
    gitEnv(&process);
    gitArgs(&process, root, args);
    if (!gitWait(&process, input) || process.exitStatus() != QProcess::NormalExit)
        return -1;
    *out = process.readAllStandardOutput();
    return process.exitCode();
}

void addGrep(QStringList *args, const QString &name)
{
    *args << QStringLiteral("-e") << name;
    const QString stem = langPredStem(name);
    if (!stem.isEmpty())
        *args << QStringLiteral("-e") << stem;
}

QStringList grepArgs(const QString &rev, const QStringList &names)
{
    QStringList args = QStringLiteral("grep -I -F -w -l -z").split(QLatin1Char(' '));
    for (const QString &name : names)
        addGrep(&args, name);
    args << rev << QStringLiteral("--") << QStringLiteral(".");
    return args;
}

void addSkip(QStringList *args)
{
    for (const char *const *item = langSkipDirs(); *item; ++item)
        args->append(QStringLiteral(":(exclude,glob)**/") + QLatin1String(*item) + QStringLiteral("/**"));
}

QStringList grepPaths(const QByteArray &raw, const QString &rev)
{
    const QString prefix = rev + QLatin1Char(':');
    QStringList paths;
    for (const QByteArray &part : raw.split('\0')) {
        if (part.isEmpty())
            continue;
        const QString text = QString::fromUtf8(part);
        paths.append(text.startsWith(prefix) ? text.mid(prefix.size()) : text);
    }
    return paths;
}

int blobSize(const QByteArray &header, bool *missing)
{
    *missing = header.endsWith(" missing");
    if (*missing)
        return 0;
    const int space = header.lastIndexOf(' ');
    bool ok = false;
    const int size = space < 0 ? -1 : header.mid(space + 1).toInt(&ok);
    return ok && size >= 0 ? size : -1;
}

QString copyBlob(const QByteArray &raw, int nl, int size, int *at)
{
    const QString text = QString::fromUtf8(raw.mid(nl + 1, size));
    *at = nl + 1 + size;
    if (*at < raw.size() && raw.at(*at) == '\n')
        ++*at;
    return text;
}

QString takeBlob(const QByteArray &raw, int *at)
{
    const int nl = raw.indexOf('\n', *at);
    if (nl < 0)
        return {};
    bool missing = false;
    const int size = blobSize(raw.mid(*at, nl - *at), &missing);
    if (missing) {
        *at = nl + 1;
        return {};
    }
    if (size < 0 || nl + 1 + size > raw.size()) {
        *at = -1;
        return {};
    }
    return copyBlob(raw, nl, size, at);
}

QByteArray blobInput(const QString &rev, const QStringList &paths)
{
    QByteArray input;
    for (const QString &path : paths)
        input += rev.toUtf8() + ':' + path.toUtf8() + '\n';
    return input;
}

QHash<QString, QString> readBlobs(const QString &root, const QString &rev, const QStringList &paths)
{
    QByteArray raw;
    QHash<QString, QString> texts;
    if (gitBytes(root, {QStringLiteral("cat-file"), QStringLiteral("--batch")}, blobInput(rev, paths), &raw) != 0)
        return texts;
    int at = 0;
    for (const QString &path : paths) {
        if (at < 0)
            break;
        texts.insert(path, takeBlob(raw, &at));
    }
    return texts;
}

} // namespace

QHash<QString, QString> revTexts(const QString &root, const QString &rev, const QStringList &names)
{
    QByteArray raw;
    if (root.isEmpty() || rev.isEmpty() || names.isEmpty())
        return {};
    QStringList sought = names;
    if (!sought.contains(QLatin1String("define_method")))
        sought.append(QStringLiteral("define_method"));
    QStringList args = grepArgs(rev, sought);
    addSkip(&args);
    if (gitBytes(root, args, {}, &raw) != 0)
        return {};
    const QStringList paths = grepPaths(raw, rev);
    return paths.isEmpty() ? QHash<QString, QString>() : readBlobs(root, rev, paths);
}

QString revText(const QString &root, const QString &rev, const QString &path)
{
    return readBlobs(root, rev, {path}).value(path);
}
