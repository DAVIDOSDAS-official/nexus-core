#pragma once

#include <optional>
#include <string>
#include <vector>

namespace nexus::system {

// `nexus rollback` and `nexus rebase` (0.1.73): going back, or to
// another build or edition, with a warning before anything is lost.
//
// The pure part: reading `ostree admin status`, and taking an image
// reference apart and putting it back together. Running rpm-ostree,
// and walking /etc, is the CLI's.

// One line of `ostree admin status`:
//   * default 03cba7...b575.0
//     default 5f4523...2764.0 (rollback)
struct OstreeDeployment {
    bool booted = false;
    std::string stateroot;   // "default"
    std::string id;          // "<checksum>.<serial>"
    std::string flag;        // "", "rollback", "staged", "pending"
};
std::vector<OstreeDeployment> parseOstreeAdminStatus(const std::string& text);

// ostree-image-signed:docker://ghcr.io/davidosdas-official/nexus-core:kde
// ostree-image-signed:docker://ghcr.io/davidosdas-official/nexus-core@sha256:...
struct ImageRef {
    std::string transport;   // "ostree-image-signed:docker://"
    std::string repository;  // "ghcr.io/davidosdas-official/nexus-core"
    std::string tag;         // "kde" (empty when pinned to a digest)
    std::string digest;      // "sha256:..." (empty when following a tag)
};
std::optional<ImageRef> parseImageRef(const std::string& text);
std::string imageRefString(const ImageRef& ref);

// The transport a Nexus image should be followed with: signature-checked
// (ostree-image-signed:docker://) for anything under
// ghcr.io/davidosdas-official/, unchanged for anything else (0.1.84,
// outside review: rebasing kept an unverified transport as it was, so
// a machine installed before signing could not be moved to it).
std::string transportFor(const ImageRef& ref);

// sha256: and 64 lowercase hex characters.
bool validDigest(const std::string& digest);

// The edition a Nexus image follows ("kde", "minimal"), from its tag;
// empty when pinned to a digest or not a Nexus image.
std::string editionOf(const ImageRef& ref);

// Is this origin an image built on this machine, which has nowhere to
// update from? True when the image's registry is `localhost`, whatever
// the transport in front of it (ostree-unverified-registry:,
// ostree-unverified-image:containers-storage:, docker://, ...).
bool isLocalImageOrigin(const std::string& origin);

// `nexus doctor`'s "nowhere to update from" (0.2.35, the Asus, 16 Dec):
// decided by the booted deployment's origin, the one `nexus rebase` and
// `nexus update` read. Doctor used to search the whole status text for
// "localhost/", so a machine installed from a local ISO and then moved
// to ghcr.io with rpm-ostree rebase was still called local: its older
// deployment, kept for rollback, names the local image.
// statusText is used only when the booted origin could not be read
// (bootedOrigin empty), as before.
bool followsLocalImage(const std::string& bootedOrigin, const std::string& statusText);

}  // namespace nexus::system
