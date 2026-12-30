// bounded-record-state.cpp
// ALVERIT instructional example: bounded immutable record-state transitions.
// Pure synthetic data model; no workflow/process/tool authority.

#include <array>
#include <cstdint>
#include <iostream>
#include <limits>

namespace alverit {

enum class RecordState : std::uint8_t {
    Draft = 0,
    Active = 1,
    Completed = 2,
    Cancelled = 3,
};

enum class ApplyStatus {
    Applied,
    NoOp,
    InvalidStateValue,
    TransitionNotAllowed,
    CounterAtMaximum,
};

struct Record {
    RecordState state;
    std::uint32_t transition_count;
};

struct TransitionOutcome {
    ApplyStatus status;
    Record record;
};

constexpr bool IsValidState(const RecordState value) {
    const auto raw = static_cast<std::uint8_t>(value);
    return raw <= static_cast<std::uint8_t>(RecordState::Cancelled);
}

constexpr std::size_t StateIndex(const RecordState value) {
    return static_cast<std::size_t>(static_cast<std::uint8_t>(value));
}

// Explicit transition table (from -> to), excluding idempotent no-op.
constexpr std::array<std::array<bool, 4>, 4> kAllowedTransitions{{
    // To: Draft, Active, Completed, Cancelled
    {{false, true,  false, true }}, // From Draft
    {{false, false, true,  true }}, // From Active
    {{false, false, false, false}}, // From Completed (terminal)
    {{false, false, false, false}}, // From Cancelled (terminal)
}};

TransitionOutcome ApplyTransition(const Record current, const RecordState requested) {
    if (!IsValidState(current.state) || !IsValidState(requested)) {
        return {ApplyStatus::InvalidStateValue, current};
    }

    if (current.state == requested) {
        // Exact idempotent no-op: unchanged output and unchanged counter.
        return {ApplyStatus::NoOp, current};
    }

    const bool allowed = kAllowedTransitions[StateIndex(current.state)][StateIndex(requested)];
    if (!allowed) {
        return {ApplyStatus::TransitionNotAllowed, current};
    }

    if (current.transition_count == std::numeric_limits<std::uint32_t>::max()) {
        return {ApplyStatus::CounterAtMaximum, current};
    }

    return {
        ApplyStatus::Applied,
        Record{requested, static_cast<std::uint32_t>(current.transition_count + 1U)}
    };
}

} // namespace alverit

int main() {
    using alverit::ApplyStatus;
    using alverit::ApplyTransition;
    using alverit::Record;
    using alverit::RecordState;

    int failures = 0;
    const auto check = [&](const bool condition, const char* message) {
        if (!condition) {
            ++failures;
            std::cerr << "FAIL: " << message << '\n';
        }
    };

    // Boundary: idempotent exact no-op does not increment count.
    const Record draft0{RecordState::Draft, 0U};
    const auto noop = ApplyTransition(draft0, RecordState::Draft);
    check(noop.status == ApplyStatus::NoOp, "Draft->Draft should be NoOp");
    check(noop.record.state == RecordState::Draft, "NoOp should keep state");
    check(noop.record.transition_count == 0U, "NoOp should keep count");

    // Allowed real transitions increment exactly once.
    const auto to_active = ApplyTransition(draft0, RecordState::Active);
    check(to_active.status == ApplyStatus::Applied, "Draft->Active should apply");
    check(to_active.record.state == RecordState::Active, "Draft->Active should set Active");
    check(to_active.record.transition_count == 1U, "Draft->Active should increment count");

    const auto to_completed = ApplyTransition(to_active.record, RecordState::Completed);
    check(to_completed.status == ApplyStatus::Applied, "Active->Completed should apply");
    check(to_completed.record.state == RecordState::Completed, "Active->Completed should set Completed");
    check(to_completed.record.transition_count == 2U, "Active->Completed should increment count");

    // Terminal behavior: Completed and Cancelled reject outgoing non-noop transitions.
    const auto completed_to_active = ApplyTransition(to_completed.record, RecordState::Active);
    check(completed_to_active.status == ApplyStatus::TransitionNotAllowed,
          "Completed->Active should be disallowed");
    check(completed_to_active.record.state == to_completed.record.state,
          "Refusal should keep state unchanged");
    check(completed_to_active.record.transition_count == to_completed.record.transition_count,
          "Refusal should keep count unchanged");

    const auto completed_noop = ApplyTransition(to_completed.record, RecordState::Completed);
    check(completed_noop.status == ApplyStatus::NoOp,
          "Completed->Completed should be exact no-op");
    check(completed_noop.record.transition_count == to_completed.record.transition_count,
          "Completed no-op should keep count unchanged");

    const auto active_to_cancelled = ApplyTransition(to_active.record, RecordState::Cancelled);
    check(active_to_cancelled.status == ApplyStatus::Applied, "Active->Cancelled should apply");
    const auto cancelled_to_draft = ApplyTransition(active_to_cancelled.record, RecordState::Draft);
    check(cancelled_to_draft.status == ApplyStatus::TransitionNotAllowed,
          "Cancelled->Draft should be disallowed");
    check(cancelled_to_draft.record.state == RecordState::Cancelled,
          "Cancelled refusal should keep Cancelled");

    // Invalid enum values must be rejected (including static_cast boundaries).
    const auto invalid_requested = ApplyTransition(
        draft0,
        static_cast<RecordState>(255U)
    );
    check(invalid_requested.status == ApplyStatus::InvalidStateValue,
          "Invalid requested enum should be rejected");
    check(invalid_requested.record.state == draft0.state,
          "Invalid requested enum should keep state unchanged");
    check(invalid_requested.record.transition_count == draft0.transition_count,
          "Invalid requested enum should keep count unchanged");

    const Record invalid_current{static_cast<RecordState>(200U), 9U};
    const auto invalid_source = ApplyTransition(invalid_current, RecordState::Draft);
    check(invalid_source.status == ApplyStatus::InvalidStateValue,
          "Invalid current enum should be rejected");
    check(invalid_source.record.state == invalid_current.state,
          "Invalid current enum should keep raw state unchanged");
    check(invalid_source.record.transition_count == invalid_current.transition_count,
          "Invalid current enum should keep count unchanged");

    // Counter boundary: at UINT32 max, otherwise-valid real transition must be refused.
    const Record maxed_active{RecordState::Active, std::numeric_limits<std::uint32_t>::max()};
    const auto overflow_guard = ApplyTransition(maxed_active, RecordState::Completed);
    check(overflow_guard.status == ApplyStatus::CounterAtMaximum,
          "Max counter should block incrementing transition");
    check(overflow_guard.record.state == RecordState::Active,
          "Counter refusal should keep state unchanged");
    check(overflow_guard.record.transition_count == std::numeric_limits<std::uint32_t>::max(),
          "Counter refusal should keep max count unchanged");

    if (failures != 0) {
        std::cerr << "Boundary tests failed: " << failures << '\n';
        return 1;
    }

    std::cout << "All bounded record-state boundary tests passed.\n";
    return 0;
}
