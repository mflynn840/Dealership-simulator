// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyBusinessCheckpoint.h"

#include "CountySimCore/BusinessOperations.h"
#include "CountySimCore/CountyDomains.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

#include <type_traits>

namespace
{
	using namespace county::sim;

	constexpr uint32 FormatVersion = 1;
	constexpr uint32 MaxRowsPerTable = 100'000;
	constexpr int32 MaxStringBytes = 4096;
	constexpr int64 MaxSnapshotBytes = 16 * 1024 * 1024;

	/** Field serialization for the two existing core domain snapshots. */
	class FStateArchive
	{
	public:
		explicit FStateArchive(FArchive& InArchive) : Archive(InArchive) {}

		template <typename... T>
		void operator()(T&... Values)
		{
			(Field(Values), ...);
		}

	private:
		FArchive& Archive;

		template <typename T>
		requires (std::is_integral_v<T> && !std::is_same_v<T, bool>)
		void Field(T& Value)
		{
			using FWire = std::conditional_t<std::is_signed_v<T>,
				std::conditional_t<sizeof(T) == 4, int32, int64>,
				std::conditional_t<sizeof(T) == 4, uint32, uint64>>;
			FWire Wire = static_cast<FWire>(Value);
			Archive << Wire;
			Value = static_cast<T>(Wire);
		}

		template <typename T>
		requires std::is_enum_v<T>
		void Field(T& Value)
		{
			uint8 Byte = static_cast<uint8>(Value);
			Archive << Byte;
			Value = static_cast<T>(Byte);
		}

		void Field(bool& Value)
		{
			uint8 Byte = Value ? 1 : 0;
			Archive << Byte;
			if (Byte > 1)
			{
				Archive.SetError();
			}
			Value = Byte != 0;
		}

		void Field(EntityId& Id)
		{
			EntityId::Bytes Bytes = Id.bytes();
			Archive.Serialize(Bytes.data(), Bytes.size());
			if (Archive.IsLoading())
			{
				Id = EntityId(Bytes);
			}
		}

		void Field(SimTime& Value)
		{
			int64 Seconds = Value.seconds();
			Archive << Seconds;
			const auto Time = SimTime::make(Seconds);
			if (!Time)
			{
				Archive.SetError();
				return;
			}
			Value = *Time;
		}

		void Field(std::string& Value)
		{
			if (Archive.IsSaving() && Value.size() > MaxStringBytes)
			{
				Archive.SetError();
				return;
			}
			int32 Size = Archive.IsSaving() ? static_cast<int32>(Value.size()) : 0;
			Archive << Size;
			if (Size < 0 || Size > MaxStringBytes || (Archive.IsLoading() && Size > Archive.TotalSize() - Archive.Tell()))
			{
				Archive.SetError();
				return;
			}
			if (Archive.IsLoading())
			{
				Value.resize(Size);
			}
			Archive.Serialize(Value.data(), Size);
		}

		template <typename T, std::size_t Count>
		void Field(std::array<T, Count>& Values)
		{
			for (T& Value : Values)
			{
				Field(Value);
			}
		}

		template <typename K, typename V>
		void Field(std::map<K, V>& Rows)
		{
			if (Archive.IsError() || Rows.size() > MaxRowsPerTable)
			{
				Archive.SetError();
				return;
			}
			uint32 Count = Archive.IsSaving() ? static_cast<uint32>(Rows.size()) : 0;
			Archive << Count;
			if (Archive.IsError() || Count > MaxRowsPerTable)
			{
				Archive.SetError();
				return;
			}

			if (Archive.IsSaving())
			{
				for (auto& [Key, Value] : Rows)
				{
					K KeyValue = Key;
					(*this)(KeyValue, Value);
					if (Archive.IsError() || Archive.Tell() > MaxSnapshotBytes)
					{
						Archive.SetError();
						return;
					}
				}
				return;
			}

			for (uint32 Index = 0; Index < Count; ++Index)
			{
				K Key{};
				V Value{};
				(*this)(Key, Value);
				if (Archive.IsError() || !Rows.emplace(std::move(Key), std::move(Value)).second)
				{
					Archive.SetError();
					return;
				}
			}
		}

		void Field(BusinessSnapshot& State)
		{
			(*this)(State.supplier_wallet, State.buyer_wallet, State.supplier_stock,
				State.sites, State.receipts, State.roster, State.station_leases);
		}

		void Field(BusinessSite& State)
		{
			(*this)(State.owner, State.wallet, State.activity, State.revision, State.next_action,
				State.inputs, State.prepaid_inputs, State.outputs, State.quoted_price, State.cycles,
				State.expenses, State.revenue, State.ready_at);
			if (State.activity >= BusinessActivity::Count || State.next_action > BusinessAction::Settle
				|| State.revision == 0 || State.inputs < 0 || State.prepaid_inputs < 0 || State.outputs < 0)
			{
				Archive.SetError();
			}
		}

		void Field(BusinessReceipt& State)
		{
			(*this)(State.command.id, State.command.actor, State.command.site, State.command.expected_revision,
				State.command.action, State.command.price_basis_points, State.result.error, State.result.revision);
		}

		void Field(BusinessEmployment& State)
		{
			(*this)(State.employer, State.pay_from, State.wallet, State.site, State.role, State.active);
		}

		void Field(StationLease& State)
		{
			(*this)(State.station_id, State.site_id, State.holder_id, State.epoch, State.expires_at);
		}

		void Field(CountyDomainsSnapshot& State)
		{
			(*this)(State.policy.allow_restricted_lab, State.policy.botanical_licensed, State.policy.allow_opt_in_scenarios,
				State.fuel_stations, State.pump_sessions, State.repair_shops, State.repair_orders,
				State.properties, State.contracts, State.clinics, State.appointments, State.warehouses,
				State.manifests, State.agency_cases, State.scenarios, State.loans, State.restricted_tokens);
		}

		void Field(FuelStationState& State)
		{
			(*this)(State.station_id, State.owner, State.wallet, State.escrow_wallet,
				State.capacity_ml, State.stock_ml, State.reserve_ml, State.price_per_liter_cents,
				State.revenue_cents, State.expenses_cents, State.revision);
			if (State.capacity_ml <= 0 || State.stock_ml < 0 || State.stock_ml > State.capacity_ml
				|| State.reserve_ml < 0 || State.reserve_ml >= State.capacity_ml || State.price_per_liter_cents <= 0)
			{
				Archive.SetError();
			}
		}

		void Field(FuelPumpSession& State)
		{
			(*this)(State.pump_id, State.station_id, State.driver, State.driver_wallet, State.vehicle_id,
				State.reserved_ml, State.dispensed_ml, State.escrowed_cents, State.price_per_liter_cents, State.active);
		}

		void Field(RepairShopState& State)
		{
			(*this)(State.shop_id, State.owner, State.wallet, State.warranty_wallet,
				State.parts_stock, State.bays, State.revenue_cents, State.revision);
		}

		void Field(RepairWorkOrder& State)
		{
			(*this)(State.order_id, State.shop_id, State.vehicle_id, State.customer, State.customer_wallet,
				State.kind, State.parts_needed, State.parts_reserved, State.estimated_cents, State.bay_index,
				State.warranty_covered, State.diagnosed, State.approved, State.repaired, State.inspected, State.settled);
		}

		void Field(LeaseState& State)
		{
			(*this)(State.lease_id, State.tenant, State.tenant_wallet, State.deposit_escrow_wallet,
				State.deposit_cents, State.monthly_rent_cents, State.last_billed_period, State.unpaid_periods,
				State.notice_issued_day, State.grace_days, State.open_maintenance, State.active);
		}

		void Field(PropertyRecord& State)
		{
			(*this)(State.property_id, State.deed_owner, State.owner_wallet, State.valuation_cents, State.condition_bps,
				State.furnished, State.listed_for_sale, State.asking_price_cents, State.broker, State.broker_wallet,
				State.commission_bps, State.escrow_buyer, State.escrow_buyer_wallet, State.escrow_wallet,
				State.escrow_cents, State.lease, State.revision);
		}

		void Field(ConstructionContract& State)
		{
			(*this)(State.contract_id, State.contractor, State.contractor_wallet, State.client,
				State.client_wallet, State.escrow_wallet, State.parcel_id, State.plan_id,
				State.required_material_units, State.delivered_material_units, State.total_milestones,
				State.completed_milestones, State.settled_milestones, State.milestone_payout_cents,
				State.defects, State.inspection_passed, State.accepted);
		}

		void Field(ClinicState& State)
		{
			(*this)(State.clinic_id, State.owner, State.wallet, State.public_coverage_wallet,
				State.supply_kits, State.rooms, State.revenue_cents);
		}

		void Field(ClinicAppointment& State)
		{
			(*this)(State.appt_id, State.clinic_id, State.patient, State.patient_wallet, State.room_index,
				State.patient_health_before, State.patient_health_after, State.fee_cents, State.consent_granted,
				State.use_public_coverage, State.completed, State.billed);
		}

		void Field(WarehouseState& State)
		{
			(*this)(State.warehouse_id, State.owner, State.wallet, State.capacity_units, State.bins);
		}

		void Field(ShipmentManifest& State)
		{
			(*this)(State.manifest_id, State.warehouse_id, State.buyer, State.buyer_wallet, State.destination_site,
				State.item_id, State.qty, State.freight_fee_cents, State.picked, State.dispatched, State.delivered);
		}

		void Field(AgencyCaseRecord& State)
		{
			(*this)(State.case_id, State.agency, State.assigned_officer, State.reviewer, State.subject_firm_id,
				State.tax_period, State.discrepancy_cents, State.evidence_count, State.referred,
				State.permit_audit_passed, State.status);
		}

		void Field(ScenarioSession& State)
		{
			(*this)(State.session_id, State.participant, State.participant_wallet, State.reserve_wallet,
				State.is_crisis_response, State.opted_in, State.completed, State.aborted, State.reward_cents, State.cooldown_until);
		}

		void Field(BankLoanRecord& State)
		{
			(*this)(State.loan_id, State.borrower, State.borrower_wallet, State.lender_wallet, State.principal_cents,
				State.remaining_cents, State.rate_bps, State.missed_payments, State.restructured, State.active);
		}
	};
}

bool CountyBusinessCheckpoint::Capture(county::sim::BusinessSnapshot Businesses, county::sim::CountyDomainsSnapshot Domains, TArray<uint8>& OutBytes)
{
	OutBytes.Reset();
	FMemoryWriter Writer(OutBytes, true);
	uint32 Version = FormatVersion;
	Writer << Version;
	FStateArchive Fields(Writer);
	Fields(Businesses, Domains);
	return !Writer.IsError() && Writer.Tell() <= MaxSnapshotBytes;
}

bool CountyBusinessCheckpoint::Restore(const TArray<uint8>& Bytes, county::sim::BusinessSnapshot& OutBusinesses,
	county::sim::CountyDomainsSnapshot& OutDomains)
{
	if (Bytes.IsEmpty() || Bytes.Num() > MaxSnapshotBytes)
	{
		return false;
	}
	FMemoryReader Reader(Bytes, true);
	uint32 Version = 0;
	Reader << Version;
	if (Reader.IsError() || Version != FormatVersion)
	{
		return false;
	}

	county::sim::BusinessSnapshot Businesses;
	county::sim::CountyDomainsSnapshot Domains;
	FStateArchive Fields(Reader);
	Fields(Businesses, Domains);
	if (Reader.IsError() || Reader.Tell() != Bytes.Num())
	{
		return false;
	}
	OutBusinesses = std::move(Businesses);
	OutDomains = std::move(Domains);
	return true;
}
