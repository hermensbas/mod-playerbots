-- The old home of bots in the inn of Valgarde is a hall that they cannot leave. Now it is the place of the innkeeper.
UPDATE `character_homebind` SET `posX` = 599.04, `posY` = -4928.18, `posZ` = 19.5865
WHERE `mapId` = 571 AND ABS(`posX` - 600.418) < 0.01 AND ABS(`posY` + 4932.99) < 0.01 AND ABS(`posZ` - 19.5865) < 0.01;
