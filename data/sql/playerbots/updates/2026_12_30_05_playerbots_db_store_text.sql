-- #########################################################
-- Playerbots - Room for long lists in the settings of a bot,
-- for example the items of "keep" and "ll"
-- #########################################################

ALTER TABLE `playerbots_db_store` MODIFY COLUMN `value` TEXT DEFAULT NULL;
