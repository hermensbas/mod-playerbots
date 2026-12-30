-- Walk links that are a portal turned round. A portal goes one way, but a generation of the stock nodes made a walk link
-- back with the same two points: straight through the world, up to 954 yards (Naxxanar, the Surface Portal under
-- Icecrown, the Purple Parlor in Dalaran, the Nexus). A bot that gets such a link in its route walks to it and stops.
-- A real way back on foot has more points, and stays.
DROP TEMPORARY TABLE IF EXISTS `travelnode_turned_portal`;
CREATE TEMPORARY TABLE `travelnode_turned_portal` (
  `from_id` mediumint NOT NULL,
  `to_id` mediumint NOT NULL,
  PRIMARY KEY (`from_id`, `to_id`)
);

INSERT INTO `travelnode_turned_portal` (`from_id`, `to_id`)
SELECT `w`.`node_id`, `w`.`to_node_id`
FROM `playerbots_travelnode_link` `w`
JOIN `playerbots_travelnode_link` `r` ON `r`.`node_id` = `w`.`to_node_id` AND `r`.`to_node_id` = `w`.`node_id`
  AND `r`.`type` IN (2, 3, 4, 6)
JOIN `playerbots_travelnode` `a` ON `a`.`id` = `w`.`node_id`
JOIN `playerbots_travelnode` `b` ON `b`.`id` = `w`.`to_node_id`
JOIN `playerbots_travelnode_path` `p` ON `p`.`node_id` = `w`.`node_id` AND `p`.`to_node_id` = `w`.`to_node_id`
WHERE `w`.`type` = 1
  AND POW(`a`.`x` - `b`.`x`, 2) + POW(`a`.`y` - `b`.`y`, 2) + POW(`a`.`z` - `b`.`z`, 2) > POW(30, 2)
GROUP BY `w`.`node_id`, `w`.`to_node_id`
HAVING COUNT(*) <= 2;

DELETE `p` FROM `playerbots_travelnode_path` `p`
JOIN `travelnode_turned_portal` `t` ON `t`.`from_id` = `p`.`node_id` AND `t`.`to_id` = `p`.`to_node_id`;

DELETE `l` FROM `playerbots_travelnode_link` `l`
JOIN `travelnode_turned_portal` `t` ON `t`.`from_id` = `l`.`node_id` AND `t`.`to_id` = `l`.`to_node_id`;

DROP TEMPORARY TABLE `travelnode_turned_portal`;
