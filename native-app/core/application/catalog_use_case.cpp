#include "application/catalog_use_case.hpp"

#include <algorithm>
#include <cctype>

namespace xs::application {
namespace {

std::string lower_copy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool alpha_less(const Game *a, const Game *b) {
    const std::string la = lower_copy(a->name);
    const std::string lb = lower_copy(b->name);
    if (la != lb) return la < lb;
    return a->id < b->id;
}

bool default_less(const Game *a, const Game *b, bool recent_mode) {
    if (recent_mode && a->recent_rank != b->recent_rank) return a->recent_rank < b->recent_rank;
    return alpha_less(a, b);
}

}  // namespace

std::string normalize_search(const std::string &s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char c : s)
        if (std::isalnum(c)) out.push_back(static_cast<char>(std::tolower(c)));
    return out;
}

bool matches_filters(const Game &game, CatalogFilterMask filters, bool is_favorite) {
    if ((filters & catalog_filter::kRecent) && !game.recent) return false;
    if ((filters & catalog_filter::kGamePass) && !game.entitlement.game_pass) return false;
    if ((filters & catalog_filter::kCloudPlayable) && !game.cloud_playable) return false;
    if ((filters & catalog_filter::kFreeToPlay) && !game.entitlement.free_to_play) return false;
    if ((filters & catalog_filter::kOwned) && !game.entitlement.owned) return false;
    if ((filters & catalog_filter::kFavorites) && !is_favorite) return false;
    if ((filters & catalog_filter::kFreeClaim) && (game.entitlement.owned || !game.entitlement.free_to_play))
        return false;
    return true;
}

CatalogFacetCounts filter_facet_counts(const std::vector<Game> &games, const std::string &query,
                                       const std::unordered_set<GameId> &favorites) {
    CatalogFacetCounts counts;
    for (const auto &game : games) {
        if (!matches_query(game, "", query)) continue;
        counts.all++;
        if (game.recent) counts.recent++;
        if (game.entitlement.game_pass) counts.game_pass++;
        if (game.cloud_playable) counts.cloud_playable++;
        if (game.entitlement.free_to_play) counts.free_to_play++;
        if (game.entitlement.owned) counts.owned++;
        if (game.entitlement.free_to_play && !game.entitlement.owned) counts.free_claim++;
        if (favorites.count(game.id) != 0) counts.favorites++;
    }
    return counts;
}

namespace {
// Lower-case words of a title or query; roman numerals II-X become digits.
std::vector<std::string> search_words(const std::string &s) {
    static const char *const roman[] = {"ii", "iii", "iv", "v", "vi", "vii", "viii", "ix", "x"};
    std::vector<std::string> words;
    std::string word;
    const auto flush = [&] {
        for (int i = 0; i < 9; i++)
            if (word == roman[i]) word = std::to_string(i + 2);
        if (!word.empty()) words.push_back(word);
        word.clear();
    };
    for (unsigned char c : s) {
        if (std::isalnum(c)) word.push_back(static_cast<char>(std::tolower(c)));
        else if (c != '\'') flush();
    }
    flush();
    return words;
}

// One wrong, missing, extra or swapped letter.
bool one_typo(const std::string &a, const std::string &b) {
    size_t i = 0;
    while (i < a.size() && i < b.size() && a[i] == b[i]) i++;
    if (a.size() == b.size()) {
        if (i == a.size() || a.compare(i + 1, std::string::npos, b, i + 1, std::string::npos) == 0) return true;
        return i + 1 < a.size() && a[i] == b[i + 1] && a[i + 1] == b[i] &&
               a.compare(i + 2, std::string::npos, b, i + 2, std::string::npos) == 0;
    }
    if (a.size() + 1 == b.size()) return a.compare(i, std::string::npos, b, i + 1, std::string::npos) == 0;
    if (b.size() + 1 == a.size()) return b.compare(i, std::string::npos, a, i + 1, std::string::npos) == 0;
    return false;
}

// 0 = no match; higher is more relevant.
int search_score(const Game &game, const std::string &display_name, const std::string &query) {
    const std::string q = normalize_search(query);
    if (q.empty()) return 1;
    const std::string &name = display_name.empty() ? game.name : display_name;
    const std::string n = normalize_search(name);
    if (n == q) return 100;
    if (n.compare(0, q.size(), q) == 0) return 90;
    const std::vector<std::string> words = search_words(name);
    std::string initials;
    for (const auto &w : words) initials += std::isdigit(static_cast<unsigned char>(w[0])) ? w : w.substr(0, 1);
    if (q.size() >= 2 && initials.compare(0, q.size(), q) == 0) return 80;
    if (n.find(q) != std::string::npos) return 70;
    bool typo = false, all = true;
    for (const auto &part : search_words(query)) {
        bool found = false, close = false;
        for (const auto &w : words) {
            if (w.compare(0, part.size(), part) == 0) found = true;
            else if (part.size() >= 4 && (one_typo(part, w) || one_typo(part, w.substr(0, part.size())))) close = true;
        }
        if (!found && !close) all = false;
        else if (!found) typo = true;
    }
    if (all) return typo ? 40 : 60;
    return normalize_search(game.id).find(q) != std::string::npos ? 20 : 0;
}
}  // namespace

bool matches_query(const Game &game, const std::string &display_name, const std::string &query) {
    return search_score(game, display_name, query) > 0;
}

void mark_recent(std::vector<Game> &games, const std::vector<GameId> &ids) {
    for (auto &g : games) {
        g.recent = false;
        g.recent_rank = 0;
    }
    int rank = 0;
    for (const auto &id : ids) {
        for (auto &g : games) {
            if (g.id == id && !g.recent) {
                g.recent = true;
                g.recent_rank = rank++;
                break;
            }
        }
    }
}

void mark_recent_entries(std::vector<Game> &games, const std::vector<RecentlyPlayedEntry> &entries) {
    for (auto &g : games) {
        g.recent = false;
        g.recent_rank = 0;
    }
    int rank = 0;
    for (const auto &entry : entries) {
        for (auto &g : games) {
            if (g.id == entry.game_id && !g.recent) {
                g.recent = true;
                g.recent_rank = rank++;
                if (entry.last_played_epoch > g.last_played_epoch)
                    g.last_played_epoch = entry.last_played_epoch;
                break;
            }
        }
    }
}

std::vector<Game> merge_games(std::vector<std::vector<Game>> scopes) {
    std::vector<Game> merged;
    for (auto &scope : scopes)
        for (auto &game : scope) {
            bool dup = false;
            for (auto &existing : merged)
                if (existing.id == game.id) {
                    merge_game_record(existing, game);
                    dup = true;
                    break;
                }
            if (!dup) merged.push_back(std::move(game));
        }
    std::sort(merged.begin(), merged.end(), [](const Game &a, const Game &b) {
        std::string la = lower_copy(a.name), lb = lower_copy(b.name);
        if (la != lb) return la < lb;
        return a.id < b.id;
    });
    return merged;
}

Result<std::vector<Game>> CatalogUseCase::load(CatalogOffering offering) {
    auto first = catalog_.list_games(offering);
    if (!first) return Result<std::vector<Game>>::failure(first.error());
    if (offering == CatalogOffering::OwnedAndFree) return first;
    auto second = catalog_.list_games(CatalogOffering::OwnedAndFree);
    if (!second) return first;
    return merge_games({*first, *second});
}

Result<std::vector<Game>> CatalogUseCase::load_with_recent(CatalogOffering offering, int recent_limit) {
    auto loaded = load(offering);
    if (!loaded) return loaded;
    auto recent = catalog_.recently_played(recent_limit);
    if (recent) mark_recent_entries(*loaded, recent->entries);
    return loaded;
}

Result<std::vector<Game>> CatalogUseCase::load_home(int recent_limit) {
    auto data = catalog_.home_catalog(recent_limit);
    if (!data.game_pass_ok && !data.owned_and_free_ok)
        return Result<std::vector<Game>>::failure(data.game_pass_error);
    std::vector<std::vector<Game>> scopes;
    if (data.game_pass_ok) scopes.push_back(std::move(data.game_pass));
    if (data.owned_and_free_ok) scopes.push_back(std::move(data.owned_and_free));
    auto loaded = merge_games(std::move(scopes));
    mark_recent_entries(loaded, data.recent);
    return loaded;
}

std::vector<Game> filter_games(const std::vector<Game> &games, const CatalogQuery &q,
                               const std::unordered_set<GameId> &favorites) {
    const CatalogFilterMask effective_filters =
        q.filters | (q.favorites_only ? catalog_filter::kFavorites : catalog_filter::kAll);
    std::vector<const Game *> selected;
    selected.reserve(games.size());
    for (const auto &g : games) {
        const bool is_fav = favorites.count(g.id) != 0;
        if (matches_filters(g, effective_filters, is_fav) && (q.genre.empty() || g.genre == q.genre) &&
            matches_query(g, "", q.text)) {
            selected.push_back(&g);
        }
    }
    const bool recent_mode = (effective_filters & catalog_filter::kRecent) != 0;
    const LibrarySort sort = clamp_library_sort(static_cast<int>(q.sort));
    switch (sort) {
        case LibrarySort::Default:
            if (recent_mode) {
                std::sort(selected.begin(), selected.end(),
                          [](const Game *a, const Game *b) { return default_less(a, b, true); });
            } else {
                std::sort(selected.begin(), selected.end(), alpha_less);
            }
            break;
        case LibrarySort::Alphabetical:
            std::sort(selected.begin(), selected.end(), alpha_less);
            break;
        case LibrarySort::RecentlyAdded:
            std::sort(selected.begin(), selected.end(), [](const Game *a, const Game *b) {
                const bool a_known = a->added_rank >= 0;
                const bool b_known = b->added_rank >= 0;
                if (a_known != b_known) return a_known;
                if (a_known && a->added_rank != b->added_rank) return a->added_rank < b->added_rank;
                return alpha_less(a, b);
            });
            break;
        case LibrarySort::FavoritesFirst:
            std::sort(selected.begin(), selected.end(), [&](const Game *a, const Game *b) {
                const bool fa = favorites.count(a->id) != 0;
                const bool fb = favorites.count(b->id) != 0;
                if (fa != fb) return fa;
                if (fa) return alpha_less(a, b);
                return default_less(a, b, recent_mode);
            });
            break;
        case LibrarySort::OwnedFirst:
            std::sort(selected.begin(), selected.end(), [&](const Game *a, const Game *b) {
                if (a->entitlement.owned != b->entitlement.owned) return a->entitlement.owned;
                if (a->entitlement.owned) return alpha_less(a, b);
                return default_less(a, b, recent_mode);
            });
            break;
    }
    // While searching with the default order, best matches come first.
    if (sort == LibrarySort::Default && !normalize_search(q.text).empty())
        std::stable_sort(selected.begin(), selected.end(), [&](const Game *x, const Game *y) {
            return search_score(*x, "", q.text) > search_score(*y, "", q.text);
        });
    std::vector<Game> out;
    out.reserve(selected.size());
    for (const Game *g : selected) out.push_back(*g);
    return out;
}

std::vector<Game> select_home_featured(const std::vector<Game> &games,
                                       const std::unordered_set<GameId> &favorites,
                                       size_t max_count) {
    std::vector<Game> out;
    if (max_count == 0) return out;
    out.reserve(max_count);

    // Collect the top-5 playable recently-played IDs already displayed in Jump Back In.
    std::vector<const Game *> recents;
    for (const auto &g : games)
        if (g.recent && g.cloud_playable) recents.push_back(&g);
    std::sort(recents.begin(), recents.end(),
              [](const Game *a, const Game *b) { return default_less(a, b, true); });
    std::unordered_set<GameId> top_jump_ids;
    for (size_t i = 0; i < recents.size() && i < 5u; ++i) top_jump_ids.insert(recents[i]->id);

    std::unordered_set<GameId> added;
    auto push_if_new = [&](const Game &g) {
        if (out.size() >= max_count) return;
        if (added.insert(g.id).second) out.push_back(g);
    };

    // Pin favorited cloud-playable titles not already visible in Jump Back In first (A-Z).
    if (!favorites.empty()) {
        std::vector<const Game *> fav_named;
        std::vector<const Game *> fav_unnamed;
        for (const auto &g : games) {
            if (!g.cloud_playable || favorites.count(g.id) == 0 || top_jump_ids.count(g.id) != 0) continue;
            if (game_has_display_name(g)) fav_named.push_back(&g);
            else fav_unnamed.push_back(&g);
        }
        std::sort(fav_named.begin(), fav_named.end(), alpha_less);
        std::sort(fav_unnamed.begin(), fav_unnamed.end(), alpha_less);
        for (const Game *g : fav_named) push_if_new(*g);
        for (const Game *g : fav_unnamed) push_if_new(*g);
    }

    for (const auto &g : games) {
        if (out.size() >= max_count) break;
        if (g.cloud_playable && !g.recent && game_has_display_name(g)) push_if_new(g);
    }
    if (out.size() < max_count) {
        for (const auto &g : games) {
            if (out.size() >= max_count) break;
            if (g.cloud_playable && !g.recent && !game_has_display_name(g)) push_if_new(g);
        }
    }
    if (out.empty()) {
        for (const auto &g : games) {
            if (out.size() >= max_count) break;
            if (g.cloud_playable && favorites.count(g.id) != 0) push_if_new(g);
        }
        for (const auto &g : games) {
            if (out.size() >= max_count) break;
            if (g.cloud_playable) push_if_new(g);
        }
    }
    return out;
}

std::vector<Game> CatalogUseCase::query(const std::vector<Game> &games, const CatalogQuery &q,
                                        const std::unordered_set<GameId> &favorites) const {
    return filter_games(games, q, favorites);
}

}  // namespace xs::application
