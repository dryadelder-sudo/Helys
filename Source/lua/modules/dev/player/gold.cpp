#ifdef _DEBUG
#include "lua/modules/dev/player/gold.hpp"

#include <cstdint>
#include <optional>
#include <string>

#include <sol/sol.hpp>

#include "items.h"
#include "inv.h"
#include "lua/metadoc.hpp"
#include "player.h"

namespace devilution {
namespace {

std::string DebugCmdGiveGoldCheat(std::optional<int64_t> amount)
{
    Player &player = *MyPlayer;
    const int64_t requested = amount.value_or(RoomForGold());
    if (requested <= 0) return "amount must be positive";
    const int64_t added = requested - AddGoldToInventory(player, requested);
    return StrCat("Set your gold to ", player._pGold, ", added ", added, ".");
}

std::string DebugCmdTakeGoldCheat(std::optional<int64_t> amount)
{
    Player &player = *MyPlayer;
    const int64_t before = CalculateGold(player);
    int64_t remaining = std::min(before, amount.value_or(before));
    if (remaining <= 0) return "amount must be positive";
    for (int i = 0; i < player._pNumInv && remaining > 0;) {
        Item &item = player.InvList[i];
        if (!item.isGold()) { ++i; continue; }
        const int64_t taken = std::min(remaining, item._ivalue);
        remaining -= taken;
        item._ivalue -= taken;
        if (item._ivalue == 0) player.RemoveInvItem(i);
        else { SetPlrHandGoldCurs(item); ++i; }
    }
    player._pGold = CalculateGold(player);
    return StrCat("Set your gold to ", player._pGold, ", removed ", before - player._pGold, ".");
}

} // namespace

sol::table LuaDevPlayerGoldModule(sol::state_view &lua)
{
	sol::table table = lua.create_table();
	LuaSetDocFn(table, "give", "(amount: number = MAX)", "Gives the player gold.", &DebugCmdGiveGoldCheat);
	LuaSetDocFn(table, "take", "(amount: number = MAX)", "Takes the player's gold away.", &DebugCmdTakeGoldCheat);
	return table;
}

} // namespace devilution
#endif // _DEBUG
