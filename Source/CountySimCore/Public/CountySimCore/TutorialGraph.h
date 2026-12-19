#pragma once

// Pure C++ tutorial tour graph shared by headless simulation and rendered
// gameplay. No UObject or renderer dependencies. Stop progression relies on
// server-verified gameplay evidence; repeated evidence cannot advance a stop
// twice and paused tours reject completion.

#include "CountySimCore/Types.h"

#include <optional>
#include <string>
#include <vector>

namespace county::sim {

/** Representative guided-tour stops. Interactive stops require gameplay
 * evidence; information-only stops complete on the player's acknowledgement. */
enum class TutorialStopId : std::uint8_t {
    Arrival = 0,
    Controls = 1,
    TownHall = 2,
    Transport = 3,
    Retail = 4,
    Employment = 5,
    Departure = 6,
    Fuel = 7,
    Count = 8
};

[[nodiscard]] std::string_view to_string(TutorialStopId stop) noexcept;

enum class TutorialObjective : std::uint8_t {
    None = 0,
    AcceptTour,
    MovementThresholdAndInteraction,
    OpenCountyInformation,
    VehicleSeatEnterDriveExit,
    FuelIncreaseAndApprovedTransaction,
    ItemInspectAndCheckout,
    ViewWorkOrBusinessOptions,
    ChooseDestinationOrDismiss,
};

struct TutorialStopDef {
    TutorialStopId stop = TutorialStopId::Arrival;
    std::string label;
    DefinitionId anchor = DefinitionId::parse("anchor.unset").value();
    bool interactive = false;
    TutorialObjective objective = TutorialObjective::None;
    std::string authored_line;
};

/** Ordered, deterministic tour route. Defaults to the short route from the
 * canonical script; unavailable gameplay systems substitute information
 * previews instead of blocking completion. */
class COUNTYSIMCORE_API TutorialRoute {
public:
    [[nodiscard]] static TutorialRoute short_route() noexcept;
    [[nodiscard]] static TutorialRoute full_route() noexcept;

    [[nodiscard]] const std::vector<TutorialStopDef>& stops() const noexcept { return stops_; }
    [[nodiscard]] std::optional<TutorialStopDef> find(TutorialStopId stop) const noexcept;

private:
    std::vector<TutorialStopDef> stops_;
};

/** Authored tour progression state machine. Objective acknowledgement is
 * idempotent: the first server-verified advance wins, later duplicates for the
 * same stop are ignored. Paused tours reject completion. */
class COUNTYSIMCORE_API TutorialTourController {
public:
    explicit TutorialTourController(TutorialRoute route) noexcept;

    [[nodiscard]] const TutorialRoute& route() const noexcept { return route_; }
    [[nodiscard]] TutorialStopId active_stop() const noexcept { return active_stop_; }
    [[nodiscard]] bool is_paused() const noexcept { return paused_; }
    [[nodiscard]] bool is_completed() const noexcept;

    [[nodiscard]] std::vector<TutorialStopId> completed_stops() const;
    [[nodiscard]] std::string guideline_summary() const;

    void register_tour_pause(bool pause_requested) noexcept;

    /** Applies one authoritative objective acknowledgement. Returns true only
     * when this call advanced the active stop. */
    bool match_objective_ack(TutorialStopId stop, TutorialObjective objective,
        const EntityId& evidence_id, Revision evidence_revision);

    /** Information-only stops complete when the guide acknowledges them. */
    bool complete_stop(TutorialStopId stop, const EntityId& evidence_id,
        Revision evidence_revision);

private:
    [[nodiscard]] bool apply_stop(TutorialStopId stop, const EntityId& evidence_id,
        Revision evidence_revision);

    TutorialRoute route_;
    TutorialStopId active_stop_ = TutorialStopId::Arrival;
    std::vector<TutorialStopId> completed_;
    bool paused_ = false;
};

} // namespace county::sim
