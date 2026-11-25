#pragma once

#include <string>
#include <vector>

#include <nexus/system/rpm_source.hpp>

namespace nexus::system {

struct SkippedRepository {
    std::string path;
    std::string reason;
};

struct RpmRepositoryResult {
    std::vector<Component> components;
    std::vector<RpmGap> gaps;

    std::vector<std::string> repositoriesRead;
    std::vector<SkippedRepository> skipped;

    std::size_t packagesRead = 0;

    // A package present in more than one repository is not two
    // packages. The newest wins, the same way dnf resolves it, and
    // the rest are counted rather than silently discarded.
    std::size_t versionsSuperseded = 0;
    std::size_t sonameRequirements = 0;
    std::size_t fileRequirements = 0;
};

// Find the primary metadata file named by a repomd.xml.
//
// repomd lists several kinds, including "primary_db" -- a SQLite dump
// of the same data. Matching on a prefix would pick the wrong one, so
// the type is compared exactly.
//
// Returns the href as written, or an empty string when there is no
// primary entry.
std::string findPrimaryHref(const std::string& repomd);

// 0.2.12, the Acer (25 Nov 2026): on a fresh install `nexus setup`
// said "nothing available provides this" for git, make, cmake and 15
// more. dnf's cache held the list of `updates` but not of `fedora`,
// and Nexus took the lists it found for every repository there is.
// These three answer "which enabled repository's list is not here?".

// The repository id a dnf5 cache folder belongs to: dnf5 names it
// "<id>-<16 hex digits>" (fedora-cff72538bc9825a4, checked in a
// fedora:44 container). A name without that ending is returned whole.
std::string repositoryIdOfCacheFolder(const std::string& folder);

struct EnabledRepositories {
    std::vector<std::string> ids;
    std::string error;   // empty when dnf's answer was read
};

// Read `dnf repo list --enabled --json` (dnf5): an array of objects
// with "id" and "is_enabled". Only enabled ones are kept, in order.
EnabledRepositories parseEnabledRepositories(const std::string& json);

// The enabled repositories none of whose cache folders was read,
// in the order dnf listed them. `foldersRead` is
// RpmRepositoryResult::repositoriesRead.
std::vector<std::string> repositoriesWithoutList(
    const std::vector<std::string>& enabled,
    const std::vector<std::string>& foldersRead);

// Read every repository under a cache directory.
//
// Strictly read-only: it reads what dnf already downloaded and never
// contacts the network.
class RpmRepository {
public:
    explicit RpmRepository(
        std::string cacheDirectory = "/var/cache/libdnf5"
    );

    RpmRepositoryResult load() const;

    const std::string& cacheDirectory() const;

private:
    std::string cacheDirectory_;
};

}
