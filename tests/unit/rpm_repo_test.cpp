#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>

#include <nexus/system/compression.hpp>
#include <nexus/system/rpm_repo.hpp>

using nexus::system::decompressCommand;
using nexus::system::decompressTool;
using nexus::system::findPrimaryHref;
using nexus::system::readPossiblyCompressed;
using nexus::system::RpmRepository;

namespace {

// A throwaway dnf-style cache directory.
class FakeCache {
public:
    FakeCache() {
        root_ = std::filesystem::temp_directory_path() /
                ("nexus-rpm-" + std::to_string(::getpid()) + "-" +
                 std::to_string(counter_++));

        std::filesystem::create_directories(root_);
    }

    ~FakeCache() {
        std::error_code error;
        std::filesystem::remove_all(root_, error);
    }

    void repository(
        const std::string& name,
        const std::string& repomd,
        const std::string& primaryName,
        const std::string& primary
    ) {
        const auto data = root_ / name / "repodata";

        std::filesystem::create_directories(data);

        write(data / "repomd.xml", repomd);

        if (!primaryName.empty()) {
            write(data / primaryName, primary);
        }
    }

    std::string path() const {
        return root_.string();
    }

private:
    static void write(
        const std::filesystem::path& file,
        const std::string& text
    ) {
        std::ofstream out(file);
        out << text;
    }

    std::filesystem::path root_;
    static int counter_;
};

int FakeCache::counter_ = 0;

std::string repomdFor(const std::string& primaryName) {
    return
        "<repomd>"
        "<revision>1</revision>"
        "<data type=\"filelists\">"
        "<location href=\"repodata/x-filelists.xml.zst\"/>"
        "</data>"
        "<data type=\"primary\">"
        "<location href=\"repodata/" + primaryName + "\"/>"
        "</data>"
        "<data type=\"primary_db\">"
        "<location href=\"repodata/y-primary.sqlite.zst\"/>"
        "</data>"
        "</repomd>";
}

const char* kNewerPrimary =
    "<metadata>"
    "<package type=\"rpm\"><name>alpha</name><arch>x86_64</arch>"
    "<version epoch=\"0\" ver=\"2.0\" rel=\"1.fc42\"/>"
    "<format></format></package>"
    "</metadata>";

const char* kMultiArchPrimary =
    "<metadata>"
    "<package type=\"rpm\"><name>alpha</name><arch>x86_64</arch>"
    "<version epoch=\"0\" ver=\"1.0\" rel=\"1.fc42\"/>"
    "<format></format></package>"
    "<package type=\"rpm\"><name>alpha</name><arch>i686</arch>"
    "<version epoch=\"0\" ver=\"1.0\" rel=\"1.fc42\"/>"
    "<format></format></package>"
    "</metadata>";

const char* kPrimary =
    "<metadata>"
    "<package type=\"rpm\"><name>alpha</name><arch>x86_64</arch>"
    "<version epoch=\"0\" ver=\"1.0\" rel=\"1.fc42\"/>"
    "<format></format></package>"
    "</metadata>";

}

TEST(CompressionTest, PicksTheRightToolAndFlags) {
    EXPECT_EQ(decompressTool("a.zst"), "zstd");
    EXPECT_EQ(decompressTool("a.zck"), "unzck");
    EXPECT_EQ(decompressTool("a.lz4"), "lz4");
    EXPECT_EQ(decompressTool("a.gz"), "gzip");
    EXPECT_EQ(decompressTool("a.xml"), "");

    EXPECT_EQ(decompressCommand("a.zst"), "zstd -dc --long=31");
    EXPECT_EQ(decompressCommand("a.gz"), "gzip -dc");
    EXPECT_EQ(decompressCommand("a.xml"), "");
}

// zchunk takes -c where every other decompressor takes -dc. Fedora's
// large repositories are all .zck, so getting this wrong produces a
// reader that works on a six-package repository and fails on a
// seventy-thousand-package one.
TEST(CompressionTest, ZchunkUsesADifferentFlag) {
    EXPECT_EQ(decompressCommand("a.zck"), "unzck -c");
}

TEST(CompressionTest, ReadsAPlainFile) {
    const auto path = std::filesystem::temp_directory_path() /
                      ("nexus-plain-" + std::to_string(::getpid()));

    {
        std::ofstream out(path);
        out << "hello";
    }

    std::string contents;
    std::string reason;

    EXPECT_TRUE(readPossiblyCompressed(path.string(), contents, reason));
    EXPECT_EQ(contents, "hello");

    std::error_code error;
    std::filesystem::remove(path, error);
}

TEST(CompressionTest, ReportsAMissingFile) {
    std::string contents;
    std::string reason;

    EXPECT_FALSE(
        readPossiblyCompressed("/nonexistent/file", contents, reason));
    EXPECT_FALSE(reason.empty());
}

// repomd lists primary_db as well, a SQLite dump of the same content.
// Matching on a prefix would pick the wrong one.
TEST(RpmRepoTest, FindsPrimaryAndNotPrimaryDb) {
    EXPECT_EQ(
        findPrimaryHref(repomdFor("abc-primary.xml.zst")),
        "repodata/abc-primary.xml.zst"
    );
}

TEST(RpmRepoTest, ReportsNoPrimaryEntry) {
    EXPECT_TRUE(findPrimaryHref(
        "<repomd><data type=\"other\">"
        "<location href=\"repodata/o.xml\"/></data></repomd>"
    ).empty());
}

TEST(RpmRepoTest, ReadsARepository) {
    FakeCache cache;

    cache.repository(
        "fedora-abc", repomdFor("p-primary.xml"), "p-primary.xml",
        kPrimary
    );

    const auto result = RpmRepository(cache.path()).load();

    ASSERT_EQ(result.repositoriesRead.size(), 1u);
    ASSERT_EQ(result.components.size(), 1u);
    EXPECT_EQ(result.components[0].id(), "alpha");
    EXPECT_EQ(result.components[0].architecture(), "amd64");
    EXPECT_EQ(result.packagesRead, 1u);
    EXPECT_TRUE(result.skipped.empty());
}

TEST(RpmRepoTest, ReadsSeveralRepositories) {
    FakeCache cache;

    cache.repository("fedora", repomdFor("a-primary.xml"),
                     "a-primary.xml", kPrimary);
    cache.repository("updates", repomdFor("b-primary.xml"),
                     "b-primary.xml", kNewerPrimary);

    const auto result = RpmRepository(cache.path()).load();

    EXPECT_EQ(result.repositoriesRead.size(), 2u);

    // The same package in two repositories is one package, not two.
    ASSERT_EQ(result.components.size(), 1u);
    EXPECT_EQ(result.versionsSuperseded, 1u);
    EXPECT_EQ(result.components[0].version(), "2.0-1.fc42");
}

// Two architectures of one name are genuinely two packages, and must
// keep distinct ids.
TEST(RpmRepoTest, KeepsBothArchitecturesOfAName) {
    FakeCache cache;

    cache.repository("fedora", repomdFor("a-primary.xml"),
                     "a-primary.xml", kMultiArchPrimary);

    const auto result = RpmRepository(cache.path()).load();

    ASSERT_EQ(result.components.size(), 2u);
    EXPECT_NE(result.components[0].id(), result.components[1].id());
    EXPECT_EQ(result.versionsSuperseded, 0u);
}

TEST(RpmRepoTest, SkipsARepositoryWithoutPrimary) {
    FakeCache cache;

    cache.repository(
        "broken",
        "<repomd><data type=\"other\">"
        "<location href=\"repodata/o.xml\"/></data></repomd>",
        "", ""
    );

    const auto result = RpmRepository(cache.path()).load();

    EXPECT_TRUE(result.components.empty());
    ASSERT_EQ(result.skipped.size(), 1u);
    EXPECT_NE(
        result.skipped[0].reason.find("no primary"),
        std::string::npos
    );
}

TEST(RpmRepoTest, SkipsAMissingPrimaryFile) {
    FakeCache cache;

    cache.repository("gone", repomdFor("absent-primary.xml"), "", "");

    const auto result = RpmRepository(cache.path()).load();

    EXPECT_TRUE(result.components.empty());
    ASSERT_EQ(result.skipped.size(), 1u);
}

TEST(RpmRepoTest, ReportsAMissingCacheDirectory) {
    const auto result = RpmRepository("/nonexistent/cache").load();

    EXPECT_TRUE(result.components.empty());
    ASSERT_EQ(result.skipped.size(), 1u);
}

// zstd refuses a frame whose window exceeds its default limit, and
// Fedora's full primary.xml is compressed with a large one. Without
// --long it fails on every repository big enough to matter and works
// on the small ones, which is the worst way for a bug to behave.
TEST(CompressionTest, ZstdAllowsALargeWindow) {
    EXPECT_NE(
        decompressCommand("a.zst").find("--long"),
        std::string::npos
    );
}

// repomd.xml describes the published repository; the cache holds what
// dnf actually downloaded. For large repositories that is a zchunk
// file saved under a .zck name while repomd still names the .zst, so
// following the href alone finds nothing and every real repository is
// reported as broken.
TEST(RpmRepoTest, FallsBackToThePrimaryMetadataActuallyPresent) {
    FakeCache cache;

    // repomd names one file; a differently named one is on disk.
    cache.repository(
        "fedora",
        repomdFor("abc-primary.xml.zst"),
        "abc-primary.xml",
        kPrimary
    );

    const auto result = RpmRepository(cache.path()).load();

    ASSERT_EQ(result.repositoriesRead.size(), 1u);
    ASSERT_EQ(result.components.size(), 1u);
    EXPECT_TRUE(result.skipped.empty());
}

TEST(RpmRepoTest, IgnoresPrimaryDbWhenFallingBack) {
    FakeCache cache;

    cache.repository(
        "fedora",
        repomdFor("abc-primary.xml.zst"),
        "abc-primary_db.sqlite",
        "not xml at all"
    );

    const auto result = RpmRepository(cache.path()).load();

    EXPECT_TRUE(result.components.empty());
    ASSERT_EQ(result.skipped.size(), 1u);
}

// 0.2.12, the Acer (25 Nov 2026): which enabled repository's list is
// not in dnf's cache. dnf5 5.4.8's own answer, from a fedora:44
// container, offline, as an ordinary user.
namespace {
const char* kDnfRepoListJson = R"([
  {
    "id":"updates",
    "name":"Fedora 44 - x86_64 - Updates",
    "is_enabled":true
  },
  {
    "id":"fedora-cisco-openh264",
    "name":"Fedora 44 openh264 (From Cisco) - x86_64",
    "is_enabled":true
  },
  {
    "id":"fedora",
    "name":"Fedora 44 - x86_64",
    "is_enabled":true
  }
]
)";
}

TEST(RpmRepoTest, ACacheFolderNamesItsRepository) {
    using nexus::system::repositoryIdOfCacheFolder;
    // The folders dnf5 made in the container.
    EXPECT_EQ(repositoryIdOfCacheFolder("fedora-cff72538bc9825a4"), "fedora");
    EXPECT_EQ(repositoryIdOfCacheFolder("updates-3cc07c89a20302f2"), "updates");
    EXPECT_EQ(repositoryIdOfCacheFolder(
                  "fedora-cisco-openh264-d770e872c130a03f"),
              "fedora-cisco-openh264");
    // Not dnf5's ending: the name is the id.
    EXPECT_EQ(repositoryIdOfCacheFolder("fedora-abc"), "fedora-abc");
    EXPECT_EQ(repositoryIdOfCacheFolder("fedora-CFF72538BC9825A4"),
              "fedora-CFF72538BC9825A4");
    EXPECT_EQ(repositoryIdOfCacheFolder("-cff72538bc9825a4"),
              "-cff72538bc9825a4");
}

TEST(RpmRepoTest, DnfsListOfEnabledRepositoriesIsRead) {
    const auto read =
        nexus::system::parseEnabledRepositories(kDnfRepoListJson);
    ASSERT_TRUE(read.error.empty()) << read.error;
    EXPECT_EQ(read.ids, (std::vector<std::string>{
                            "updates", "fedora-cisco-openh264", "fedora"}));

    const auto off = nexus::system::parseEnabledRepositories(
        R"([{"id":"a","is_enabled":false},{"id":"b"}])");
    EXPECT_EQ(off.ids, (std::vector<std::string>{"b"}));

    EXPECT_FALSE(nexus::system::parseEnabledRepositories("").error.empty());
    EXPECT_FALSE(nexus::system::parseEnabledRepositories("{}").error.empty());
}

// What the Acer had: `updates` in the cache, `fedora` not. Before
// 0.2.12 nothing asked, and every package only in `fedora` was
// "nothing available provides this".
TEST(RpmRepoTest, AnEnabledRepositoryWithoutAListInTheCacheIsNamed) {
    FakeCache cache;
    cache.repository("updates-3cc07c89a20302f2",
                     repomdFor("p-primary.xml"), "p-primary.xml", kPrimary);
    // A folder with no repomd.xml (a download that never finished)
    // is not a list.
    std::filesystem::create_directories(
        std::filesystem::path(cache.path()) / "fedora-cff72538bc9825a4" /
        "repodata");

    const auto loaded = RpmRepository(cache.path()).load();
    const auto enabled =
        nexus::system::parseEnabledRepositories(kDnfRepoListJson);

    EXPECT_EQ(nexus::system::repositoriesWithoutList(
                  enabled.ids, loaded.repositoriesRead),
              (std::vector<std::string>{"fedora-cisco-openh264", "fedora"}));

    cache.repository("fedora-cff72538bc9825a4",
                     repomdFor("p-primary.xml"), "p-primary.xml", kPrimary);
    cache.repository("fedora-cisco-openh264-d770e872c130a03f",
                     repomdFor("p-primary.xml"), "p-primary.xml", kPrimary);
    const auto all = RpmRepository(cache.path()).load();
    EXPECT_TRUE(nexus::system::repositoriesWithoutList(
                    enabled.ids, all.repositoriesRead).empty());
}
