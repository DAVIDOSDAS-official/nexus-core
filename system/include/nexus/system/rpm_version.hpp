#pragma once

#include <string>

namespace nexus::system {

// An RPM version: [epoch:]version[-release]
//
// The shape looks like Debian's and the rules are not. Keeping them in
// separate types stops one algorithm being quietly used for the other,
// which would be wrong in ways that only show up on odd versions.
struct RpmVersion {
    unsigned long epoch = 0;
    std::string version;
    std::string release;
};

RpmVersion parseRpmVersion(const std::string& text);

std::string toString(const RpmVersion& version);

// Compare one version segment, following rpm's rpmvercmp.
//
// The rules, and how they differ from dpkg:
//   - separators (anything not alphanumeric, ~ or ^) are skipped
//     entirely rather than compared
//   - runs of digits compare numerically, runs of letters compare
//     alphabetically, and a digit run always outranks a letter run
//   - '~' sorts before everything, including the end of the string,
//     so 1.0~rc1 < 1.0                       (same as dpkg)
//   - '^' sorts after the end of the string but before anything else,
//     so 1.0 < 1.0^ < 1.0.1                  (dpkg has no equivalent)
int compareRpmSegments(const std::string& left, const std::string& right);

// Compare a provided version against a constraint, at the precision
// the constraint was written in.
//
// This is the rule that makes rpm dependencies work at all. Fedora's
// inter-subpackage requirements say "= 6.10.2" while the package
// provides "6.10.2-1.fc42", and rpm considers that satisfied: a
// constraint that names no release matches any release.
//
// Epoch is not like release: a constraint that names no epoch means
// epoch 0, and the provided epoch is still compared, so 2:1.0 meets
// ">= 1.1" and does not meet "= 1.0" (rpm 6.1 and dnf5, Fedora 45,
// 0.2.27; it used to ignore the epoch).
//
// Comparing the strings whole instead makes almost every desktop
// package in Fedora unsatisfiable, which is exactly what it did.
int compareRpmConstraint(
    const std::string& provided,
    const std::string& required
);

// Compare complete versions: epoch first, then version, then release.
int compareRpmVersions(const RpmVersion& left, const RpmVersion& right);
int compareRpmVersions(
    const std::string& left,
    const std::string& right
);

}
