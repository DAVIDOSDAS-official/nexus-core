#include <nexus/solver.hpp>

#include <algorithm>
#include <functional>
#include <utility>
#include <map>
#include <optional>
#include <set>
#include <utility>

namespace nexus {

namespace {

// The same shape as the solver's Pending, declared where the state
// can hold it.
struct PendingWork {
    Requirement requirement;
    std::string architecture;
    std::optional<Source> scope;

    // How many open choices led here. 0 means every solution needs
    // this, so if it fails nothing else can help (0.2.46).
    std::size_t choices = 0;
};

// The choice made for a requirement, if somebody made one.
//
// A choice is keyed by the capability that was asked for. Aliases turn
// "term" into "term | konsole | kitty", and the packages then come in
// on their own names, so looking under the matching alternative alone
// missed it: --require was ignored without a word (0.2.46, outside
// review). The requirement still carries the original name.
struct Choice {
    std::string capability;
    std::string component;
};

std::vector<Choice> choicesFor(
    const std::map<std::string, std::string>& chosen,
    const Requirement& requirement
) {
    std::vector<Choice> found;

    for (const Constraint& option : requirement.alternatives) {
        const auto entry = chosen.find(option.capability);

        if (entry != chosen.end()) {
            found.push_back(Choice{entry->first, entry->second});
        }
    }

    return found;
}

// By id or by name (0.2.20): a package built for two architectures has
// the id "name:arch", and a person or a profile names the package.
// intel-media-driver (x86_64 and i686 in RPM Fusion) was "applied for
// this machine" and never chosen.
bool answersTo(const Component& component, const std::string& wanted) {
    return component.id() == wanted || component.name() == wanted;
}

const Choice* choiceMetBy(
    const std::vector<Choice>& choices,
    const Component& component
) {
    for (const Choice& choice : choices) {
        if (answersTo(component, choice.component)) {
            return &choice;
        }
    }

    return nullptr;
}

struct SearchState {
    // The pending work list lives here, not in the recursion.
    //
    // It used to be passed by value, so every recursive call copied a
    // vector that can hold thousands of entries. On a large system
    // that is megabytes per stack frame, and the search overflows the
    // stack long before it runs out of options.
    std::vector<PendingWork> queue;

    // Tracked by index rather than id. Identity is the source's
    // business; the solver must not silently merge two distinct
    // components that happen to share a name.
    std::vector<std::size_t> selected;
    std::set<std::size_t> selectedIndices;

    // For each selected component, how many open choices led to it.
    std::map<std::size_t, std::size_t> choicesBehind;

    // Indexes over what is currently selected, so that satisfaction
    // and conflict checks cost the size of the answer rather than the
    // size of the selection.
    //
    // Without these, every candidate evaluation walked every selected
    // component -- and the conflict check copied them all. On a
    // system with thousands of packages that is quadratic in the
    // worst place possible.
    std::map<std::string, std::vector<std::size_t>> provided;
    std::map<
        std::string,
        std::vector<std::pair<std::size_t, const Constraint*>>
    > declaredConflicts;
    std::vector<SolverStep> steps;
    std::size_t decisions = 0;
    std::size_t backtracks = 0;
};

}

Solver::Solver(
    std::vector<Component> components,
    ConflictDetector detector
)
    : components_(std::move(components)),
      detector_(std::move(detector)) {
    buildIndex();
}

void Solver::buildIndex() {
    for (std::size_t index = 0; index < components_.size(); ++index) {
        const Component& component = components_[index];

        // A component is reachable by its id, its name, and every
        // capability it provides -- and those overlap, since a
        // package normally provides its own name. Inserting the same
        // index twice under one key would make a single provider look
        // like a choice between two.
        const auto add = [&](const std::string& key) {
            std::vector<std::size_t>& entries = byCapability_[key];

            if (!entries.empty() && entries.back() == index) {
                return;
            }

            entries.push_back(index);
        };

        add(component.id());
        add(component.name());

        for (const Capability& capability :
             component.providedCapabilities()) {

            add(capability.name());
        }
    }
}

std::size_t Solver::componentCount() const {
    return components_.size();
}

void Solver::setDecisionLimit(std::size_t limit) {
    decisionLimit_ = limit;
}

SolverResult Solver::solve(const SolverRequest& request) const {
    SearchState state;

    std::string blockedOn;
    std::size_t blockedChoices = 0;
    bool limitHit = false;

    // Remember what stopped the search: the failure with the fewest
    // choices behind it, and of those the first. The very first failure
    // was kept before, also when the search got past it by choosing
    // something else, so people were told to fix the wrong package
    // (0.2.46, outside review).
    const auto block = [&](const std::string& what, std::size_t choices) {
        if (blockedOn.empty() || choices < blockedChoices) {
            blockedOn = what;
            blockedChoices = choices;
        }
    };

    // What a collision is, and the choices behind the other side.
    struct Collision {
        std::string what;
        std::size_t choices = 0;
    };

    // Every name a component answers to.
    const auto namesOf =
        [this](std::size_t position) -> std::vector<std::string> {
            const Component& component = components_[position];

            std::vector<std::string> names;

            names.push_back(component.id());

            if (component.name() != component.id()) {
                names.push_back(component.name());
            }

            for (const Capability& capability :
                 component.providedCapabilities()) {

                names.push_back(capability.name());
            }

            return names;
        };

    const auto indexSelection = [&](std::size_t position) {
        for (const std::string& name : namesOf(position)) {
            state.provided[name].push_back(position);
        }

        for (const Constraint& conflict :
             components_[position].conflicts()) {

            state.declaredConflicts[conflict.capability].push_back(
                {position, &conflict}
            );
        }
    };

    const auto unindexSelection = [&](std::size_t position) {
        for (const std::string& name : namesOf(position)) {
            std::vector<std::size_t>& entries = state.provided[name];

            entries.erase(
                std::remove(entries.begin(), entries.end(), position),
                entries.end()
            );
        }

        for (const Constraint& conflict :
             components_[position].conflicts()) {

            auto& entries = state.declaredConflicts[conflict.capability];

            entries.erase(
                std::remove_if(
                    entries.begin(),
                    entries.end(),
                    [position](const auto& entry) {
                        return entry.first == position;
                    }
                ),
                entries.end()
            );
        }
    };

    // Is this requirement already met by something we have chosen?
    const auto alreadySatisfied =
        [&](const Requirement& requirement,
            const std::string& arch,
            const std::optional<Source>& scope) -> bool {
            for (const Constraint& option : requirement.alternatives) {
                const auto entry =
                    state.provided.find(option.capability);

                if (entry == state.provided.end()) {
                    continue;
                }

                for (std::size_t position : entry->second) {
                    if (scope.has_value() &&
                        components_[position].source() != *scope &&
                        components_[position].source() !=
                            Source::Detected) {
                        continue;
                    }

                    if (detector_.matches(
                            components_[position], option, arch)) {
                        return true;
                    }
                }
            }

            return false;
        };

    // Two builds of a Multi-Arch: same package must be at exactly the
    // same version to coexist.
    //
    // They share files -- documentation, translations, anything in
    // /usr/share is byte-identical between builds, which is what lets
    // both own the same paths. Different versions would ship different
    // content for one path, so dpkg refuses rather than letting one
    // silently overwrite the other.
    //
    // Without this, two builds resolve independently, each is
    // satisfiable, and together they are impossible. That produced a
    // thirteen-component Steam plan that apt refused outright.
    const auto lockstepBreach =
        [&](const Component& candidate) -> Collision {
            if (candidate.multiArch() != MultiArch::Same) {
                return {};
            }

            for (std::size_t position : state.selected) {
                const Component& chosen = components_[position];

                if (chosen.name() != candidate.name()) {
                    continue;
                }

                if (chosen.multiArch() != MultiArch::Same) {
                    continue;
                }

                if (chosen.version() == candidate.version()) {
                    continue;
                }

                return {candidate.id() + " is " + candidate.version() +
                            " but " + chosen.id() + " is " +
                            chosen.version() + ". Multi-Arch: same builds "
                            "share files and must be the same version.",
                        state.choicesBehind[position]};
            }

            return {};
        };

    // Would choosing this collide with anything already chosen, in
    // either direction? Looked up by name rather than scanned.
    const auto collidesWithSelection =
        [&](const Component& candidate) -> Collision {
            for (const Constraint& conflict : candidate.conflicts()) {
                const auto entry =
                    state.provided.find(conflict.capability);

                if (entry == state.provided.end()) {
                    continue;
                }

                for (std::size_t position : entry->second) {
                    if (components_[position].name() ==
                        candidate.name()) {
                        continue;
                    }

                    if (detector_.matches(
                            components_[position], conflict)) {

                        return {candidate.id() + " conflicts with " +
                                    toString(conflict) +
                                    ", satisfied by " +
                                    components_[position].id() + ".",
                                state.choicesBehind[position]};
                    }
                }
            }

            std::vector<std::string> candidateNames;

            candidateNames.push_back(candidate.id());
            candidateNames.push_back(candidate.name());

            for (const Capability& capability :
                 candidate.providedCapabilities()) {

                candidateNames.push_back(capability.name());
            }

            for (const std::string& name : candidateNames) {
                const auto entry = state.declaredConflicts.find(name);

                if (entry == state.declaredConflicts.end()) {
                    continue;
                }

                for (const auto& [position, conflict] : entry->second) {
                    if (components_[position].name() ==
                        candidate.name()) {
                        continue;
                    }

                    if (detector_.matches(candidate, *conflict)) {
                        return {components_[position].id() +
                                    " conflicts with " +
                                    toString(*conflict) +
                                    ", satisfied by " +
                                    candidate.id() + ".",
                                state.choicesBehind[position]};
                    }
                }
            }

            return {};
        };

    // Recursive backtracking search over a work list of requirements.
    // Each pending item carries the architecture of the component
    // that asked for it, because "libfoo" from an amd64 package means
    // libfoo:amd64 unless the provider is marked foreign.
    // A requirement, the architecture that asked for it, and the
    // source it must be satisfied from.
    //
    // Scope is the one that matters here. Components from an isolated
    // source do not share a root filesystem with the base system, so
    // an Arch package's dependency cannot be met by a Debian package
    // that happens to share a name. Without this the universe is one
    // flat namespace and an Arch kdenlive reports itself satisfied by
    // 654 Debian components.
    //
    // It propagates the same way architecture does: whatever is
    // selected sets the scope for what it needs.
    struct Pending {
        Requirement requirement;
        std::string architecture;
        std::optional<Source> scope;
    };

    // The recursion carries only a position in the shared queue.
    struct Candidate {
        std::size_t position;
        const Component* component;
        const Constraint* option;
        std::size_t rank;
    };

    // Build and order every component that could satisfy one
    // requirement. Leaves candidates empty, and sets blockedOn, when
    // nothing can.
    const auto gather =
        [&](const Requirement& requirement,
            const std::string& requesterArchitecture,
            const std::optional<Source>& scope,
            std::size_t choices,
            std::vector<Candidate>& candidates) {

            for (std::size_t index = 0;
                 index < requirement.alternatives.size();
                 ++index) {

                const Constraint& option =
                    requirement.alternatives[index];

                const auto entry =
                    byCapability_.find(option.capability);

                if (entry == byCapability_.end()) {
                    continue;
                }

                for (std::size_t position : entry->second) {
                    const Component& component = components_[position];

                    // Detected components describe the machine and
                    // belong to no source, so they satisfy anything.
                    if (scope.has_value() &&
                        component.source() != *scope &&
                        component.source() != Source::Detected) {
                        continue;
                    }

                    if (!detector_.matches(
                            component,
                            option,
                            requesterArchitecture)) {
                        continue;
                    }

                    candidates.push_back(Candidate{
                        position,
                        &component,
                        &option,
                        index
                    });
                }
            }

            if (candidates.empty()) {
                block(toString(requirement), choices);

                return;
            }

            // A hard requirement removes every other candidate; a
            // preference only reorders them. This is what keeps an
            // explicit choice from being silently replaced.
            const std::vector<Choice> pinned =
                choicesFor(request.required, requirement);

            if (!pinned.empty()) {
                std::vector<Candidate> filtered;

                for (const Candidate& candidate : candidates) {
                    if (choiceMetBy(pinned, *candidate.component)) {
                        filtered.push_back(candidate);
                    }
                }

                if (filtered.empty()) {
                    block(pinned.front().component + " (required for " +
                              pinned.front().capability + ")",
                          choices);
                }

                candidates = filtered;
            }

            const std::vector<Choice> preferred =
                choicesFor(request.preferred, requirement);

            std::stable_sort(
                candidates.begin(),
                candidates.end(),
                [&](const Candidate& left, const Candidate& right) {
                    const auto liked = [&](const Component& component) {
                        return request.preferredComponents.count(component.id()) > 0 ||
                               request.preferredComponents.count(component.name()) > 0;
                    };

                    const bool leftWins =
                        choiceMetBy(preferred, *left.component) ||
                        liked(*left.component);

                    const bool rightWins =
                        choiceMetBy(preferred, *right.component) ||
                        liked(*right.component);

                    if (leftWins != rightWins) {
                        return leftWins;
                    }

                    // A named source outranks the order of
                    // alternatives: asking for the Flatpak is a
                    // choice, and alias order is only a default.
                    if (!request.preferredSources.empty()) {
                        const auto rankOf =
                            [&request](Source source) {
                                for (std::size_t index = 0;
                                     index <
                                         request.preferredSources.size();
                                     ++index) {

                                    if (request.preferredSources[index] ==
                                        source) {
                                        return index;
                                    }
                                }

                                return request.preferredSources.size();
                            };

                        const std::size_t leftRank =
                            rankOf(left.component->source());
                        const std::size_t rightRank =
                            rankOf(right.component->source());

                        if (leftRank != rightRank) {
                            return leftRank < rightRank;
                        }
                    }

                    // The order of alternatives is the packager's
                    // stated preference and outranks everything below.
                    if (left.rank != right.rank) {
                        return left.rank < right.rank;
                    }

                    // Within one alternative, prefer the build for
                    // this architecture, then the architecture
                    // independent one, then a foreign build.
                    if (!requesterArchitecture.empty()) {
                        const auto tier =
                            [&](const Component& component) {
                                if (component.architecture() ==
                                    requesterArchitecture) {
                                    return 0;
                                }

                                if (component.architecture() ==
                                    kArchitectureAll) {
                                    return 1;
                                }

                                return 2;
                            };

                        const int leftTier = tier(*left.component);
                        const int rightTier = tier(*right.component);

                        if (leftTier != rightTier) {
                            return leftTier < rightTier;
                        }
                    }

                    return false;
                }
            );
        };

    // One open decision.
    //
    // These live on the heap, not on the call stack. The depth of the
    // search is the size of the resolved system -- thousands of
    // components on a real machine -- and a recursive search of that
    // depth overflows the stack. It did: a 3,000-package system
    // crashed while every test on a 900-package one passed.
    struct Frame {
        std::size_t head = 0;
        Requirement requirement;
        std::string architecture;
        std::optional<Source> scope;
        std::size_t choices = 0;
        std::vector<Candidate> candidates;
        std::size_t next = 0;
        bool firstAttempt = true;
        bool holdsSelection = false;
        std::size_t selectedPosition = 0;
        std::size_t queueMark = 0;
    };

    std::vector<Frame> frames;

    bool solved = false;

    // Open a decision at the next queue position that needs one,
    // skipping requirements already satisfied. Sets solved when the
    // queue runs out.
    const auto openFrame = [&](std::size_t head) -> bool {
        while (head < state.queue.size()) {
            const Requirement requirement =
                state.queue[head].requirement;
            const std::string architecture =
                state.queue[head].architecture;
            const std::optional<Source> scope =
                state.queue[head].scope;

            if (requirement.empty() ||
                alreadySatisfied(requirement, architecture, scope)) {
                head += 1;
                continue;
            }

            Frame frame;

            frame.head = head;
            frame.requirement = requirement;
            frame.architecture = architecture;
            frame.scope = scope;
            frame.choices = state.queue[head].choices;

            gather(frame.requirement, frame.architecture, frame.scope,
                   frame.choices, frame.candidates);

            frames.push_back(std::move(frame));

            return true;
        }

        solved = true;

        return false;
    };

    state.queue.reserve(request.requirements.size() * 4);

    for (const Requirement& requirement : request.requirements) {
        state.queue.push_back(
            PendingWork{requirement, request.architecture,
                        request.scope, 0}
        );
    }

    openFrame(0);

    while (!solved && !frames.empty()) {
        // Undo whatever this frame currently holds before trying its
        // next option.
        {
            Frame& frame = frames.back();

            if (frame.holdsSelection) {
                state.queue.resize(frame.queueMark);
                unindexSelection(frame.selectedPosition);
                state.selected.pop_back();
                state.selectedIndices.erase(frame.selectedPosition);
                state.steps.pop_back();
                state.backtracks += 1;

                frame.holdsSelection = false;
                frame.firstAttempt = false;
            }
        }

        bool descended = false;

        while (true) {
            Frame& frame = frames.back();

            if (frame.next >= frame.candidates.size()) {
                break;
            }

            if (state.decisions >= decisionLimit_) {
                limitHit = true;
                frames.clear();
                break;
            }

            const Candidate candidate = frame.candidates[frame.next];

            frame.next += 1;
            state.decisions += 1;

            if (state.selectedIndices.count(candidate.position)) {
                // Already chosen for something else, so the
                // requirement is met without a new selection. This
                // frame has no further options if what follows fails.
                frame.next = frame.candidates.size();

                const std::size_t nextHead = frame.head + 1;

                descended = openFrame(nextHead);
                break;
            }

            // Lockstep first: it explains the failure precisely,
            // where a generic collision message would not.
            Collision collision = lockstepBreach(*candidate.component);

            if (collision.what.empty()) {
                collision =
                    collidesWithSelection(*candidate.component);
            }

            // Choosing this one over another is a choice as well.
            const std::size_t choicesHere =
                frame.choices + (frame.candidates.size() > 1 ? 1 : 0);

            if (!collision.what.empty()) {
                block(collision.what,
                      std::max(choicesHere, collision.choices));

                continue;
            }

            state.selected.push_back(candidate.position);
            state.selectedIndices.insert(candidate.position);
            state.choicesBehind[candidate.position] = choicesHere;
            indexSelection(candidate.position);

            // Everything else that could have satisfied this
            // requirement, so the reason can say what was passed over
            // instead of silently claiming there was no choice.
            std::vector<std::string> rejected;

            for (const Candidate& other : frame.candidates) {
                if (other.position == candidate.position) {
                    continue;
                }

                rejected.push_back(other.component->id());

                if (rejected.size() >= 3) {
                    break;
                }
            }

            const auto listRejected = [&rejected]() {
                std::string text;

                for (std::size_t i = 0; i < rejected.size(); ++i) {
                    if (i > 0) {
                        text += ", ";
                    }

                    text += rejected[i];
                }

                return text;
            };

            std::string reason;

            if (frame.candidates.size() == 1) {
                reason = "only component providing " +
                         toString(*candidate.option);
            } else if (!frame.requirement.hasChoice()) {
                reason = "chosen over " + listRejected() +
                         " for " + toString(*candidate.option);

                if (!frame.architecture.empty() &&
                    candidate.component->architecture() ==
                        frame.architecture) {
                    reason += " (matches " + frame.architecture + ")";
                }
            } else if (!frame.firstAttempt) {
                reason = "chosen after earlier alternatives for " +
                         toString(frame.requirement) + " failed";
            } else {
                reason = "first workable alternative for " +
                         toString(frame.requirement);
            }

            const std::vector<Choice> pinned =
                choicesFor(request.required, frame.requirement);

            if (const Choice* choice =
                    choiceMetBy(pinned, *candidate.component)) {
                reason = "explicitly required for " + choice->capability;
            }

            const std::vector<Choice> preferred =
                choicesFor(request.preferred, frame.requirement);

            if (const Choice* choice =
                    choiceMetBy(preferred, *candidate.component)) {
                reason = "preferred provider for " + choice->capability;
            } else if ((request.preferredComponents.count(
                            candidate.component->id()) > 0 ||
                        request.preferredComponents.count(
                            candidate.component->name()) > 0) &&
                       frame.candidates.size() > 1) {

                reason = "preferred on this machine";
            }

            state.steps.push_back(SolverStep{
                toString(frame.requirement),
                candidate.component->id(),
                reason,
                frame.candidates.size(),
                !frame.firstAttempt
            });

            // The chosen component brings its own requirements,
            // appended after whatever is already waiting.
            frame.queueMark = state.queue.size();

            // An architecture-independent component still runs on a
            // concrete architecture. Its own dependencies resolve
            // against the architecture that asked for it.
            const std::string childArchitecture =
                (candidate.component->architecture() ==
                 kArchitectureAll)
                    ? frame.architecture
                    : candidate.component->architecture();

            for (const Requirement& theirs :
                 candidate.component->requirements()) {

                // Whatever was selected sets the scope for what it
                // needs, the same way it sets the architecture.
                state.queue.push_back(
                    PendingWork{
                        theirs,
                        childArchitecture,
                        candidate.component->source() ==
                            Source::Detected
                            ? std::nullopt
                            : std::optional<Source>(
                                  candidate.component->source()),
                        choicesHere
                    }
                );
            }

            frame.holdsSelection = true;
            frame.selectedPosition = candidate.position;

            const std::size_t nextHead = frame.head + 1;

            // Note: openFrame may reallocate frames, so nothing may
            // touch this frame afterwards.
            descended = openFrame(nextHead);
            break;
        }

        if (solved || limitHit) {
            break;
        }

        if (descended) {
            continue;
        }

        // Out of options here; fall back to whatever asked for it.
        // What went wrong is already noted; this requirement only ran
        // out because of it.
        if (blockedOn.empty()) {
            blockedOn = toString(frames.back().requirement);
        }

        frames.pop_back();
    }

    SolverResult result;

    result.steps = state.steps;
    result.decisions = state.decisions;
    result.backtracks = state.backtracks;

    for (std::size_t position : state.selected) {
        result.selected.push_back(components_[position].id());
    }

    if (solved) {
        result.status = SolverStatus::Success;
        result.reason =
            "All requirements satisfied without conflicts.";
        return result;
    }

    if (limitHit) {
        result.status = SolverStatus::LimitExceeded;
        result.reason =
            "Search exceeded the decision limit before finding a "
            "solution. No conclusion can be drawn.";
        return result;
    }

    result.status = SolverStatus::Unsatisfiable;
    result.blockedOn = blockedOn;
    result.reason =
        "No combination of components satisfies every requirement.";

    return result;
}

std::string toString(SolverStatus status) {
    switch (status) {
        case SolverStatus::Success:
            return "success";
        case SolverStatus::Unsatisfiable:
            return "unsatisfiable";
        case SolverStatus::LimitExceeded:
            return "limit-exceeded";
    }

    return "unknown";
}

}
