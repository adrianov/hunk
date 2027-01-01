// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

enum class Lang {
    None, Ruby, Py, Js, Cpp, Rust, Go, Java, Kotlin, Swift, Shell, Css, Html, Json, Yaml, Sql, Php, Lua, Elixir,
    Markdown, Env, Erb, Slim, Cmake, Gherkin, Toml, Man, Desktop, GemLock, GitIgnore, CodeOwners, Alloy, Scm, Pbxproj,
    Strings
};

enum RuleFlag : unsigned {
    RubyId = 1,
    Triple = 2,
    Preproc = 4,
    Caps = 8,
    Html = 16,
    Marks = 32,
    Css = 64,
    Fold = 128,
    Md = 256,
    Regex = 512,
    Env = 1024,
    Erb = 2048,
    Slim = 4096,
    Cmake = 8192,
    Gherkin = 16384,
    Toml = 32768,
    Json = 65536,
    Man = 131072,
    Desktop = 262144,
    GemLock = 524288,
    GitIgnore = 1048576,
    CodeOwners = 2097152,
    Scm = 4194304,
    Pbx = 8388608,
    Strings = 16777216
};

struct Rule {
    const char *line = nullptr;
    const char *open = nullptr;
    const char *close = nullptr;
    const char *const *words = nullptr;
    unsigned flags = 0;
};

// One Ruby heredoc still waiting for its closing tag.
struct HereDoc {
    QString tag;
    bool indent = false;
    bool interp = true;
    int depth = -1; // brace depth inside "#{"; -1 when the interpolation is closed
};

struct Scan {
    bool block = false;
    bool triple = false;
    bool code = false;
    bool remark = false; // open <%# … %> across lines
    char quote = 0;
    Lang embed = Lang::None; // open <script>/<style> region: Js or Css
    QList<HereDoc> heredocs;
};

Rule ruleFor(Lang lang);
Lang langFor(const QString &path);
QString sidePath(const FileDiff &file, bool left);
void colorSide(FileDiff *file, bool left, const Rule &rule);

// Unknown paths that are only KEY=value (and # comments) color as .env.
bool envContent(const FileDiff &file, bool left);
bool envFile(const QString &base);
// Unknown paths whose first line is a shell shebang color as shell.
bool shellContent(const FileDiff &file, bool left);

void addSpan(QList<SynSpan> *out, int start, int end, SynKind kind);

// A tag ends past the next '>', at the line end when it never closes.
inline int htmlTagEnd(const QString &text, int index)
{
    const int gt = text.indexOf(QLatin1Char('>'), index + 1);
    return gt < 0 ? text.size() : gt + 1;
}

inline bool tagNameChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('-') || ch == QLatin1Char('_')
        || ch == QLatin1Char(':') || ch == QLatin1Char('.');
}

inline int tagNameEnd(const QString &text, int at)
{
    int cursor = at;
    while (cursor < text.size() && tagNameChar(text.at(cursor)))
        ++cursor;
    return cursor;
}

bool wordChar(QChar ch, const Rule &rule);
int takeToken(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int eatString(const QString &text, int index, QList<SynSpan> *out);
int eatInterp(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int eatHere(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int resumeHere(const QString &text, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int codeEnd(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out, int *depth = nullptr);
int eatRegex(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int eatTriple(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int eatNumber(const QString &text, int index, QList<SynSpan> *out);
int eatHex(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatWord(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatMark(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatBrace(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatBlock(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int eatLine(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatHash(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
Lang embedOpen(const QString &text, int index, int end);
int embedBody(const QString &text, int from, const Rule &rule, Scan *scan, QList<SynSpan> *out);
void colorAttrs(const QString &text, int from, int stop, QList<SynSpan> *out);
int eatTag(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int eatEntity(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int resumeEmbed(const QString &text, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int resumeBlock(const QString &text, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int resumeString(const QString &text, Scan *scan, QList<SynSpan> *out);
int eatMarkdown(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int eatEnv(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatEmph(const QString &text, int index, QList<SynSpan> *out);
int resumeFence(const QString &text, Scan *scan, QList<SynSpan> *out);
int eatErb(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int resumeErb(const QString &text, const Rule &rule, Scan *scan, QList<SynSpan> *out);
int eatSlim(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatToml(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatJson(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatScm(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatPbx(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatMan(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatDesktop(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatLock(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatIgnore(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
int eatOwners(const QString &text, int index, const Rule &rule, QList<SynSpan> *out);
void colorRuby(const QString &text, int start, int end, QList<SynSpan> *out);
