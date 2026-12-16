#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace county::sim {

class COUNTYSIMCORE_API EntityId {
public:
    using Bytes = std::array<std::uint8_t, 16>;

    constexpr EntityId() = default;
    explicit constexpr EntityId(Bytes bytes) : bytes_(bytes) {}

    [[nodiscard]] static std::optional<EntityId> parse(std::string_view text);
    [[nodiscard]] std::string to_string() const;
    [[nodiscard]] constexpr bool is_nil() const noexcept {
        for (const auto byte : bytes_) {
            if (byte != 0) return false;
        }
        return true;
    }
    [[nodiscard]] constexpr const Bytes& bytes() const noexcept { return bytes_; }

    auto operator<=>(const EntityId&) const = default;

private:
    Bytes bytes_{};
};

class COUNTYSIMCORE_API DefinitionId {
public:
    [[nodiscard]] static std::optional<DefinitionId> parse(std::string_view text);
    [[nodiscard]] const std::string& value() const noexcept { return value_; }
    auto operator<=>(const DefinitionId&) const = default;

private:
    explicit DefinitionId(std::string value) : value_(std::move(value)) {}
    std::string value_;
};

class COUNTYSIMCORE_API Money {
public:
    // Values are signed minor units. Wallet and invoice rules decide whether
    // negative values are valid in a particular operation.
    constexpr Money() = default;
    [[nodiscard]] static constexpr Money from_minor_units(std::int64_t amount) {
        return Money(amount);
    }
    [[nodiscard]] constexpr std::int64_t minor_units() const noexcept { return amount_; }

    [[nodiscard]] static std::optional<Money> checked_add(Money lhs, Money rhs) noexcept;
    [[nodiscard]] static std::optional<Money> checked_subtract(Money lhs, Money rhs) noexcept;
    [[nodiscard]] static std::optional<Money> checked_multiply(Money amount, std::int64_t quantity) noexcept;
    [[nodiscard]] static std::optional<Money> tax_half_up(Money taxable, std::uint16_t rate_basis_points) noexcept;

    auto operator<=>(const Money&) const = default;

private:
    explicit constexpr Money(std::int64_t amount) : amount_(amount) {}
    std::int64_t amount_ = 0;
};

class COUNTYSIMCORE_API Quantity {
public:
    constexpr Quantity() = default;
    [[nodiscard]] static std::optional<Quantity> make(std::int64_t units) noexcept;
    [[nodiscard]] constexpr std::int64_t units() const noexcept { return units_; }

    [[nodiscard]] static std::optional<Quantity> checked_add(Quantity lhs, Quantity rhs) noexcept;
    [[nodiscard]] static std::optional<Quantity> checked_subtract(Quantity lhs, Quantity rhs) noexcept;

    auto operator<=>(const Quantity&) const = default;

private:
    explicit constexpr Quantity(std::int64_t units) : units_(units) {}
    std::int64_t units_ = 0;
};

class COUNTYSIMCORE_API SimTime {
public:
    constexpr SimTime() = default;
    [[nodiscard]] static std::optional<SimTime> make(std::int64_t seconds_since_epoch) noexcept;
    [[nodiscard]] constexpr std::int64_t seconds() const noexcept { return seconds_; }
    [[nodiscard]] std::optional<SimTime> checked_advance(std::int64_t delta_seconds) const noexcept;
    auto operator<=>(const SimTime&) const = default;

private:
    explicit constexpr SimTime(std::int64_t seconds) : seconds_(seconds) {}
    std::int64_t seconds_ = 0;
};

// Starter kit modules (CON-02). Bill items are DefinitionIds in ITEM_CATALOG.
enum class ModuleKind : std::uint8_t {
    Foundation,
    Floor,
    Wall,
    DoorFrame,
    Roof,
};

[[nodiscard]] std::string_view to_string(ModuleKind kind) noexcept;

using Revision = std::uint64_t;

} // namespace county::sim
