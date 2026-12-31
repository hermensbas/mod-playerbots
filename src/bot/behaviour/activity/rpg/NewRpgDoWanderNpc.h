/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGDOWANDERNPC_H
#define PLAYERBOTS_NEWRPGDOWANDERNPC_H

#include "Duration.h"
#include "NewRpgBaseAction.h"

/// The bot visits the people in a town: vendors, trainers and others.
class NewRpgDoWanderNpcAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg move npcs" of a bot.
    NewRpgDoWanderNpcAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg move npcs") {}
    /// Goes from one to the next, and does something with each: quests, sales, repairs, learning.
    bool Execute(Event event) override;

private:
    /// The vendor, the trainer or the mailbox at the place that the bot travelled to.
    ObjectGuid FindVendor(WorldPosition const& place, uint32 services = 0, GuidSet const* visited = nullptr);
    /// Makes this inn its home, when the old one is far away.
    void SetHome(Creature* innkeeper);
    /// Is this near enough to its player?
    bool IsNearPlayer(ObjectGuid guid);
    /// Are there enough bots around this one already?
    bool IsCrowded(ObjectGuid guid);
    /// A mailbox near the bot.
    ObjectGuid FindMailbox();
    /// Where the bot has something to do: it sells, repairs, learns or takes its mail there. Empty without such a
    /// place.
    ObjectGuid ChooseUseful(GuidVector const& npcs, GuidSet const& visited);
    /// The lottery for a bot at an inn (RpgStatusProbWeight.GoInnOrVillage.*): a mailbox, or nothing for some NPC. Or
    /// it hangs around or makes something, and `data.kind` tells which.
    ObjectGuid ChooseAtInn(NewRpgInfo::DoWanderNpc& data);
    /// Whether it still does that.
    bool HangAround(NewRpgInfo::DoWanderNpc& data);
};

#endif
