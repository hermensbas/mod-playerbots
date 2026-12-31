/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RANDOMPLAYERBOTFACTORY_H
#define PLAYERBOTS_RANDOMPLAYERBOTFACTORY_H

#include "ArenaTeam.h"
#include "Battleground.h"
#include "Common.h"
#include "DBCEnums.h"
#include "SharedDefines.h"
#include <atomic>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

class Player;
class WorldSession;

/// Makes the accounts and characters of the bots of the world, with their names and looks.
class RandomPlayerbotFactory
{
public:
    enum class NameRaceAndGender : uint8
    {
        // Generic is the category used for human & undead
        GenericMale = 0,
        GenericFemale,
        GnomeMale,
        GnomeFemale,
        DwarfMale,
        DwarfFemale,
        NightelfMale,
        NightelfFemale,
        DraeneiMale,
        DraeneiFemale,
        OrcMale,
        OrcFemale,
        TrollMale,
        TrollFemale,
        TaurenMale,
        TaurenFemale,
        BloodelfMale,
        BloodelfFemale
    };

    /// The list of names for this race and gender.
    static constexpr NameRaceAndGender CombineRaceAndGender(uint8 race, uint8 gender);

    /// Nothing to set: all functions are static.
    RandomPlayerbotFactory() {};
    /// Nothing to clean up.
    virtual ~RandomPlayerbotFactory() {}

    /// Without a wanted race it takes one by chance.
    Player* CreateRandomBot(WorldSession* session, uint8 cls,
                            std::unordered_map<NameRaceAndGender, std::vector<std::string>>& names,
                            uint8 wantedRace = 0);
    /// Makes the accounts and characters that are missing, or deletes all when the settings say so.
    static void CreateRandomBots();
    /// All accounts that CreateRandomBots made: the name is the prefix and a number.
    static std::vector<uint32> FindBotAccounts();
    /// A name for a guild that nobody uses, or an empty text.
    static std::string const CreateRandomGuildName();
    /// How many accounts the bots need, by the settings.
    static uint32 CalculateTotalAccountCount();
    /// How many characters of an account can come online: fewer without death knights.
    static uint32 CalculateAvailableCharsPerAccount();
    /// Is there such a class for this race in this expansion?
    static bool IsValidRaceClassCombination(uint8 race, uint8 class_, uint32 expansion);
    /// Looks whether the tables with names have a column for the language of the server.
    static void LoadLocalizedNameColumns();
    /// The column with the names of guilds in the language of the server.
    static std::string GetGuildNameSelector(std::string const& column);
    /// The column with the names of arena teams in the language of the server.
    static std::string GetArenaTeamNameSelector(std::string const& column);

    // Arena team management
    /// Puts the bot in a team when it has none. From level 70 on.
    static void AssignBotToArenaTeam(Player* bot);
    /// Both levels are in the same arena bracket (a team can only queue when all its members are in the captain's)
    static bool SameArenaBracket(uint8 level, uint8 otherLevel);
    /// Deletes all arena teams of the random bots.
    static void DeleteBotArenaTeams();
    /// How many teams of this size the bots have.
    static uint32 GetBotArenaTeamCount(ArenaType type);
    /// Reads the teams that are there, and the names that are free.
    static void LoadArenaTeamData();

private:
    friend class ArenaTeamAssignOperation;

    /// Chooses class and race by the chances of the settings.
    static std::pair<uint8, uint8> ChooseClassAndRace();
    /// A name that nobody has. Makes one up when the list is empty.
    std::string const CreateRandomBotName(NameRaceAndGender raceAndGender);

    /// May this bot be in a team: a random bot without a player?
    static bool IsEligibleForBotArenaTeam(Player* bot);
    /// Puts the bot in a team that has room, or makes a new one.
    static void AssignBotToArenaTeamInternal(Player* bot);
    /// The teams of this side with room, and with a captain of about this level.
    static void CollectJoinableBotArenaTeams(ArenaType type, TeamId faction, uint8 level, std::vector<ArenaTeam*>& out);
    /// Makes a team with this bot as captain.
    static void CreateBotArenaTeam(Player* bot, ArenaType type);
    /// Is the captain of this team a random bot?
    static bool IsBotArenaTeam(ArenaTeam const* team);
    /// Takes a free name for a team, or an empty text.
    static std::string CreateRandomArenaTeamName();
    /// The column in the language of the server, and the English one when it is empty.
    static std::string GetLocalizedNameSelector(bool localized, std::string const& column);

    static inline std::vector<std::string> _availableArenaTeamNames;
    static inline std::map<ArenaType, std::vector<uint32>> _botArenaTeamRegistry;
    static inline std::map<ArenaType, uint32> _configTargets;
    // Whether the name table has a column for the default DBC locale
    static inline std::atomic<bool> _guildNamesLocalized{false};
    static inline std::atomic<bool> _arenaTeamNamesLocalized{false};
};

#endif
