-- The settings AutoGear.QualityLimit and AutoGear.ScoreLimit have a dot in their name now.
UPDATE `ai_playerbot_texts` SET
    `text` = REPLACE(REPLACE(`text`, 'AutoGearQualityLimit', 'AutoGear.QualityLimit'), 'AutoGearScoreLimit', 'AutoGear.ScoreLimit'),
    `text_loc1` = REPLACE(REPLACE(`text_loc1`, 'AutoGearQualityLimit', 'AutoGear.QualityLimit'), 'AutoGearScoreLimit', 'AutoGear.ScoreLimit'),
    `text_loc2` = REPLACE(REPLACE(`text_loc2`, 'AutoGearQualityLimit', 'AutoGear.QualityLimit'), 'AutoGearScoreLimit', 'AutoGear.ScoreLimit'),
    `text_loc3` = REPLACE(REPLACE(`text_loc3`, 'AutoGearQualityLimit', 'AutoGear.QualityLimit'), 'AutoGearScoreLimit', 'AutoGear.ScoreLimit'),
    `text_loc4` = REPLACE(REPLACE(`text_loc4`, 'AutoGearQualityLimit', 'AutoGear.QualityLimit'), 'AutoGearScoreLimit', 'AutoGear.ScoreLimit'),
    `text_loc5` = REPLACE(REPLACE(`text_loc5`, 'AutoGearQualityLimit', 'AutoGear.QualityLimit'), 'AutoGearScoreLimit', 'AutoGear.ScoreLimit'),
    `text_loc6` = REPLACE(REPLACE(`text_loc6`, 'AutoGearQualityLimit', 'AutoGear.QualityLimit'), 'AutoGearScoreLimit', 'AutoGear.ScoreLimit'),
    `text_loc7` = REPLACE(REPLACE(`text_loc7`, 'AutoGearQualityLimit', 'AutoGear.QualityLimit'), 'AutoGearScoreLimit', 'AutoGear.ScoreLimit'),
    `text_loc8` = REPLACE(REPLACE(`text_loc8`, 'AutoGearQualityLimit', 'AutoGear.QualityLimit'), 'AutoGearScoreLimit', 'AutoGear.ScoreLimit')
WHERE `name` IN ('bis_quality_floor_error', 'bis_arg_above_limit_error');
