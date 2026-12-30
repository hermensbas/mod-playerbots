-- #########################################################
-- Playerbots - The characters of real accounts are no bots
-- any more, so accounts are not linked. No account and no
-- character changes.
-- #########################################################

DROP TABLE IF EXISTS `playerbots_account_links`;
DROP TABLE IF EXISTS `playerbots_account_keys`;

DELETE FROM `ai_playerbot_texts` WHERE `name` IN ('bis_altbot_refused_error', 'autogear_altbot_refused_error');
DELETE FROM `ai_playerbot_texts_chance` WHERE `name` IN ('bis_altbot_refused_error', 'autogear_altbot_refused_error');
