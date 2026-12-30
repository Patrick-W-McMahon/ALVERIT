// Source-only policy proposal V3 for benign synthetic lifecycle observations.
// No operating-system API, process creation, file access, network, or production ABI.
#include <array>
#include <cstddef>
#include <iostream>
#include <optional>
#include <string_view>

namespace {
enum class Admission { denied, admitted, unknown };
enum class Root { not_created, suspended, running, exited, unknown };
enum class Entry { not_resumed, resumed, unknown };
enum class Members { not_applicable, active, zero_confirmed, unknown };
enum class Pipes { not_started, pending, joined, unknown };
enum class Release { not_needed, pending, closed_confirmed, unknown };
enum class Reason { none, deadline, start_failure, other_failure, unknown };
enum class ExitCodeEvidence { not_observed, known, query_failed, unknown };
enum class Cleanup { unverified, verified };
enum class Decision { pending, refused_start, root_exit_verified, deadline_settled, hold };

struct Observation {
    Admission admission;
    Root root;
    Entry entry;
    Members members;
    Pipes pipes;
    Release release;
    Reason reason;
    // Sticky deadline missed state, measured by the external owner.
    bool expired;
    ExitCodeEvidence code_evidence;
    int root_exit_code; // Diagnostic only when an exited root has independently known code.
};

struct Outcome {
    Decision decision;
    Cleanup cleanup; // Settled owned resources or a verified refusal with no surviving root.
    bool deadline_missed; // Independent of refusal, failure, and cleanup classification.
    ExitCodeEvidence code_evidence;
    std::optional<int> observed_root_code; // Diagnostic, not suite success.
};

constexpr bool cleanup_verified(const Observation& x) {
    // Cleanup is independent of the exit-code query and the primary failure reason.
    if (x.admission == Admission::denied) {
        if (x.entry != Entry::not_resumed || x.members != Members::not_applicable)
            return false;
        const bool no_root = x.root == Root::not_created &&
            x.pipes == Pipes::not_started &&
            (x.release == Release::not_needed || x.release == Release::closed_confirmed);
        const bool cleaned_suspended_root = x.root == Root::exited &&
            x.pipes == Pipes::not_started && x.release == Release::closed_confirmed;
        return no_root || cleaned_suspended_root;
    }
    const bool known_entry = x.entry == Entry::resumed || x.entry == Entry::not_resumed;
    const bool pipes_settled = x.pipes == Pipes::joined ||
        (x.entry == Entry::not_resumed && x.pipes == Pipes::not_started);
    return x.admission == Admission::admitted && known_entry &&
        x.root == Root::exited && x.members == Members::zero_confirmed &&
        pipes_settled && x.release == Release::closed_confirmed;
}

constexpr Decision decide(const Observation& x, bool cleaned) {
    if (x.admission == Admission::unknown || x.root == Root::unknown ||
        x.entry == Entry::unknown || x.members == Members::unknown ||
        x.pipes == Pipes::unknown || x.release == Release::unknown || x.reason == Reason::unknown)
        return Decision::hold;

    // An independently proven exit does not imply the code query succeeded.
    // No unobserved, failed, or contradictory code value may be treated as exit 0.
    if ((x.root == Root::exited && x.code_evidence != ExitCodeEvidence::known) ||
        (x.root != Root::exited && x.code_evidence != ExitCodeEvidence::not_observed) ||
        (x.reason == Reason::deadline && !x.expired))
        return Decision::hold;

    if (x.admission == Admission::denied) {
        if (!cleaned) return Decision::hold;
        // Preserve refusal as primary if start failure was the cause, even if
        // cleanup/receipt ran late. Deadline evidence remains independently sticky.
        if (x.reason == Reason::start_failure) return Decision::refused_start;
        if (x.reason == Reason::deadline) return Decision::deadline_settled;
        return Decision::hold;
    }

    if (x.root == Root::not_created || x.members == Members::not_applicable ||
        x.release == Release::not_needed ||
        (x.entry == Entry::resumed && (x.root == Root::suspended || x.pipes == Pipes::not_started)) ||
        (x.entry == Entry::not_resumed && x.root == Root::running) ||
        (x.root != Root::exited && x.members == Members::zero_confirmed))
        return Decision::hold;

    // An exited root that never resumed requires an explicit start-failure or
    // deadline cause. A sticky late flag alone is not a startup cancellation cause.
    if (x.root == Root::exited && x.entry == Entry::not_resumed && x.reason == Reason::none)
        return Decision::hold;
    if (x.release == Release::closed_confirmed && !cleaned) return Decision::hold;
    if (!cleaned)
        return !x.expired && x.reason == Reason::none ? Decision::pending : Decision::hold;

    if (x.reason == Reason::start_failure)
        return x.entry == Entry::not_resumed ? Decision::refused_start : Decision::hold;
    if (x.reason == Reason::other_failure) return Decision::hold;
    if (x.expired) return Decision::deadline_settled;
    return x.reason == Reason::none && x.entry == Entry::resumed
        ? Decision::root_exit_verified : Decision::hold;
}

constexpr Outcome classify(const Observation& x) {
    const bool cleaned = cleanup_verified(x);
    const bool observed = x.root == Root::exited &&
        x.code_evidence == ExitCodeEvidence::known;
    return {decide(x, cleaned), cleaned ? Cleanup::verified : Cleanup::unverified,
        x.expired, x.code_evidence,
        observed ? std::optional<int>{x.root_exit_code} : std::optional<int>{}};
}

constexpr bool same_outcome(const Outcome& actual, const Outcome& expected) {
    return actual.decision == expected.decision && actual.cleanup == expected.cleanup &&
        actual.deadline_missed == expected.deadline_missed &&
        actual.code_evidence == expected.code_evidence &&
        actual.observed_root_code == expected.observed_root_code;
}

constexpr Observation normal{Admission::admitted, Root::exited, Entry::resumed,
    Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::none, false,
    ExitCodeEvidence::known, 0};
struct Case { const char* name; Observation observation; Outcome expected; };
constexpr std::array<Case, 40> examples{{
    {"ordinary_exit_zero", normal,
        {Decision::root_exit_verified, Cleanup::verified, false, ExitCodeEvidence::known, 0}},
    {"ordinary_exit_seven", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::none, false, ExitCodeEvidence::known, 7},
        {Decision::root_exit_verified, Cleanup::verified, false, ExitCodeEvidence::known, 7}},
    {"root_still_running", {Admission::admitted, Root::running, Entry::resumed,
        Members::active, Pipes::pending, Release::pending, Reason::none, false, ExitCodeEvidence::not_observed, 0},
        {Decision::pending, Cleanup::unverified, false, ExitCodeEvidence::not_observed, std::nullopt}},
    {"root_exited_members_active_pipes_joined", {Admission::admitted, Root::exited, Entry::resumed,
        Members::active, Pipes::joined, Release::pending, Reason::none, false, ExitCodeEvidence::known, 0},
        {Decision::pending, Cleanup::unverified, false, ExitCodeEvidence::known, 0}},
    {"root_exited_members_active_deadline", {Admission::admitted, Root::exited, Entry::resumed,
        Members::active, Pipes::joined, Release::pending, Reason::deadline, true, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, true, ExitCodeEvidence::known, 0}},
    {"root_exited_pipes_pending_deadline", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::pending, Release::pending, Reason::deadline, true, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, true, ExitCodeEvidence::known, 0}},
    {"accounting_unknown", {Admission::admitted, Root::exited, Entry::resumed,
        Members::unknown, Pipes::joined, Release::pending, Reason::none, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::known, 0}},
    {"root_unknown", {Admission::admitted, Root::unknown, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::pending, Reason::none, false, ExitCodeEvidence::unknown, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::unknown, std::nullopt}},
    {"release_unknown", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::unknown, Reason::none, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::known, 0}},
    {"release_pending", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::pending, Reason::none, false, ExitCodeEvidence::known, 0},
        {Decision::pending, Cleanup::unverified, false, ExitCodeEvidence::known, 0}},
    {"refused_before_creation", {Admission::denied, Root::not_created, Entry::not_resumed,
        Members::not_applicable, Pipes::not_started, Release::not_needed, Reason::start_failure, false, ExitCodeEvidence::not_observed, 0},
        {Decision::refused_start, Cleanup::verified, false, ExitCodeEvidence::not_observed, std::nullopt}},
    {"refused_suspended_not_settled", {Admission::denied, Root::suspended, Entry::not_resumed,
        Members::not_applicable, Pipes::not_started, Release::pending, Reason::start_failure, false, ExitCodeEvidence::not_observed, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::not_observed, std::nullopt}},
    {"refused_suspended_settled", {Admission::denied, Root::exited, Entry::not_resumed,
        Members::not_applicable, Pipes::not_started, Release::closed_confirmed, Reason::start_failure, false, ExitCodeEvidence::known, 1},
        {Decision::refused_start, Cleanup::verified, false, ExitCodeEvidence::known, 1}},
    {"no_ownership_but_entered", {Admission::denied, Root::exited, Entry::resumed,
        Members::not_applicable, Pipes::joined, Release::closed_confirmed, Reason::start_failure, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::known, 0}},
    {"suspended_start_deadline_settled", {Admission::admitted, Root::exited, Entry::not_resumed,
        Members::zero_confirmed, Pipes::not_started, Release::closed_confirmed, Reason::deadline, true, ExitCodeEvidence::known, 1},
        {Decision::deadline_settled, Cleanup::verified, true, ExitCodeEvidence::known, 1}},
    {"root_zero_after_deadline_cleanup", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::deadline, true, ExitCodeEvidence::known, 0},
        {Decision::deadline_settled, Cleanup::verified, true, ExitCodeEvidence::known, 0}},
    {"late_natural_settlement", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::none, true, ExitCodeEvidence::known, 0},
        {Decision::deadline_settled, Cleanup::verified, true, ExitCodeEvidence::known, 0}},
    {"other_failure_despite_cleanup", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::other_failure, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::verified, false, ExitCodeEvidence::known, 0}},
    {"contradictory_closed_active", {Admission::admitted, Root::exited, Entry::resumed,
        Members::active, Pipes::joined, Release::closed_confirmed, Reason::none, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::known, 0}},

    {"exit_code_query_failed_after_cleanup", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::none, false, ExitCodeEvidence::query_failed, 0},
        {Decision::hold, Cleanup::verified, false, ExitCodeEvidence::query_failed, std::nullopt}},
    {"exit_code_not_observed_after_cleanup", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::none, false, ExitCodeEvidence::not_observed, 0},
        {Decision::hold, Cleanup::verified, false, ExitCodeEvidence::not_observed, std::nullopt}},
    {"code_known_while_root_running", {Admission::admitted, Root::running, Entry::resumed,
        Members::active, Pipes::pending, Release::pending, Reason::none, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::known, std::nullopt}},
    {"admission_unknown", {Admission::unknown, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::none, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::known, 0}},
    {"entry_unknown", {Admission::admitted, Root::exited, Entry::unknown,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::none, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::known, 0}},
    {"pipe_status_unknown", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::unknown, Release::closed_confirmed, Reason::none, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::known, 0}},
    {"deadline_reason_without_expiry", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::deadline, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::verified, false, ExitCodeEvidence::known, 0}},
    {"resumed_but_root_suspended", {Admission::admitted, Root::suspended, Entry::resumed,
        Members::active, Pipes::pending, Release::pending, Reason::none, false, ExitCodeEvidence::not_observed, 0},
        {Decision::hold, Cleanup::unverified, false, ExitCodeEvidence::not_observed, std::nullopt}},
    {"start_failure_after_resumed_entry", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::start_failure, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::verified, false, ExitCodeEvidence::known, 0}},
    {"refused_before_creation_after_deadline", {Admission::denied, Root::not_created, Entry::not_resumed,
        Members::not_applicable, Pipes::not_started, Release::not_needed, Reason::start_failure, true, ExitCodeEvidence::not_observed, 0},
        {Decision::refused_start, Cleanup::verified, true, ExitCodeEvidence::not_observed, std::nullopt}},
    {"admitted_start_failure_after_deadline", {Admission::admitted, Root::exited, Entry::not_resumed,
        Members::zero_confirmed, Pipes::not_started, Release::closed_confirmed, Reason::start_failure, true, ExitCodeEvidence::known, 1},
        {Decision::refused_start, Cleanup::verified, true, ExitCodeEvidence::known, 1}},
    {"admitted_start_failure_before_deadline", {Admission::admitted, Root::exited, Entry::not_resumed,
        Members::zero_confirmed, Pipes::not_started, Release::closed_confirmed, Reason::start_failure, false, ExitCodeEvidence::known, 1},
        {Decision::refused_start, Cleanup::verified, false, ExitCodeEvidence::known, 1}},
    {"deadline_refusal_before_creation", {Admission::denied, Root::not_created, Entry::not_resumed,
        Members::not_applicable, Pipes::not_started, Release::not_needed, Reason::deadline, true, ExitCodeEvidence::not_observed, 0},
        {Decision::deadline_settled, Cleanup::verified, true, ExitCodeEvidence::not_observed, std::nullopt}},
    {"denial_without_failure_reason", {Admission::denied, Root::not_created, Entry::not_resumed,
        Members::not_applicable, Pipes::not_started, Release::not_needed, Reason::none, false, ExitCodeEvidence::not_observed, 0},
        {Decision::hold, Cleanup::verified, false, ExitCodeEvidence::not_observed, std::nullopt}},
    {"other_failure_and_late_cleanup", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::other_failure, true, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::verified, true, ExitCodeEvidence::known, 0}},
    {"never_resumed_ordinary_reason", {Admission::admitted, Root::exited, Entry::not_resumed,
        Members::zero_confirmed, Pipes::not_started, Release::closed_confirmed, Reason::none, false, ExitCodeEvidence::known, 1},
        {Decision::hold, Cleanup::verified, false, ExitCodeEvidence::known, 1}},
    {"never_resumed_late_ordinary_reason", {Admission::admitted, Root::exited, Entry::not_resumed,
        Members::zero_confirmed, Pipes::not_started, Release::closed_confirmed, Reason::none, true, ExitCodeEvidence::known, 1},
        {Decision::hold, Cleanup::verified, true, ExitCodeEvidence::known, 1}},
    {"refused_unsettled_after_deadline", {Admission::denied, Root::suspended, Entry::not_resumed,
        Members::not_applicable, Pipes::not_started, Release::pending, Reason::start_failure, true, ExitCodeEvidence::not_observed, 0},
        {Decision::hold, Cleanup::unverified, true, ExitCodeEvidence::not_observed, std::nullopt}},
    {"exit_code_unknown_after_cleanup", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::none, false, ExitCodeEvidence::unknown, 0},
        {Decision::hold, Cleanup::verified, false, ExitCodeEvidence::unknown, std::nullopt}},
    {"late_pending_without_explicit_reason", {Admission::admitted, Root::exited, Entry::resumed,
        Members::active, Pipes::joined, Release::pending, Reason::none, true, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::unverified, true, ExitCodeEvidence::known, 0}},
    {"reason_unknown_despite_cleanup", {Admission::admitted, Root::exited, Entry::resumed,
        Members::zero_confirmed, Pipes::joined, Release::closed_confirmed, Reason::unknown, false, ExitCodeEvidence::known, 0},
        {Decision::hold, Cleanup::verified, false, ExitCodeEvidence::known, 0}}
}};
} // namespace

int main() {
    std::size_t checked = 0;
    for (std::size_t i = 0; i < examples.size(); ++i) {
        const auto& test = examples[i];
        if (!test.name || !*test.name) {
            std::cerr << "FAIL missing case name\n";
            return 1;
        }
        for (std::size_t j = 0; j < i; ++j) {
            if (std::string_view(test.name) == std::string_view(examples[j].name)) {
                std::cerr << "FAIL duplicate case " << test.name << '\n';
                return 1;
            }
        }
        if (!same_outcome(classify(test.observation), test.expected)) {
            std::cerr << "FAIL " << test.name << '\n';
            return 1;
        }
        ++checked;
    }
    if (checked != 40) return 1;
    std::cout << "PASS " << checked << " distinct synthetic lifecycle policy checks\n";
    return 0;
}
