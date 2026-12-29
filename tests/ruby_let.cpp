// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangDef.hpp"
#include "RubyDetail.hpp"

#include <QTemporaryDir>

void groupCheck(bool ok, const char *text, int line);
LangDef groupLookup(const QString &root, const char *path, int line, int column, const char *name);
bool groupPut(const QString &root, const char *rel, const QString &text);
int groupColumn(const char *line, const char *part);

#define CHECK(cond) groupCheck(static_cast<bool>(cond), #cond, __LINE__)

namespace {

const char *kSpec = "RSpec.describe 'items' do\n"
                    "  let!(:older) do\n"
                    "    create(:item, id: 1)\n"
                    "  end\n"
                    "\n"
                    "  let(:request_params) { { start_id: older.id } }\n"
                    "\n"
                    "  it 'filters' do\n"
                    "    expect(older.id).to eq(1)\n"
                    "    request(:get, '/items', request_params)\n"
                    "  end\n"
                    "end\n";

const char *kSupport = "RSpec.shared_context 'shared items' do\n"
                       "  let(:other_item) { create(:item, id: 2) }\n"
                       "end\n"
                       "\n"
                       "shared_examples :item do\n"
                       "  it { 1 }\n"
                       "end\n"
                       "\n"
                       "let(:item) { 2 }\n";

const char *kUse = "  include_context 'shared items'\n"
                   "  include_examples :item\n"
                   "  it { expect(other_item.id).to eq(2) }\n";

bool letName(const char *text, const char *want)
{
    QString name;
    return rubyLet(QLatin1String(text), &name) && name == QLatin1String(want);
}

LangDef look(const QString &root, const char *path, int line, const char *row, const char *name)
{
    return groupLookup(root, path, line, groupColumn(row, name), name);
}

void checkParse()
{
    CHECK(letName("let!(:older) do", "older"));
    CHECK(letName("  let(:request_params) { { a: 1 } }", "request_params"));
    CHECK(letName("let 'quoted' do", "quoted"));
    CHECK(!letName("letter(:x) do", "x"));
    CHECK(rubyLetStart(QStringLiteral("let!(:older) do")));
    CHECK(rubyNamedStart(QStringLiteral("let(:request_params) { 1 }")));
}

void checkBang(const QString &root)
{
    const LangDef def = look(root, "spec/items_spec.rb", 9, "    expect(older.id).to eq(1)", "older");
    CHECK(def.path == QLatin1String("spec/items_spec.rb") && def.line == 2);
    CHECK(def.signature.contains(QLatin1String("let!(:older)")));
    CHECK(def.body.contains(QLatin1String("create(:item,")));
    CHECK(!look(root, "spec/items_spec.rb", 2, "  let!(:older) do", "older").found());
}

void checkParams(const QString &root)
{
    const LangDef def =
        look(root, "spec/items_spec.rb", 10, "    request(:get, '/items', request_params)", "request_params");
    CHECK(def.path == QLatin1String("spec/items_spec.rb") && def.line == 6);
    CHECK(def.signature.contains(QLatin1String("let(:request_params)")));
    CHECK(def.body.isEmpty());
}

void checkShared(const QString &root)
{
    const LangDef def =
        look(root, "spec/api/use_spec.rb", 3, "  it { expect(other_item.id).to eq(2) }", "other_item");
    CHECK(def.path == QLatin1String("spec/support/items.rb") && def.line == 2);
    CHECK(def.signature.contains(QLatin1String("let(:other_item)")));
}

void checkNotLet(const QString &root)
{
    const char *row = "  include_examples :item";
    const LangDef def = look(root, "spec/api/use_spec.rb", 2, row, "item");
    CHECK(def.signature.contains(QLatin1String("shared_examples :item")));
    CHECK(!def.signature.contains(QLatin1String("let(:item)")));
}

bool warmLets(const QString &root)
{
    return groupPut(root, "spec/items_spec.rb", QString::fromLatin1(kSpec))
        && groupPut(root, "spec/support/items.rb", QString::fromLatin1(kSupport))
        && groupPut(root, "spec/api/use_spec.rb", QString::fromLatin1(kUse));
}

const char *kFind = "class Products::Find\n"
                    "  BATCH_SIZE = 100\n"
                    "  def self.model = 1\n"
                    "end\n";

const char *kFindSpec = "RSpec.describe Products::Find do\n"
                        "  describe '#call' do\n"
                        "    it 'batches' do\n"
                        "      expect(described_class::BATCH_SIZE).to eq(100)\n"
                        "      expect(described_class.model).to eq(1)\n"
                        "    end\n"
                        "  end\n"
                        "end\n";

void checkDescribedConst(const QString &root)
{
    const LangDef batch =
        look(root, "spec/services/find_spec.rb", 4, "      expect(described_class::BATCH_SIZE).to eq(100)",
             "described_class::BATCH_SIZE");
    CHECK(batch.path == QLatin1String("app/services/find.rb") && batch.line == 2);
    CHECK(batch.signature.contains(QLatin1String("BATCH_SIZE = 100")));
}

void checkDescribedClass(const QString &root)
{
    const LangDef klass =
        look(root, "spec/services/find_spec.rb", 4, "      expect(described_class::BATCH_SIZE).to eq(100)",
             "described_class");
    CHECK(klass.path == QLatin1String("app/services/find.rb") && klass.line == 1);
}

void checkDescribedCall(const QString &root)
{
    const LangDef model =
        lookupDef(defSpot(root, QLatin1String("spec/services/find_spec.rb"), 5, 0, QLatin1String("model"),
                          QLatin1String("described_class")));
    CHECK(model.path == QLatin1String("app/services/find.rb") && model.line == 3);
    CHECK(rubyDescribeSeek(root, QLatin1String("spec/services/find_spec.rb"), 4,
                           QLatin1String("described_class::BATCH_SIZE"))
          == QLatin1String("Products::Find::BATCH_SIZE"));
}

bool warmDescribed(const QString &root)
{
    return groupPut(root, "app/services/find.rb", QString::fromLatin1(kFind))
        && groupPut(root, "spec/services/find_spec.rb", QString::fromLatin1(kFindSpec));
}

void checkLets(const QString &root)
{
    checkBang(root);
    checkParams(root);
    checkShared(root);
    checkNotLet(root);
    checkDescribedConst(root);
    checkDescribedClass(root);
    checkDescribedCall(root);
}

} // namespace

void rubyLetTests()
{
    checkParse();
    QTemporaryDir dir;
    CHECK(dir.isValid() && warmLets(dir.path()) && warmDescribed(dir.path()));
    warmLang(dir.path());
    checkLets(dir.path());
}
