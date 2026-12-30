// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "Syntax.hpp"

#include "SyntaxRule.hpp"

namespace {

const char *kRuby[] = {
    "alias", "and", "begin", "break", "case", "class", "def", "defined?", "do", "else", "elsif", "end",
    "ensure", "false", "for", "if", "in", "module", "next", "nil", "not", "or", "redo", "rescue", "retry",
    "return", "self", "super", "then", "true", "undef", "unless", "until", "when", "while", "yield",
    "require", "include", "extend", "raise", "attr_reader", "attr_writer", "attr_accessor", "private",
    "protected", "public", nullptr};
const char *kPy[] = {
    "False", "None", "True", "and", "as", "assert", "async", "await", "break", "class", "continue", "def",
    "del", "elif", "else", "except", "finally", "for", "from", "global", "if", "import", "in", "is",
    "lambda", "nonlocal", "not", "or", "pass", "raise", "return", "try", "while", "with", "yield", nullptr};
const char *kJs[] = {
    "async", "await", "break", "case", "catch", "class", "const", "continue", "debugger", "default", "delete",
    "do", "else", "export", "extends", "false", "finally", "for", "function", "if", "import", "in",
    "instanceof", "let", "new", "null", "of", "return", "static", "super", "switch", "this", "throw", "true",
    "try", "typeof", "undefined", "var", "void", "while", "yield", nullptr};
const char *kCpp[] = {
    "auto", "bool", "break", "case", "catch", "char", "class", "const", "constexpr", "continue", "delete",
    "do", "else", "enum", "false", "for", "if", "int", "namespace", "new", "nullptr", "override", "private",
    "protected", "public", "return", "sizeof", "static", "struct", "switch", "template", "this", "throw",
    "true", "try", "typedef", "typename", "using", "virtual", "void", "while", nullptr};
const char *kRust[] = {
    "as", "async", "await", "break", "const", "continue", "crate", "dyn", "else", "enum", "false", "fn",
    "for", "if", "impl", "in", "let", "loop", "match", "mod", "move", "mut", "pub", "ref", "return", "self",
    "struct", "super", "trait", "true", "type", "unsafe", "use", "where", "while", nullptr};
const char *kGo[] = {
    "break", "case", "chan", "const", "continue", "defer", "else", "fallthrough", "false", "for", "func",
    "go", "goto", "if", "import", "interface", "map", "nil", "package", "range", "return", "select",
    "struct", "switch", "true", "type", "var", nullptr};
const char *kJava[] = {
    "boolean", "break", "case", "catch", "class", "continue", "else", "enum", "extends", "false", "final",
    "for", "if", "implements", "import", "instanceof", "int", "interface", "new", "null", "package",
    "private", "protected", "public", "return", "static", "super", "switch", "this", "throw", "throws",
    "true", "try", "void", "while", nullptr};
const char *kKotlin[] = {
    "as", "break", "catch", "class", "companion", "continue", "data", "else", "false", "for", "fun", "if",
    "import", "in", "interface", "internal", "is", "null", "object", "override", "package", "private",
    "protected", "public", "return", "sealed", "super", "suspend", "this", "throw", "true", "try", "val",
    "var", "when", "while", nullptr};
const char *kSwift[] = {
    "as", "break", "case", "catch", "class", "continue", "defer", "else", "enum", "extension", "false",
    "for", "func", "guard", "if", "import", "in", "inout", "internal", "let", "nil", "private", "protocol",
    "public", "return", "self", "static", "struct", "super", "switch", "throw", "throws", "true", "try",
    "var", "where", "while", nullptr};
const char *kShell[] = {
    "case", "do", "done", "echo", "elif", "else", "esac", "exit", "export", "false", "fi", "for", "function",
    "if", "in", "local", "return", "then", "true", "while", nullptr};
const char *kPhp[] = {
    "as", "break", "case", "catch", "class", "const", "continue", "echo", "else", "elseif", "extends",
    "false", "for", "foreach", "function", "if", "implements", "interface", "namespace", "new", "null",
    "private", "protected", "public", "return", "static", "switch", "throw", "true", "try", "use",
    "while", nullptr};
const char *kLua[] = {
    "and", "break", "do", "else", "elseif", "end", "false", "for", "function", "if", "in", "local", "nil",
    "not", "or", "repeat", "return", "then", "true", "until", "while", nullptr};
const char *kElixir[] = {
    "alias", "and", "case", "cond", "def", "defmodule", "defp", "do", "else", "end", "false", "fn", "for",
    "if", "import", "nil", "not", "or", "raise", "require", "true", "unless", "use", "when", "with", nullptr};
const char *kSql[] = {
    "and", "as", "by", "create", "delete", "distinct", "false", "from", "group", "having", "inner", "insert",
    "into", "join", "left", "limit", "null", "offset", "on", "or", "order", "outer", "right", "select",
    "set", "table", "true", "union", "update", "values", "where", nullptr};
const char *kJson[] = {"true", "false", "null", nullptr};
const char *kToml[] = {"true", "false", nullptr};
const char *kLock[] = {"in", "nil", "version", "with", nullptr};
const char *kYaml[] = {"true", "false", "yes", "no", "null", nullptr};
const char *kCss[] = {"important", nullptr};
const char *kAlloy[] = {"true", "false", "null", nullptr};
const char *kCmake[] = {
    "if", "elseif", "else", "endif", "foreach", "endforeach", "while", "endwhile", "function", "endfunction",
    "macro", "endmacro", "block", "endblock", "break", "continue", "return", "cmake_minimum_required",
    "cmake_policy", "project", "set", "unset", "option", "include", "include_guard", "add_subdirectory",
    "enable_language", "enable_testing", "add_executable", "add_library", "add_custom_command",
    "add_custom_target", "add_dependencies", "add_test", "add_compile_definitions", "add_compile_options",
    "add_definitions", "add_link_options", "target_compile_definitions", "target_compile_features",
    "target_compile_options", "target_include_directories", "target_link_directories", "target_link_libraries",
    "target_link_options", "target_precompile_headers", "target_sources", "set_target_properties",
    "set_source_files_properties", "get_target_property", "get_property", "set_property", "get_filename_component",
    "install", "export", "find_package", "find_library", "find_path", "find_program", "find_file", "message",
    "file", "configure_file", "execute_process", "string", "list", "math", "separate_arguments",
    "cmake_parse_arguments", "cmake_path", "fetchcontent_declare", "fetchcontent_makeavailable",
    "fetchcontent_populate", "qt_add_resources", "qt_add_executable", "on", "off", "true", "false", "yes", "no",
    "version", "languages", "required", "components", "static", "shared", "interface", "object", "module",
    "public", "private", "cache", "bool", "filepath", "path", "internal", "force", "and", "or", "not", "matches",
    "in", "lists", "items", "command", "name", "properties", "files", "prefix", "targets", "destination",
    "status", "fatal_error", "warning", "notice", "apple", "unix", "win32", "git_repository", "git_tag",
    "git_shallow", "patch_command", nullptr};
const char *kGherkin[] = {
    "Feature", "Rule", "Background", "Scenario", "Outline", "Template", "Examples", "Example", "Scenarios",
    "Given", "When", "Then", "And", "But", nullptr};

struct Ext {
    const char *ext;
    Lang lang;
};

const Ext kExts[] = {
    {"rb", Lang::Ruby}, {"arb", Lang::Ruby}, {"rake", Lang::Ruby}, {"ru", Lang::Ruby}, {"gemspec", Lang::Ruby},
    {"gemfile", Lang::Ruby}, {"rakefile", Lang::Ruby}, {"brewfile", Lang::Ruby}, {"vagrantfile", Lang::Ruby},
    {"jbuilder", Lang::Ruby},
    {"py", Lang::Py}, {"pyi", Lang::Py}, {"pyw", Lang::Py},
    {"js", Lang::Js}, {"jsx", Lang::Js}, {"mjs", Lang::Js}, {"cjs", Lang::Js}, {"ts", Lang::Js}, {"tsx", Lang::Js},
    {"c", Lang::Cpp}, {"h", Lang::Cpp}, {"hh", Lang::Cpp}, {"hpp", Lang::Cpp}, {"cc", Lang::Cpp},
    {"cpp", Lang::Cpp}, {"cxx", Lang::Cpp}, {"m", Lang::Cpp}, {"mm", Lang::Cpp},
    {"rs", Lang::Rust}, {"go", Lang::Go}, {"java", Lang::Java}, {"kt", Lang::Kotlin}, {"kts", Lang::Kotlin},
    {"swift", Lang::Swift},
    {"sh", Lang::Shell}, {"bash", Lang::Shell}, {"zsh", Lang::Shell}, {"dockerfile", Lang::Shell}, {"makefile", Lang::Shell},
    {"css", Lang::Css}, {"scss", Lang::Css}, {"sass", Lang::Css},
    {"html", Lang::Html}, {"htm", Lang::Html}, {"xml", Lang::Html}, {"svg", Lang::Html}, {"vue", Lang::Html},
    {"plist", Lang::Html}, {"xcworkspacedata", Lang::Html}, {"xcscheme", Lang::Html}, {"entitlements", Lang::Html},
    {"xib", Lang::Html}, {"storyboard", Lang::Html},
    {"desktop", Lang::Desktop},
    {"erb", Lang::Erb}, {"app", Lang::Erb}, {"slim", Lang::Slim},
    {"json", Lang::Json}, {"pbxproj", Lang::Pbxproj}, {"yml", Lang::Yaml}, {"yaml", Lang::Yaml},
    {"toml", Lang::Toml},
    {"sql", Lang::Sql}, {"php", Lang::Php}, {"lua", Lang::Lua}, {"ex", Lang::Elixir}, {"exs", Lang::Elixir},
    {"md", Lang::Markdown}, {"markdown", Lang::Markdown}, {"mdc", Lang::Markdown}, {"cursorrules", Lang::Markdown},
    {"cmake", Lang::Cmake}, {"feature", Lang::Gherkin}, {"env", Lang::Env},
    {"gitignore", Lang::GitIgnore}, {"dockerignore", Lang::GitIgnore}, {"alloy", Lang::Alloy},
    {"scm", Lang::Scm}, {"strings", Lang::Strings},
};

QString baseName(const QString &path)
{
    const int slash = path.lastIndexOf(QLatin1Char('/'));
    return (slash < 0 ? path : path.mid(slash + 1)).toLower();
}

QString extOf(const QString &base)
{
    const int dot = base.lastIndexOf(QLatin1Char('.'));
    return dot < 0 ? base : base.mid(dot + 1);
}

// Xcode object types such as PBXBuildFile and XCConfigurationList color as keywords.
const char *const kPbx[] = {
    "PBXAggregateTarget", "PBXBuildFile", "PBXBuildRule", "PBXContainerItemProxy", "PBXCopyFilesBuildPhase",
    "PBXFileReference", "PBXFileSystemSynchronizedBuildFileExceptionSet", "PBXFileSystemSynchronizedRootGroup",
    "PBXFrameworksBuildPhase", "PBXGroup", "PBXHeadersBuildPhase", "PBXLegacyTarget", "PBXNativeTarget",
    "PBXProject", "PBXReferenceProxy", "PBXResourcesBuildPhase", "PBXShellScriptBuildPhase",
    "PBXSourcesBuildPhase", "PBXTargetDependency", "PBXVariantGroup", "XCBuildConfiguration",
    "XCConfigurationList", "XCRemoteSwiftPackageReference", "XCSwiftPackageProductDependency", "XCVersionGroup",
    nullptr};

Rule scriptRule(Lang lang)
{
    switch (lang) {
    case Lang::Ruby:
        return {"#", "=begin", "=end", kRuby, RubyId | Marks | Caps | Regex};
    case Lang::Py:
        return {"#", nullptr, nullptr, kPy, Triple | Caps};
    case Lang::Js:
        return {"//", "/*", "*/", kJs, Caps | Regex};
    case Lang::Shell:
        return {"#", nullptr, nullptr, kShell, Marks};
    case Lang::Php:
        return {"//", "/*", "*/", kPhp, Marks | Caps};
    case Lang::Lua:
        return {"--", "--[[", "]]", kLua, 0};
    case Lang::Elixir:
        return {"#", nullptr, nullptr, kElixir, Marks | Caps};
    case Lang::Yaml:
        return {"#", nullptr, nullptr, kYaml, 0};
    case Lang::Env:
        return {"#", nullptr, nullptr, nullptr, Env};
    case Lang::Cmake:
        return {"#", nullptr, nullptr, kCmake, Fold | Cmake};
    case Lang::Gherkin:
        return {"#", nullptr, nullptr, kGherkin, Triple | Marks | Gherkin};
    default:
        return {};
    }
}

// Data and document formats: JSON keys, TOML, and roff requests.
Rule dataRule(Lang lang)
{
    switch (lang) {
    case Lang::Json:
        return {nullptr, nullptr, nullptr, kJson, Json};
    case Lang::Toml:
        return {"#", nullptr, nullptr, kToml, Toml};
    case Lang::Man:
        return {".\"", nullptr, nullptr, nullptr, Man};
    case Lang::Desktop:
        return {"#", nullptr, nullptr, nullptr, Desktop};
    case Lang::GemLock:
        return {"#", nullptr, nullptr, kLock, Marks | GemLock};
    case Lang::GitIgnore:
        return {"#", nullptr, nullptr, nullptr, GitIgnore};
    case Lang::CodeOwners:
        return {"#", nullptr, nullptr, nullptr, CodeOwners};
    case Lang::Alloy:
        return {"//", "/*", "*/", kAlloy, 0};
    case Lang::Scm:
        return {";", nullptr, nullptr, nullptr, Scm};
    case Lang::Pbxproj:
        return {"//", "/*", "*/", kPbx, Pbx};
    case Lang::Strings:
        return {"//", "/*", "*/", nullptr, Strings};
    default:
        return {};
    }
}

Rule systemRule(Lang lang)
{
    switch (lang) {
    case Lang::Cpp:
        return {"//", "/*", "*/", kCpp, Preproc | Caps};
    case Lang::Rust:
        return {"//", "/*", "*/", kRust, Caps};
    case Lang::Go:
        return {"//", "/*", "*/", kGo, Caps};
    case Lang::Java:
        return {"//", "/*", "*/", kJava, Caps};
    case Lang::Kotlin:
        return {"//", "/*", "*/", kKotlin, Caps};
    case Lang::Swift:
        return {"//", "/*", "*/", kSwift, Caps};
    case Lang::Css:
        return {"//", "/*", "*/", kCss, Css};
    case Lang::Html:
        return {nullptr, "<!--", "-->", nullptr, Html};
    case Lang::Erb:
        return {nullptr, "<!--", "-->", kRuby, Html | Erb | RubyId | Marks | Caps | Regex};
    case Lang::Slim:
        return {nullptr, nullptr, nullptr, kRuby, Slim | RubyId | Marks | Caps | Regex};
    case Lang::Sql:
        return {"--", "/*", "*/", kSql, Fold};
    case Lang::Markdown:
        return {nullptr, nullptr, nullptr, nullptr, Md};
    default:
        return {};
    }
}

bool active(const Rule &rule)
{
    return rule.line || rule.open || rule.words || rule.flags != 0;
}

bool scriptFile(const QString &named)
{
    return named == QLatin1String("dockerfile") || named.startsWith(QLatin1String("dockerfile."))
        || named == QLatin1String("makefile") || named.startsWith(QLatin1String("makefile."));
}

Lang fileLang(const QString &named)
{
    if (named == QLatin1String("cmakelists.txt"))
        return Lang::Cmake;
    if (named == QLatin1String("cargo.lock"))
        return Lang::Toml;
    if (named == QLatin1String("package.resolved"))
        return Lang::Json;
    if (named == QLatin1String("gemfile.lock"))
        return Lang::GemLock;
    if (named == QLatin1String("codeowners"))
        return Lang::CodeOwners;
    return scriptFile(named) ? Lang::Shell : Lang::None;
}

} // namespace

Lang langFor(const QString &path)
{
    const QString base = baseName(path);
    // A CMake template such as Info.plist.in colors as the file it becomes.
    const QString named = base.endsWith(QLatin1String(".in")) ? base.chopped(3) : base;
    const QString ext = extOf(named);
    for (const Ext &item : kExts) {
        if (ext == QLatin1String(item.ext))
            return item.lang;
    }
    if (const Lang lang = fileLang(named); lang != Lang::None)
        return lang;
    // Man page sections: rrubocop.1, intro.3, setup.8.
    if (ext.size() == 1 && ext.at(0).isDigit())
        return Lang::Man;
    return envFile(named) ? Lang::Env : Lang::None;
}

Rule ruleFor(Lang lang)
{
    const Rule script = scriptRule(lang);
    if (active(script))
        return script;
    const Rule data = dataRule(lang);
    if (active(data))
        return data;
    return systemRule(lang);
}

QString sidePath(const FileDiff &file, bool left)
{
    const QString path = left ? file.oldPath : file.newPath;
    if (path.isEmpty() || path == QLatin1String("/dev/null"))
        return file.path();
    return path;
}

void colorPath(FileDiff *file, bool left)
{
    Lang lang = langFor(sidePath(*file, left));
    if (lang == Lang::None && shellContent(*file, left))
        lang = Lang::Shell;
    if (lang == Lang::None && envContent(*file, left))
        lang = Lang::Env;
    const Rule rule = ruleFor(lang);
    if (active(rule))
        colorSide(file, left, rule);
}

void highlightFile(FileDiff *file)
{
    if (!file || file->colored)
        return;
    file->colored = true;
    if (file->binary)
        return;
    colorPath(file, true);
    colorPath(file, false);
}

void highlightDoc(DiffDoc *doc)
{
    for (FileDiff &file : doc->files)
        highlightFile(&file);
}
