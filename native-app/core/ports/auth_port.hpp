// Authentication port: sign-in lifecycle, session restore and profile.
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "domain/auth.hpp"
#include "domain/errors.hpp"
#include "domain/player_profile.hpp"

namespace xs::ports {

class AuthPort {
public:
    using CodeCallback = std::function<void(const SignInRequest &)>;
    using CancelCheck = std::function<bool()>;

    virtual ~AuthPort() = default;
    virtual bool has_session() const = 0;
    // Interactive device-code sign-in; returns the completed session or a domain error.
    virtual Result<AuthSession> sign_in(const CodeCallback &on_code, const CancelCheck &cancelled) = 0;
    virtual Result<AuthSession> restore_session() = 0;
    virtual Result<PlayerProfile> profile() = 0;
    virtual void sign_out() = 0;
    // Clears in-memory credentials and reloads the persisted session for the current storage scope.
    virtual void reload_session() {}
    // Menu label for the remaining cloud playtime (blocking; empty when unknown).
    // nullopt when the request failed; empty when the account has no playtime to show.
    virtual std::optional<std::string> cloud_playtime_label() { return std::string(); }
    // Seconds left as of the last cloud_playtime_label() call: -1 unknown, -2 unlimited.
    virtual int cloud_playtime_seconds() const { return -1; }
    // Whether that answer means sessions are free and ad-supported.
    virtual bool cloud_playtime_free() const { return false; }
    // False when the account/region can only use Remote Play (xHome) without Cloud Gaming.
    virtual bool cloud_available() const { return true; }
    // True only when Cloud Gaming is confirmed unavailable for this account's region.
    virtual bool cloud_region_unavailable() const { return false; }
    // Cloud region preference used by settings; defaults are no-ops for accounts without regions.
    virtual std::vector<std::string> cloud_regions() const { return {}; }
    virtual std::string selected_cloud_region() const { return {}; }
    virtual std::string selected_console_region() const { return {}; }
    virtual void set_preferred_region(const std::string &) {}
    virtual void set_region_bypass(const std::string &) {}
    // Like set_region_bypass, for a sign-in already in progress; must not block on it.
    virtual void choose_sign_in_region_bypass(const std::string &) {}
};

}  // namespace xs::ports
