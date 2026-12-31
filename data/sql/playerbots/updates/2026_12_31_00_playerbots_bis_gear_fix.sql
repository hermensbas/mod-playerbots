-- #########################################################
-- Playerbots - "autogear bis": items that did not fit the
-- place or the armor, and items of the other side
-- #########################################################

-- Items for another place or armor
-- Holy priest: leather bracers
UPDATE `playerbots_bis_gear` SET `item_id` = 45446, `item_name` = 'Grasps of Reason'
    WHERE `class` = 5 AND `tab` = 1 AND `slot` = 8 AND `faction` = 0 AND `auto_gear_score_limit` = 245 AND `item_id` = 45460;
-- Shadow priest: a robe on the shoulders
UPDATE `playerbots_bis_gear` SET `item_id` = 48091, `item_name` = 'Zabra\'s Mantle of Triumph'
    WHERE `class` = 5 AND `tab` = 2 AND `slot` = 2 AND `faction` = 2 AND `auto_gear_score_limit` = 258 AND `item_id` = 48090;
-- Unholy death knight: a necklace on the wrists
UPDATE `playerbots_bis_gear` SET `item_id` = 45663, `item_name` = 'Armbands of Bedlam'
    WHERE `class` = 6 AND `tab` = 2 AND `slot` = 8 AND `faction` = 1 AND `auto_gear_score_limit` = 245 AND `item_id` = 51842;
-- Elemental shaman: a belt on the wrists
UPDATE `playerbots_bis_gear` SET `item_id` = 45460, `item_name` = 'Bindings of Winter Gale'
    WHERE `class` = 7 AND `tab` = 0 AND `slot` = 8 AND `faction` = 1 AND `auto_gear_score_limit` = 245 AND `item_id` = 45616;
-- Enhancement shaman: a totem as a trinket
UPDATE `playerbots_bis_gear` SET `item_id` = 37390, `item_name` = 'Meteorite Whetstone'
    WHERE `class` = 7 AND `tab` = 1 AND `slot` = 12 AND `faction` = 1 AND `auto_gear_score_limit` = 224 AND `item_id` = 40322;
-- Balance druid: an item for the off hand as an idol
UPDATE `playerbots_bis_gear` SET `item_id` = 50457, `item_name` = 'Idol of the Lunar Eclipse'
    WHERE `class` = 11 AND `tab` = 0 AND `slot` = 17 AND `faction` = 0 AND `auto_gear_score_limit` = 264 AND `item_id` = 50719;

-- Items that only the other side can wear
UPDATE `playerbots_bis_gear` SET `item_id` = 47489, `item_name` = 'Lurid Manifestation'
    WHERE `class` = 5 AND `tab` = 2 AND `slot` = 10 AND `faction` = 2 AND `auto_gear_score_limit` = 258 AND `item_id` = 47237;
UPDATE `playerbots_bis_gear` SET `item_id` = 47237, `item_name` = 'Band of Deplorable Violence'
    WHERE `class` = 8 AND `tab` = 0 AND `slot` = 10 AND `faction` = 1 AND `auto_gear_score_limit` = 258 AND `item_id` = 47489;
UPDATE `playerbots_bis_gear` SET `item_id` = 47489, `item_name` = 'Lurid Manifestation'
    WHERE `class` = 8 AND `tab` = 0 AND `slot` = 10 AND `faction` = 2 AND `auto_gear_score_limit` = 258 AND `item_id` = 47237;
UPDATE `playerbots_bis_gear` SET `item_id` = 47237, `item_name` = 'Band of Deplorable Violence'
    WHERE `class` = 8 AND `tab` = 1 AND `slot` = 10 AND `faction` = 1 AND `auto_gear_score_limit` = 258 AND `item_id` = 47489;
UPDATE `playerbots_bis_gear` SET `item_id` = 47489, `item_name` = 'Lurid Manifestation'
    WHERE `class` = 8 AND `tab` = 1 AND `slot` = 10 AND `faction` = 2 AND `auto_gear_score_limit` = 258 AND `item_id` = 47237;
UPDATE `playerbots_bis_gear` SET `item_id` = 46973, `item_name` = 'Cord of the Tenebrous Mist'
    WHERE `class` = 8 AND `tab` = 0 AND `slot` = 5 AND `faction` = 1 AND `auto_gear_score_limit` = 258 AND `item_id` = 47419;
UPDATE `playerbots_bis_gear` SET `item_id` = 47419, `item_name` = 'Belt of the Tenebrous Mist'
    WHERE `class` = 8 AND `tab` = 0 AND `slot` = 5 AND `faction` = 2 AND `auto_gear_score_limit` = 258 AND `item_id` = 46973;
UPDATE `playerbots_bis_gear` SET `item_id` = 47237, `item_name` = 'Band of Deplorable Violence'
    WHERE `class` = 8 AND `tab` = 2 AND `slot` = 10 AND `faction` = 1 AND `auto_gear_score_limit` = 258 AND `item_id` = 47489;
UPDATE `playerbots_bis_gear` SET `item_id` = 46973, `item_name` = 'Cord of the Tenebrous Mist'
    WHERE `class` = 8 AND `tab` = 2 AND `slot` = 5 AND `faction` = 1 AND `auto_gear_score_limit` = 258 AND `item_id` = 47419;
UPDATE `playerbots_bis_gear` SET `item_id` = 23255, `item_name` = 'Champion\'s Dreadweave Cowl'
    WHERE `class` = 9 AND `tab` = 0 AND `slot` = 0 AND `faction` = 2 AND `auto_gear_score_limit` = 76 AND `item_id` = 23310;
UPDATE `playerbots_bis_gear` SET `item_id` = 23256, `item_name` = 'Champion\'s Dreadweave Spaulders'
    WHERE `class` = 9 AND `tab` = 0 AND `slot` = 2 AND `faction` = 2 AND `auto_gear_score_limit` = 76 AND `item_id` = 23311;
UPDATE `playerbots_bis_gear` SET `item_id` = 23255, `item_name` = 'Champion\'s Dreadweave Cowl'
    WHERE `class` = 9 AND `tab` = 1 AND `slot` = 0 AND `faction` = 2 AND `auto_gear_score_limit` = 76 AND `item_id` = 23310;
UPDATE `playerbots_bis_gear` SET `item_id` = 23256, `item_name` = 'Champion\'s Dreadweave Spaulders'
    WHERE `class` = 9 AND `tab` = 1 AND `slot` = 2 AND `faction` = 2 AND `auto_gear_score_limit` = 76 AND `item_id` = 23311;
UPDATE `playerbots_bis_gear` SET `item_id` = 23255, `item_name` = 'Champion\'s Dreadweave Cowl'
    WHERE `class` = 9 AND `tab` = 2 AND `slot` = 0 AND `faction` = 2 AND `auto_gear_score_limit` = 76 AND `item_id` = 23310;
UPDATE `playerbots_bis_gear` SET `item_id` = 23256, `item_name` = 'Champion\'s Dreadweave Spaulders'
    WHERE `class` = 9 AND `tab` = 2 AND `slot` = 2 AND `faction` = 2 AND `auto_gear_score_limit` = 76 AND `item_id` = 23311;

-- These items were in the list for both sides, but only one side can wear them. The other side gets the same item of its
-- own. A row of a side comes before the row for both.
DELETE FROM `playerbots_bis_gear` WHERE (`class`, `tab`, `slot`, `faction`, `auto_gear_score_limit`) IN (
    (1, 0, 14, 2, 290), (1, 1, 14, 2, 290), (1, 2, 0, 2, 258), (1, 2, 2, 2, 258), (1, 2, 6, 2, 258), (1, 2, 9, 2, 258),
    (2, 0, 0, 2, 258), (2, 0, 2, 2, 258), (2, 1, 0, 2, 258), (2, 1, 2, 2, 258), (2, 1, 6, 2, 258), (2, 1, 9, 2, 258),
    (2, 2, 0, 2, 258), (2, 2, 2, 2, 258), (2, 2, 9, 2, 258), (3, 0, 0, 2, 258), (3, 0, 2, 2, 258), (3, 0, 4, 2, 258),
    (3, 0, 9, 1, 92), (3, 0, 9, 2, 258), (3, 1, 0, 2, 258), (3, 1, 2, 2, 258), (3, 1, 4, 2, 258), (3, 1, 9, 1, 92),
    (3, 1, 9, 2, 258), (3, 1, 14, 2, 290), (3, 2, 0, 2, 258), (3, 2, 2, 2, 258), (3, 2, 4, 2, 258), (3, 2, 9, 1, 92),
    (3, 2, 9, 2, 258), (4, 0, 0, 2, 258), (4, 0, 2, 2, 258), (4, 0, 4, 2, 258), (4, 0, 5, 2, 290), (4, 0, 9, 2, 258),
    (4, 1, 0, 2, 258), (4, 1, 2, 2, 258), (4, 1, 4, 2, 258), (4, 1, 9, 2, 258), (4, 1, 14, 2, 290), (5, 0, 4, 2, 258),
    (5, 1, 0, 2, 258), (5, 1, 2, 2, 258), (5, 2, 0, 2, 258), (5, 2, 4, 2, 258), (5, 2, 6, 2, 258), (7, 0, 2, 1, 76),
    (7, 1, 0, 2, 264), (7, 1, 2, 2, 264), (7, 1, 6, 2, 264), (7, 1, 9, 2, 264), (7, 2, 5, 2, 258), (8, 0, 0, 2, 76),
    (8, 0, 0, 2, 258), (8, 0, 2, 2, 76), (8, 0, 2, 2, 78), (8, 0, 2, 2, 258), (8, 0, 6, 2, 76), (8, 0, 6, 2, 258),
    (8, 0, 7, 2, 76), (8, 0, 7, 2, 78), (8, 0, 9, 2, 258), (8, 1, 0, 2, 76), (8, 1, 0, 2, 258), (8, 1, 2, 2, 76),
    (8, 1, 2, 2, 78), (8, 1, 2, 2, 258), (8, 1, 6, 2, 76), (8, 1, 6, 2, 258), (8, 1, 7, 2, 76), (8, 1, 7, 2, 78),
    (8, 1, 9, 2, 258), (8, 2, 0, 2, 76), (8, 2, 2, 2, 76), (8, 2, 2, 2, 78), (8, 2, 6, 2, 76), (8, 2, 7, 2, 76),
    (8, 2, 7, 2, 78), (9, 0, 0, 2, 78), (9, 0, 2, 2, 78), (9, 1, 0, 2, 78), (9, 1, 2, 2, 78), (9, 2, 0, 2, 78),
    (9, 2, 2, 2, 78), (11, 0, 0, 2, 258), (11, 0, 2, 2, 258), (11, 0, 4, 2, 258), (11, 0, 9, 2, 258), (11, 1, 0, 1, 258),
    (11, 1, 2, 1, 258), (11, 1, 4, 2, 258), (11, 1, 9, 1, 258), (11, 2, 4, 2, 258), (11, 2, 6, 2, 258), (11, 2, 9, 2, 258),
    (11, 2, 12, 2, 290), (11, 10, 0, 1, 258), (11, 10, 9, 1, 258));

INSERT INTO `playerbots_bis_gear`
    (`class`, `tab`, `slot`, `faction`, `auto_gear_score_limit`, `item_id`, `phase`, `class_name`, `spec_name`, `slot_name`,
     `faction_name`, `item_name`)
VALUES
    (1, 0, 14, 2, 290, 47546, 'Phase 5', 'Warrior', 'Arms', 'Back', 'Horde', 'Sylvanas\' Cunning'),
    (1, 1, 14, 2, 290, 47546, 'Phase 5', 'Warrior', 'Fury', 'Back', 'Horde', 'Sylvanas\' Cunning'),
    (1, 2, 0, 2, 258, 48468, 'Phase 3', 'Warrior', 'Protection', 'Head', 'Horde', 'Hellscream\'s Greathelm of Triumph'),
    (1, 2, 2, 2, 258, 48470, 'Phase 3', 'Warrior', 'Protection', 'Shoulders', 'Horde', 'Hellscream\'s Pauldrons of Triumph'),
    (1, 2, 6, 2, 258, 48469, 'Phase 3', 'Warrior', 'Protection', 'Legs', 'Horde', 'Hellscream\'s Legguards of Triumph'),
    (1, 2, 9, 2, 258, 48467, 'Phase 3', 'Warrior', 'Protection', 'Hands', 'Horde', 'Hellscream\'s Handguards of Triumph'),
    (2, 0, 0, 2, 258, 48587, 'Phase 3', 'Paladin', 'Holy', 'Head', 'Horde', 'Liadrin\'s Headpiece of Triumph'),
    (2, 0, 2, 2, 258, 48585, 'Phase 3', 'Paladin', 'Holy', 'Shoulders', 'Horde', 'Liadrin\'s Spaulders of Triumph'),
    (2, 1, 0, 2, 258, 48649, 'Phase 3', 'Paladin', 'Protection', 'Head', 'Horde', 'Liadrin\'s Faceguard of Triumph'),
    (2, 1, 2, 2, 258, 48647, 'Phase 3', 'Paladin', 'Protection', 'Shoulders', 'Horde', 'Liadrin\'s Shoulderguards of Triumph'),
    (2, 1, 6, 2, 258, 48648, 'Phase 3', 'Paladin', 'Protection', 'Legs', 'Horde', 'Liadrin\'s Legguards of Triumph'),
    (2, 1, 9, 2, 258, 48650, 'Phase 3', 'Paladin', 'Protection', 'Hands', 'Horde', 'Liadrin\'s Handguards of Triumph'),
    (2, 2, 0, 2, 258, 48619, 'Phase 3', 'Paladin', 'Retribution', 'Head', 'Horde', 'Liadrin\'s Helm of Triumph'),
    (2, 2, 2, 2, 258, 48621, 'Phase 3', 'Paladin', 'Retribution', 'Shoulders', 'Horde', 'Liadrin\'s Shoulderplates of Triumph'),
    (2, 2, 9, 2, 258, 48618, 'Phase 3', 'Paladin', 'Retribution', 'Hands', 'Horde', 'Liadrin\'s Gauntlets of Triumph'),
    (3, 0, 0, 2, 258, 48267, 'Phase 3', 'Hunter', 'Beast Mastery', 'Head', 'Horde', 'Windrunner\'s Headpiece of Triumph'),
    (3, 0, 2, 2, 258, 48269, 'Phase 3', 'Hunter', 'Beast Mastery', 'Shoulders', 'Horde', 'Windrunner\'s Spaulders of Triumph'),
    (3, 0, 4, 2, 258, 48265, 'Phase 3', 'Hunter', 'Beast Mastery', 'Chest', 'Horde', 'Windrunner\'s Tunic of Triumph'),
    (3, 0, 9, 1, 92, 16463, 'Phase 6', 'Hunter', 'Beast Mastery', 'Hands', 'Alliance', 'Marshal\'s Chain Grips'),
    (3, 0, 9, 2, 258, 48266, 'Phase 3', 'Hunter', 'Beast Mastery', 'Hands', 'Horde', 'Windrunner\'s Handguards of Triumph'),
    (3, 1, 0, 2, 258, 48267, 'Phase 3', 'Hunter', 'Marksmanship', 'Head', 'Horde', 'Windrunner\'s Headpiece of Triumph'),
    (3, 1, 2, 2, 258, 48269, 'Phase 3', 'Hunter', 'Marksmanship', 'Shoulders', 'Horde', 'Windrunner\'s Spaulders of Triumph'),
    (3, 1, 4, 2, 258, 48265, 'Phase 3', 'Hunter', 'Marksmanship', 'Chest', 'Horde', 'Windrunner\'s Tunic of Triumph'),
    (3, 1, 9, 1, 92, 16463, 'Phase 6', 'Hunter', 'Marksmanship', 'Hands', 'Alliance', 'Marshal\'s Chain Grips'),
    (3, 1, 9, 2, 258, 48266, 'Phase 3', 'Hunter', 'Marksmanship', 'Hands', 'Horde', 'Windrunner\'s Handguards of Triumph'),
    (3, 1, 14, 2, 290, 47546, 'Phase 5', 'Hunter', 'Marksmanship', 'Back', 'Horde', 'Sylvanas\' Cunning'),
    (3, 2, 0, 2, 258, 48267, 'Phase 3', 'Hunter', 'Survival', 'Head', 'Horde', 'Windrunner\'s Headpiece of Triumph'),
    (3, 2, 2, 2, 258, 48269, 'Phase 3', 'Hunter', 'Survival', 'Shoulders', 'Horde', 'Windrunner\'s Spaulders of Triumph'),
    (3, 2, 4, 2, 258, 48265, 'Phase 3', 'Hunter', 'Survival', 'Chest', 'Horde', 'Windrunner\'s Tunic of Triumph'),
    (3, 2, 9, 1, 92, 16463, 'Phase 6', 'Hunter', 'Survival', 'Hands', 'Alliance', 'Marshal\'s Chain Grips'),
    (3, 2, 9, 2, 258, 48266, 'Phase 3', 'Hunter', 'Survival', 'Hands', 'Horde', 'Windrunner\'s Handguards of Triumph'),
    (4, 0, 0, 2, 258, 48235, 'Phase 3', 'Rogue', 'Assassination', 'Head', 'Horde', 'Garona\'s Helmet of Triumph'),
    (4, 0, 2, 2, 258, 48237, 'Phase 3', 'Rogue', 'Assassination', 'Shoulders', 'Horde', 'Garona\'s Pauldrons of Triumph'),
    (4, 0, 4, 2, 258, 48233, 'Phase 3', 'Rogue', 'Assassination', 'Chest', 'Horde', 'Garona\'s Breastplate of Triumph'),
    (4, 0, 5, 2, 290, 47460, 'Phase 5', 'Rogue', 'Assassination', 'Waist', 'Horde', 'Belt of the Pitiless Killer'),
    (4, 0, 9, 2, 258, 48234, 'Phase 3', 'Rogue', 'Assassination', 'Hands', 'Horde', 'Garona\'s Gauntlets of Triumph'),
    (4, 1, 0, 2, 258, 48235, 'Phase 3', 'Rogue', 'Combat', 'Head', 'Horde', 'Garona\'s Helmet of Triumph'),
    (4, 1, 2, 2, 258, 48237, 'Phase 3', 'Rogue', 'Combat', 'Shoulders', 'Horde', 'Garona\'s Pauldrons of Triumph'),
    (4, 1, 4, 2, 258, 48233, 'Phase 3', 'Rogue', 'Combat', 'Chest', 'Horde', 'Garona\'s Breastplate of Triumph'),
    (4, 1, 9, 2, 258, 48234, 'Phase 3', 'Rogue', 'Combat', 'Hands', 'Horde', 'Garona\'s Gauntlets of Triumph'),
    (4, 1, 14, 2, 290, 47546, 'Phase 5', 'Rogue', 'Combat', 'Back', 'Horde', 'Sylvanas\' Cunning'),
    (5, 0, 4, 2, 258, 48060, 'Phase 3', 'Priest', 'Discipline', 'Chest', 'Horde', 'Zabra\'s Robe of Triumph'),
    (5, 1, 0, 2, 258, 48058, 'Phase 3', 'Priest', 'Holy', 'Head', 'Horde', 'Zabra\'s Cowl of Triumph'),
    (5, 1, 2, 2, 258, 48061, 'Phase 3', 'Priest', 'Holy', 'Shoulders', 'Horde', 'Zabra\'s Shoulderpads of Triumph'),
    (5, 2, 0, 2, 258, 48088, 'Phase 3', 'Priest', 'Shadow', 'Head', 'Horde', 'Zabra\'s Circlet of Triumph'),
    (5, 2, 4, 2, 258, 48090, 'Phase 3', 'Priest', 'Shadow', 'Chest', 'Horde', 'Zabra\'s Raiments of Triumph'),
    (5, 2, 6, 2, 258, 48089, 'Phase 3', 'Priest', 'Shadow', 'Legs', 'Horde', 'Zabra\'s Pants of Triumph'),
    (7, 0, 2, 1, 76, 29599, 'Phase 2 (Pre-Raid)', 'Shaman', 'Elemental', 'Shoulders', 'Alliance', 'Lieutenant Commander\'s Mail Pauldrons'),
    (7, 1, 0, 2, 264, 48358, 'Phase 4', 'Shaman', 'Enhancement', 'Head', 'Horde', 'Thrall\'s Faceguard of Triumph'),
    (7, 1, 2, 2, 264, 48360, 'Phase 4', 'Shaman', 'Enhancement', 'Shoulders', 'Horde', 'Thrall\'s Shoulderguards of Triumph'),
    (7, 1, 6, 2, 264, 48359, 'Phase 4', 'Shaman', 'Enhancement', 'Legs', 'Horde', 'Thrall\'s War-Kilt of Triumph'),
    (7, 1, 9, 2, 264, 48357, 'Phase 4', 'Shaman', 'Enhancement', 'Hands', 'Horde', 'Thrall\'s Grips of Triumph'),
    (7, 2, 5, 2, 258, 47426, 'Phase 3', 'Shaman', 'Restoration', 'Waist', 'Horde', 'Binding of the Ice Burrower'),
    (8, 0, 0, 2, 76, 23263, 'Phase 2 (Pre-Raid)', 'Mage', 'Arcane', 'Head', 'Horde', 'Champion\'s Silk Cowl'),
    (8, 0, 0, 2, 258, 47764, 'Phase 3', 'Mage', 'Arcane', 'Head', 'Horde', 'Sunstrider\'s Hood of Triumph'),
    (8, 0, 2, 2, 76, 23264, 'Phase 2 (Pre-Raid)', 'Mage', 'Arcane', 'Shoulders', 'Horde', 'Champion\'s Silk Mantle'),
    (8, 0, 2, 2, 78, 23264, 'Phase 2', 'Mage', 'Arcane', 'Shoulders', 'Horde', 'Champion\'s Silk Mantle'),
    (8, 0, 2, 2, 258, 47767, 'Phase 3', 'Mage', 'Arcane', 'Shoulders', 'Horde', 'Sunstrider\'s Shoulderpads of Triumph'),
    (8, 0, 6, 2, 76, 22883, 'Phase 2 (Pre-Raid)', 'Mage', 'Arcane', 'Legs', 'Horde', 'Legionnaire\'s Silk Legguards'),
    (8, 0, 6, 2, 258, 47765, 'Phase 3', 'Mage', 'Arcane', 'Legs', 'Horde', 'Sunstrider\'s Leggings of Triumph'),
    (8, 0, 7, 2, 76, 22860, 'Phase 2 (Pre-Raid)', 'Mage', 'Arcane', 'Feet', 'Horde', 'Blood Guard\'s Silk Walkers'),
    (8, 0, 7, 2, 78, 22860, 'Phase 2', 'Mage', 'Arcane', 'Feet', 'Horde', 'Blood Guard\'s Silk Walkers'),
    (8, 0, 9, 2, 258, 47763, 'Phase 3', 'Mage', 'Arcane', 'Hands', 'Horde', 'Sunstrider\'s Gauntlets of Triumph'),
    (8, 1, 0, 2, 76, 23263, 'Phase 2 (Pre-Raid)', 'Mage', 'Fire', 'Head', 'Horde', 'Champion\'s Silk Cowl'),
    (8, 1, 0, 2, 258, 47764, 'Phase 3', 'Mage', 'Fire', 'Head', 'Horde', 'Sunstrider\'s Hood of Triumph'),
    (8, 1, 2, 2, 76, 23264, 'Phase 2 (Pre-Raid)', 'Mage', 'Fire', 'Shoulders', 'Horde', 'Champion\'s Silk Mantle'),
    (8, 1, 2, 2, 78, 23264, 'Phase 2', 'Mage', 'Fire', 'Shoulders', 'Horde', 'Champion\'s Silk Mantle'),
    (8, 1, 2, 2, 258, 47767, 'Phase 3', 'Mage', 'Fire', 'Shoulders', 'Horde', 'Sunstrider\'s Shoulderpads of Triumph'),
    (8, 1, 6, 2, 76, 22883, 'Phase 2 (Pre-Raid)', 'Mage', 'Fire', 'Legs', 'Horde', 'Legionnaire\'s Silk Legguards'),
    (8, 1, 6, 2, 258, 47765, 'Phase 3', 'Mage', 'Fire', 'Legs', 'Horde', 'Sunstrider\'s Leggings of Triumph'),
    (8, 1, 7, 2, 76, 22860, 'Phase 2 (Pre-Raid)', 'Mage', 'Fire', 'Feet', 'Horde', 'Blood Guard\'s Silk Walkers'),
    (8, 1, 7, 2, 78, 22860, 'Phase 2', 'Mage', 'Fire', 'Feet', 'Horde', 'Blood Guard\'s Silk Walkers'),
    (8, 1, 9, 2, 258, 47763, 'Phase 3', 'Mage', 'Fire', 'Hands', 'Horde', 'Sunstrider\'s Gauntlets of Triumph'),
    (8, 2, 0, 2, 76, 23263, 'Phase 2 (Pre-Raid)', 'Mage', 'Frost', 'Head', 'Horde', 'Champion\'s Silk Cowl'),
    (8, 2, 2, 2, 76, 23264, 'Phase 2 (Pre-Raid)', 'Mage', 'Frost', 'Shoulders', 'Horde', 'Champion\'s Silk Mantle'),
    (8, 2, 2, 2, 78, 23264, 'Phase 2', 'Mage', 'Frost', 'Shoulders', 'Horde', 'Champion\'s Silk Mantle'),
    (8, 2, 6, 2, 76, 22883, 'Phase 2 (Pre-Raid)', 'Mage', 'Frost', 'Legs', 'Horde', 'Legionnaire\'s Silk Legguards'),
    (8, 2, 7, 2, 76, 22860, 'Phase 2 (Pre-Raid)', 'Mage', 'Frost', 'Feet', 'Horde', 'Blood Guard\'s Silk Walkers'),
    (8, 2, 7, 2, 78, 22860, 'Phase 2', 'Mage', 'Frost', 'Feet', 'Horde', 'Blood Guard\'s Silk Walkers'),
    (9, 0, 0, 2, 78, 23255, 'Phase 2', 'Warlock', 'Affliction', 'Head', 'Horde', 'Champion\'s Dreadweave Cowl'),
    (9, 0, 2, 2, 78, 23256, 'Phase 2', 'Warlock', 'Affliction', 'Shoulders', 'Horde', 'Champion\'s Dreadweave Spaulders'),
    (9, 1, 0, 2, 78, 23255, 'Phase 2', 'Warlock', 'Demonology', 'Head', 'Horde', 'Champion\'s Dreadweave Cowl'),
    (9, 1, 2, 2, 78, 23256, 'Phase 2', 'Warlock', 'Demonology', 'Shoulders', 'Horde', 'Champion\'s Dreadweave Spaulders'),
    (9, 2, 0, 2, 78, 23255, 'Phase 2', 'Warlock', 'Destruction', 'Head', 'Horde', 'Champion\'s Dreadweave Cowl'),
    (9, 2, 2, 2, 78, 23256, 'Phase 2', 'Warlock', 'Destruction', 'Shoulders', 'Horde', 'Champion\'s Dreadweave Spaulders'),
    (11, 0, 0, 2, 258, 48174, 'Phase 3', 'Druid', 'Balance', 'Head', 'Horde', 'Runetotem\'s Cover of Triumph'),
    (11, 0, 2, 2, 258, 48177, 'Phase 3', 'Druid', 'Balance', 'Shoulders', 'Horde', 'Runetotem\'s Mantle of Triumph'),
    (11, 0, 4, 2, 258, 48176, 'Phase 3', 'Druid', 'Balance', 'Chest', 'Horde', 'Runetotem\'s Vestments of Triumph'),
    (11, 0, 9, 2, 258, 48173, 'Phase 3', 'Druid', 'Balance', 'Hands', 'Horde', 'Runetotem\'s Gloves of Triumph'),
    (11, 1, 0, 1, 258, 48204, 'Phase 3', 'Druid', 'Feral Cat', 'Head', 'Alliance', 'Malfurion\'s Headguard of Triumph'),
    (11, 1, 2, 1, 258, 48207, 'Phase 3', 'Druid', 'Feral Cat', 'Shoulders', 'Alliance', 'Malfurion\'s Shoulderpads of Triumph'),
    (11, 1, 4, 2, 258, 48146, 'Phase 3', 'Druid', 'Feral Cat', 'Chest', 'Horde', 'Runetotem\'s Robe of Triumph'),
    (11, 1, 9, 1, 258, 48203, 'Phase 3', 'Druid', 'Feral Cat', 'Hands', 'Alliance', 'Malfurion\'s Handgrips of Triumph'),
    (11, 2, 4, 2, 258, 48176, 'Phase 3', 'Druid', 'Restoration', 'Chest', 'Horde', 'Runetotem\'s Vestments of Triumph'),
    (11, 2, 6, 2, 258, 48145, 'Phase 3', 'Druid', 'Restoration', 'Legs', 'Horde', 'Runetotem\'s Leggings of Triumph'),
    (11, 2, 9, 2, 258, 48143, 'Phase 3', 'Druid', 'Restoration', 'Hands', 'Horde', 'Runetotem\'s Handguards of Triumph'),
    (11, 2, 12, 2, 290, 47432, 'Phase 5', 'Druid', 'Restoration', 'Trinket1', 'Horde', 'Solace of the Fallen'),
    (11, 10, 0, 1, 258, 48204, 'Phase 3', 'Druid', 'Feral Bear', 'Head', 'Alliance', 'Malfurion\'s Headguard of Triumph'),
    (11, 10, 9, 1, 258, 48203, 'Phase 3', 'Druid', 'Feral Bear', 'Hands', 'Alliance', 'Malfurion\'s Handgrips of Triumph');
