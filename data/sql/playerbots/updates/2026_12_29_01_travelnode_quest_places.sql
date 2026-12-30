-- Three places of quests with a way on foot that the search of a bot does not find: Elysa in the Alterac Mountains,
-- Ruul Snowhoof in Ashenvale, and Grimkor's Orb in Icecrown. The next start of the server makes the links.
DROP TEMPORARY TABLE IF EXISTS `travelnode_quest_place`;
CREATE TEMPORARY TABLE `travelnode_quest_place` (
  `nr` int NOT NULL,
  `name` varchar(255) NOT NULL,
  `map_id` mediumint NOT NULL,
  `x` float NOT NULL,
  `y` float NOT NULL,
  `z` float NOT NULL,
  PRIMARY KEY (`nr`)
);

INSERT INTO `travelnode_quest_place` (`nr`, `name`, `map_id`, `x`, `y`, `z`) VALUES
(1, 'Alterac Mountains Elysa', 0, 1228, -317, 48),
(2, 'Ashenvale Ruul Snowhoof', 1, 3347, -695, 160),
(3, 'Ashenvale way to Ruul Snowhoof', 1, 3413, -352, 135),
(4, 'Icecrown way to Grimkors Orb', 571, 7957.7, 2712.9, 534.5);

SET @last := (SELECT MAX(`id`) FROM `playerbots_travelnode`);
INSERT INTO `playerbots_travelnode` (`id`, `name`, `map_id`, `x`, `y`, `z`, `linked`)
SELECT @last + ROW_NUMBER() OVER (ORDER BY `c`.`nr`), `c`.`name`, `c`.`map_id`, `c`.`x`, `c`.`y`, `c`.`z`, 0
FROM `travelnode_quest_place` `c`
WHERE NOT EXISTS (SELECT 1 FROM `playerbots_travelnode` `n`
                  WHERE `n`.`map_id` = `c`.`map_id` AND `n`.`name` = `c`.`name`);

DROP TEMPORARY TABLE IF EXISTS `travelnode_quest_place`;
