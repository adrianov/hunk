// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

#include <QProcess>
#include <QProcessEnvironment>

namespace {

QStringList gitConfig()
{
    return {QStringLiteral("-c"), QStringLiteral("color.ui=false"),
            QStringLiteral("-c"), QStringLiteral("color.diff=false"),
            QStringLiteral("-c"), QStringLiteral("core.quotepath=false")};
}

QProcessEnvironment gitEnv()
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("GIT_PAGER"), QString());
    env.insert(QStringLiteral("GIT_TERMINAL_PROMPT"), QStringLiteral("0"));
    return env;
}

void launchGit(QProcess &process, const QString &cwd, const QStringList &args)
{
    QStringList full = gitConfig();
    if (!cwd.isEmpty())
        full << QStringLiteral("-C") << cwd;
    full << args;
    process.setProgram(QStringLiteral("git"));
    process.setArguments(full);
    process.setProcessEnvironment(gitEnv());
    process.start();
}

GitCmd readOutput(QProcess &process)
{
    GitCmd cmd;
    cmd.code = process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
    cmd.out = QString::fromUtf8(process.readAllStandardOutput());
    cmd.err = QString::fromUtf8(process.readAllStandardError()).trimmed();
    return cmd;
}

GitCmd stopGit(QProcess &process, const QString &message)
{
    process.kill();
    process.waitForFinished(2000);
    return {-1, {}, message};
}

} // namespace

QString branchPointName()
{
    return QStringLiteral("branching point");
}

QStringList branchRefs(const QString &root, const QString &current)
{
    QStringList names = runGit(root, {QStringLiteral("for-each-ref"), QStringLiteral("--sort=-committerdate"),
                                      QStringLiteral("--format=%(refname:short)"), QStringLiteral("refs/heads")})
                            .out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    if (!current.isEmpty() && !names.contains(current))
        names.prepend(current);
    return names;
}

GitCmd runGit(const QString &cwd, const QStringList &args, const QByteArray &input)
{
    QProcess process;
    launchGit(process, cwd, args);
    if (!process.waitForStarted(5000))
        return {-1, {}, QStringLiteral("git not found")};
    if (!input.isEmpty())
        process.write(input);
    process.closeWriteChannel();
    if (!process.waitForFinished(120000))
        return stopGit(process, QStringLiteral("git timed out"));
    return readOutput(process);
}
