/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PlayerbotsDatabase.h"

#include "MySQLPreparedStatement.h"

PlayerbotsDatabasePool PlayerbotsDatabase;

void PlayerbotsDatabaseConnection::DoPrepareStatements()
{
    if (!m_reconnecting)
    {
        m_stmts.resize(MAX_PLAYERBOTS_STATEMENTS);
    }

    PrepareStatement(PLAYERBOTS_SEL_CUSTOM_STRATEGY_BY_OWNER,
                     "SELECT DISTINCT name FROM playerbots_custom_strategy WHERE owner = ?", CONNECTION_SYNCH);
    PrepareStatement(
        PLAYERBOTS_SEL_CUSTOM_STRATEGY_BY_OWNER_AND_NAME,
        "SELECT idx, action_line FROM playerbots_custom_strategy WHERE owner = ? AND name = ? ORDER BY idx",
        CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_SEL_CUSTOM_STRATEGY_BY_OWNER_AND_NAME_AND_IDX,
                     "SELECT action_line FROM playerbots_custom_strategy WHERE owner = ? AND name = ? AND idx = ?",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_DEL_CUSTOM_STRATEGY,
                     "DELETE FROM playerbots_custom_strategy WHERE name = ? AND owner = ? AND idx = ?",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_UPD_CUSTOM_STRATEGY,
                     "UPDATE playerbots_custom_strategy SET action_line = ? WHERE name = ? AND owner = ? AND idx = ?",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_INS_CUSTOM_STRATEGY,
                     "INSERT INTO playerbots_custom_strategy (name, owner, idx, action_line) VALUES (?, ?, ?, ?)",
                     CONNECTION_SYNCH);

    PrepareStatement(PLAYERBOTS_SEL_DB_STORE, "SELECT `key`,`value` FROM `playerbots_db_store` WHERE `guid` = ?",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_DEL_DB_STORE,
                     "DELETE FROM `playerbots_db_store` WHERE `guid` = ? AND `key` NOT LIKE '%:%'", CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_INS_DB_STORE,
                     "INSERT INTO `playerbots_db_store` (`guid`, `key`, `value`) VALUES (?, ?, ?)", CONNECTION_SYNCH);

    PrepareStatement(PLAYERBOTS_SEL_RANDOM_BOTS_VALUE, "SELECT value FROM playerbots_random_bots WHERE event = ?",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_SEL_RANDOM_BOTS_BY_OWNER_AND_EVENT,
                     "SELECT bot FROM playerbots_random_bots WHERE owner = ? AND event = ?", CONNECTION_SYNCH);
    PrepareStatement(
        PLAYERBOTS_SEL_RANDOM_BOTS_BY_OWNER_AND_BOT,
        "SELECT `event`, `value`, `time`, validIn, `data` FROM playerbots_random_bots WHERE owner = ? AND bot = ?",
        CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_INS_RANDOM_BOTS,
                     "INSERT INTO playerbots_random_bots (owner, bot, `time`, validIn, event, `value`, `data`) VALUES "
                     "(?, ?, ?, ?, ?, ?, ?)",
                     CONNECTION_BOTH);
    PrepareStatement(PLAYERBOTS_DEL_RANDOM_BOTS, "DELETE FROM playerbots_random_bots", CONNECTION_BOTH);
    PrepareStatement(PLAYERBOTS_DEL_RANDOM_BOTS_BY_OWNER_AND_EVENT,
                     "DELETE FROM playerbots_random_bots WHERE owner = ? AND bot = ? AND event = ?", CONNECTION_BOTH);

    PrepareStatement(PLAYERBOTS_SEL_RARITY_CACHE, "SELECT item, rarity FROM playerbots_rarity_cache", CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_INS_RARITY_CACHE, "INSERT INTO playerbots_rarity_cache (item, rarity) VALUES (?, ?)",
                     CONNECTION_BOTH);

    PrepareStatement(PLAYERBOTS_SEL_TRAVELNODE,
                     "SELECT id, name, map_id, x, y, z, linked, origin FROM playerbots_travelnode", CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_INS_TRAVELNODE,
                     "INSERT INTO `playerbots_travelnode` (`id`, `name`, `map_id`, `x`, `y`, `z`, `linked`, `origin`) "
                     "VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
                     CONNECTION_BOTH);
    PrepareStatement(PLAYERBOTS_DEL_TRAVELNODE, "DELETE FROM playerbots_travelnode", CONNECTION_BOTH);

    PrepareStatement(PLAYERBOTS_SEL_TRAVELNODE_LINK,
                     "SELECT node_id, to_node_id,type,object,distance,swim_distance, extra_cost,calculated, "
                     "max_creature_0,max_creature_1,max_creature_2 FROM playerbots_travelnode_link",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_INS_TRAVELNODE_LINK,
                     "INSERT INTO `playerbots_travelnode_link` (`node_id`, "
                     "`to_node_id`,`type`,`object`,`distance`,`swim_distance`, `extra_cost`,`calculated`, "
                     "`max_creature_0`,`max_creature_1`,`max_creature_2`) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                     CONNECTION_BOTH);
    PrepareStatement(PLAYERBOTS_DEL_TRAVELNODE_LINK, "DELETE FROM playerbots_travelnode_link", CONNECTION_BOTH);

    PrepareStatement(PLAYERBOTS_SEL_TRAVELNODE_PATH,
                     "SELECT node_id, to_node_id, nr, map_id, x, y, z FROM playerbots_travelnode_path order by "
                     "node_id, to_node_id, nr",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_DEL_TRAVELNODE_PATH, "DELETE FROM playerbots_travelnode_path", CONNECTION_BOTH);

    PrepareStatement(PLAYERBOTS_SEL_ACCOUNT_KEY,
                     "SELECT security_key FROM playerbots_account_keys WHERE account_id = ?", CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_REP_ACCOUNT_KEY,
                     "REPLACE INTO playerbots_account_keys (account_id, security_key) VALUES (?, ?)", CONNECTION_BOTH);

    PrepareStatement(PLAYERBOTS_SEL_ACCOUNT_LINK,
                     "SELECT 1 FROM playerbots_account_links WHERE account_id = ? AND linked_account_id = ?",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_SEL_ACCOUNT_LINKS_BY_ACCOUNT,
                     "SELECT linked_account_id FROM playerbots_account_links WHERE account_id = ?", CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_INS_ACCOUNT_LINK,
                     "INSERT IGNORE INTO playerbots_account_links (account_id, linked_account_id) VALUES (?, ?)",
                     CONNECTION_BOTH);
    PrepareStatement(PLAYERBOTS_DEL_ACCOUNT_LINK,
                     "DELETE FROM playerbots_account_links WHERE (account_id = ? AND linked_account_id = ?) OR "
                     "(account_id = ? AND linked_account_id = ?)",
                     CONNECTION_BOTH);

    PrepareStatement(PLAYERBOTS_SEL_ACCOUNT_TYPE, "SELECT account_id, account_type FROM playerbots_account_type",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_SEL_ACCOUNT_TYPE_COUNT_BY_TYPE,
                     "SELECT account_type, COUNT(*) FROM playerbots_account_type GROUP BY account_type",
                     CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_SEL_ACCOUNT_TYPE_COUNT_BY_TYPES,
                     "SELECT COUNT(*) FROM playerbots_account_type WHERE account_type IN (?, ?)", CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_INS_ACCOUNT_TYPE,
                     "INSERT INTO playerbots_account_type (account_id, account_type) VALUES (?, ?) ON DUPLICATE KEY "
                     "UPDATE account_type = account_type",
                     CONNECTION_SYNCH);
    PrepareStatement(
        PLAYERBOTS_UPD_ACCOUNT_TYPE,
        "UPDATE playerbots_account_type SET account_type = ?, assignment_date = NOW() WHERE account_id = ?",
        CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_UPD_ACCOUNT_TYPE_UNASSIGN,
                     "UPDATE playerbots_account_type SET account_type = 0 WHERE account_type = ?", CONNECTION_SYNCH);
    PrepareStatement(PLAYERBOTS_DEL_ACCOUNT_TYPE, "DELETE FROM playerbots_account_type", CONNECTION_SYNCH);

    PrepareStatement(PLAYERBOTS_SEL_BIS_GEAR,
                     "SELECT class, tab, slot, faction, auto_gear_score_limit, item_id FROM playerbots_bis_gear",
                     CONNECTION_SYNCH);

    PrepareStatement(PLAYERBOTS_SEL_PREFERRED_MOUNTS, "SELECT guid, spellid, type FROM playerbots_preferred_mounts",
                     CONNECTION_SYNCH);

    PrepareStatement(PLAYERBOTS_DEL_RANDOM_BOTS_BY_EVENT, "DELETE FROM playerbots_random_bots WHERE event = ?",
                     CONNECTION_SYNCH);

    PrepareStatement(PLAYERBOTS_SEL_TEXT_CHANCE, "SELECT name, probability FROM ai_playerbot_texts_chance",
                     CONNECTION_SYNCH);
}
PlayerbotsDatabaseConnection::PlayerbotsDatabaseConnection(MySQLConnectionInfo& connInfo) : MySQLConnection(connInfo) {}

PlayerbotsDatabaseConnection::PlayerbotsDatabaseConnection(ProducerConsumerQueue<SQLOperation*>* queue,
                                                           MySQLConnectionInfo& connInfo)
    : MySQLConnection(queue, connInfo)
{
}

PlayerbotsDatabaseConnection::~PlayerbotsDatabaseConnection() {}
