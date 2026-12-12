#include "CountySimCore/Types.h"

#include <limits>

namespace county::sim {
namespace {

constexpr int hex_value(char value) noexcept {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

constexpr bool is_definition_character(char value) noexcept {
    return (value >= 'a' && value <= 'z') ||
           (value >= '0' && value <= '9') || value == '_' || value == '-' || value == '.';
}

} // namespace

std::optional<EntityId> EntityId::parse(std::string_view text) {
    if (text.size() != 36 || text[8] != '-' || text[13] != '-' ||
        text[18] != '-' || text[23] != '-') {
        return std::nullopt;
    }

    Bytes bytes{};
    std::size_t byte_index = 0;
    int high_nibble = -1;
    for (const char value : text) {
        if (value == '-') continue;
        const int decoded = hex_value(value);
        if (decoded < 0) return std::nullopt;
        if (high_nibble < 0) {
            high_nibble = decoded;
        } else {
            if (byte_index >= bytes.size()) return std::nullopt;
            bytes[byte_index++] = static_cast<std::uint8_t>((high_nibble << 4) | decoded);
            high_nibble = -1;
        }
    }

    if (byte_index != bytes.size() || high_nibble >= 0) return std::nullopt;
    return EntityId(bytes);
}

std::string EntityId::to_string() const {
    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(36);
    for (std::size_t index = 0; index < bytes_.size(); ++index) {
        if (index == 4 || index == 6 || index == 8 || index == 10) result.push_back('-');
        const auto byte = bytes_[index];
        result.push_back(hex[byte >> 4]);
        result.push_back(hex[byte & 0x0f]);
    }
    return result;
}

std::optional<DefinitionId> DefinitionId::parse(std::string_view text) {
    if (text.empty() || text.size() > 96 || text.front() == '.' || text.back() == '.') {
        return std::nullopt;
    }

    bool has_namespace_separator = false;
    char previous = '\0';
    for (const char value : text) {
        if (!is_definition_character(value)) return std::nullopt;
        if (value == '.' && previous == '.') return std::nullopt;
        has_namespace_separator = has_namespace_separator || value == '.';
        previous = value;
    }

    if (!has_namespace_separator) return std::nullopt;
    return DefinitionId(std::string(text));
}

std::optional<Money> Money::checked_add(Money lhs, Money rhs) noexcept {
    const auto left = lhs.amount_;
    const auto right = rhs.amount_;
    if (right > 0 && left > std::numeric_limits<std::int64_t>::max() - right) return std::nullopt;
    if (right < 0 && left < std::numeric_limits<std::int64_t>::min() - right) return std::nullopt;
    return Money(left + right);
}

std::optional<Money> Money::checked_subtract(Money lhs, Money rhs) noexcept {
    if (rhs.amount_ == std::numeric_limits<std::int64_t>::min()) {
        if (lhs.amount_ >= 0) return std::nullopt;
        return Money(lhs.amount_ - rhs.amount_);
    }
    return checked_add(lhs, Money(-rhs.amount_));
}

std::optional<Money> Money::checked_multiply(Money amount, std::int64_t quantity) noexcept {
    const auto value = amount.amount_;
    if (value == 0 || quantity == 0) return Money(0);
    if ((value == -1 && quantity == std::numeric_limits<std::int64_t>::min()) ||
        (quantity == -1 && value == std::numeric_limits<std::int64_t>::min())) {
        return std::nullopt;
    }
    if (value > 0) {
        if (quantity > 0 && value > std::numeric_limits<std::int64_t>::max() / quantity) return std::nullopt;
        if (quantity < 0 && quantity < std::numeric_limits<std::int64_t>::min() / value) return std::nullopt;
    } else {
        if (quantity > 0 && value < std::numeric_limits<std::int64_t>::min() / quantity) return std::nullopt;
        if (quantity < 0 && value < std::numeric_limits<std::int64_t>::max() / quantity) return std::nullopt;
    }
    return Money(value * quantity);
}

std::optional<Money> Money::tax_half_up(Money taxable, std::uint16_t rate_basis_points) noexcept {
    if (taxable.amount_ < 0 || rate_basis_points > 10'000) return std::nullopt;

    constexpr std::int64_t divisor = 10'000;
    const auto whole = taxable.amount_ / divisor;
    const auto remainder = taxable.amount_ % divisor;
    const auto major = whole * rate_basis_points;
    const auto minor_numerator = remainder * rate_basis_points + divisor / 2;
    const auto minor = minor_numerator / divisor;
    if (major > std::numeric_limits<std::int64_t>::max() - minor) return std::nullopt;
    return Money(major + minor);
}

std::optional<Quantity> Quantity::make(std::int64_t units) noexcept {
    if (units < 0) return std::nullopt;
    return Quantity(units);
}

std::optional<Quantity> Quantity::checked_add(Quantity lhs, Quantity rhs) noexcept {
    if (lhs.units_ > std::numeric_limits<std::int64_t>::max() - rhs.units_) return std::nullopt;
    return Quantity(lhs.units_ + rhs.units_);
}

std::optional<Quantity> Quantity::checked_subtract(Quantity lhs, Quantity rhs) noexcept {
    if (rhs.units_ > lhs.units_) return std::nullopt;
    return Quantity(lhs.units_ - rhs.units_);
}

std::optional<SimTime> SimTime::make(std::int64_t seconds_since_epoch) noexcept {
    if (seconds_since_epoch < 0) return std::nullopt;
    return SimTime(seconds_since_epoch);
}

std::optional<SimTime> SimTime::checked_advance(std::int64_t delta_seconds) const noexcept {
    if (delta_seconds < 0 || seconds_ > std::numeric_limits<std::int64_t>::max() - delta_seconds) {
        return std::nullopt;
    }
    return SimTime(seconds_ + delta_seconds);
}

} // namespace county::sim
