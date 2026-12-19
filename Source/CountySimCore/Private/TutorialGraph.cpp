#include "CountySimCore/TutorialGraph.h"

#include <algorithm>
#include <iterator>
#include <sstream>
#include <utility>

namespace county::sim {

std::string_view to_string(TutorialStopId stop) noexcept {
    switch (stop) {
        case TutorialStopId::Arrival: return "arrival";
        case TutorialStopId::Controls: return "controls";
        case TutorialStopId::TownHall: return "town_hall";
        case TutorialStopId::Transport: return "transport";
        case TutorialStopId::Fuel: return "fuel";
        case TutorialStopId::Retail: return "retail";
        case TutorialStopId::Employment: return "employment";
        case TutorialStopId::Departure: return "departure";
        default: return "unknown";
    }
}

namespace {

std::vector<TutorialStopDef> short_route_stops() {
    // Arrival, controls, town hall, transport, retail, employment, departure
    // per the canonical script. Information-only stops are non-interactive
    // previews because county information UI and shop checkout are not yet
    // implemented; completion never depends on unimplemented systems.
    std::vector<TutorialStopDef> stops;
    stops.push_back({TutorialStopId::Arrival, "Welcome to the county",
        DefinitionId::parse("anchor.arrival_board").value(),
        false, TutorialObjective::AcceptTour,
        "Hey there. You must be new around here. I'm Alex Morgan. Welcome to Enterprise County."});
    stops.push_back({TutorialStopId::Controls, "Get comfortable",
        DefinitionId::parse("anchor.controls_board").value(),
        true, TutorialObjective::MovementThresholdAndInteraction,
        "Get a feel for moving around first. When you get close to something you can use, you'll see an interaction prompt."});
    stops.push_back({TutorialStopId::TownHall, "Town hall and county information",
        DefinitionId::parse("anchor.town_hall_entrance").value(),
        false, TutorialObjective::OpenCountyInformation,
        "This is the town hall. Just remember where to find the county rules."});
    stops.push_back({TutorialStopId::Transport, "Getting around",
        DefinitionId::parse("anchor.training_vehicle").value(),
        true, TutorialObjective::VehicleSeatEnterDriveExit,
        "Let's use this training vehicle. Approach the driver's door and interact with it."});
    stops.push_back({TutorialStopId::Retail, "Shops, money and inventory",
        DefinitionId::parse("anchor.shop_counter").value(),
        false, TutorialObjective::ItemInspectAndCheckout,
        "A shop like this is one of the simplest places to understand how the county's economy works."});
    stops.push_back({TutorialStopId::Employment, "Work and owning a business",
        DefinitionId::parse("anchor.employment_board").value(),
        false, TutorialObjective::ViewWorkOrBusinessOptions,
        "You can start out working for somebody, or eventually take on the responsibility of running something yourself."});
    stops.push_back({TutorialStopId::Departure, "Make a life here",
        DefinitionId::parse("anchor.civic_view").value(),
        false, TutorialObjective::ChooseDestinationOrDismiss,
        "Well, that's the county. Take your time. Find something worth doing."});
    return stops;
}

std::vector<TutorialStopDef> full_route_stops() {
    auto stops = short_route_stops();
    const auto transport = std::find_if(stops.begin(), stops.end(), [](const TutorialStopDef& stop) {
        return stop.stop == TutorialStopId::Transport;
    });
    if (transport != stops.end()) {
        stops.insert(std::next(transport), {TutorialStopId::Fuel, "Fuel and payments",
            DefinitionId::parse("anchor.fuel_pump").value(), true,
            TutorialObjective::FuelIncreaseAndApprovedTransaction,
            "Cars don't run forever. Keep an eye on your fuel gauge, especially if you're heading out into the countryside."});
    }
    return stops;
}

} // namespace

TutorialRoute TutorialRoute::short_route() noexcept {
    TutorialRoute route;
    route.stops_ = short_route_stops();
    return route;
}

TutorialRoute TutorialRoute::full_route() noexcept {
    TutorialRoute route;
    route.stops_ = full_route_stops();
    return route;
}

std::optional<TutorialStopDef> TutorialRoute::find(TutorialStopId stop) const noexcept {
    for (const auto& candidate : stops_) {
        if (candidate.stop == stop) return candidate;
    }
    return std::nullopt;
}

TutorialTourController::TutorialTourController(TutorialRoute route) noexcept
    : route_(std::move(route)) {}

bool TutorialTourController::is_completed() const noexcept {
    return active_stop_ == TutorialStopId::Departure
        && std::find(completed_.begin(), completed_.end(), TutorialStopId::Departure)
            != completed_.end();
}

std::vector<TutorialStopId> TutorialTourController::completed_stops() const {
    return completed_;
}

std::string TutorialTourController::guideline_summary() const {
    std::ostringstream stream;
    stream << "Tour: " << completed_.size() << "/" << route_.stops().size() << " stops. ";
    stream << "Next: " << to_string(active_stop_) << ".";
    return stream.str();
}

void TutorialTourController::register_tour_pause(bool pause_requested) noexcept {
    paused_ = pause_requested;
}

bool TutorialTourController::match_objective_ack(TutorialStopId stop,
    TutorialObjective objective, const EntityId& evidence_id, Revision evidence_revision) {
    const auto definition = route_.find(stop);
    if (!definition) return false;
    if (definition->objective != objective) return false;
    if (definition->objective == TutorialObjective::None) return false;
    return apply_stop(stop, evidence_id, evidence_revision);
}

bool TutorialTourController::complete_stop(TutorialStopId stop,
    const EntityId& evidence_id, Revision evidence_revision) {
    return apply_stop(stop, evidence_id, evidence_revision);
}

bool TutorialTourController::apply_stop(TutorialStopId stop,
    const EntityId& evidence_id, Revision evidence_revision) {
    if (paused_) return false;
    if (stop != active_stop_) return false;
    if (is_completed()) return false;
    if (evidence_id.is_nil()) return false;
    if (evidence_revision == 0) return false;

    // Exactly-once: each success advances active_stop_, so a duplicate ack for
    // an already completed stop no longer matches active_stop_ and is ignored.
    completed_.push_back(stop);

    const auto& stops = route_.stops();
    std::size_t next_index = 0;
    for (std::size_t index = 0; index < stops.size(); ++index) {
        if (stops[index].stop == stop) {
            next_index = index + 1;
            break;
        }
    }
    active_stop_ = next_index < stops.size() ? stops[next_index].stop : TutorialStopId::Departure;
    return true;
}

} // namespace county::sim
