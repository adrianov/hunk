// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "ManHtml.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>

namespace {

QString manTool()
{
    const QDir dir(QCoreApplication::applicationDirPath());
    const QString beside = dir.filePath(QStringLiteral("mandoc"));
    if (QFileInfo(beside).isExecutable())
        return beside;
    const QString bundled = dir.filePath(QStringLiteral("../Resources/mandoc"));
    return QFileInfo(bundled).isExecutable() ? bundled : beside;
}

QString plainHtml(const QString &source)
{
    return QStringLiteral("<pre>") + source.toHtmlEscaped() + QStringLiteral("</pre>");
}

bool startMan(QProcess *proc)
{
    proc->start(manTool(), {QStringLiteral("-T"), QStringLiteral("html"), QStringLiteral("-O"), QStringLiteral("fragment")});
    return proc->waitForStarted(3000);
}

QString manOut(QProcess *proc, const QString &source)
{
    proc->write(source.toUtf8());
    proc->closeWriteChannel();
    if (!proc->waitForFinished(15000) || proc->exitCode() != 0)
        return {};
    return QString::fromUtf8(proc->readAllStandardOutput());
}

} // namespace

QString manHtml(const QString &source)
{
    QProcess proc;
    if (!startMan(&proc))
        return plainHtml(source);
    const QString html = manOut(&proc, source);
    return html.isEmpty() ? plainHtml(source) : html;
}
