-- The answer to an unknown "rpg status" names all goals. The words stay in English, because they are the command.
UPDATE `ai_playerbot_texts` SET
    `text` = REPLACE(`text`, 'do gather', 'do gather, go city, go fish, go explore'),
    `text_loc1` = REPLACE(`text_loc1`, 'do gather', 'do gather, go city, go fish, go explore'),
    `text_loc2` = REPLACE(`text_loc2`, 'do gather', 'do gather, go city, go fish, go explore'),
    `text_loc3` = REPLACE(`text_loc3`, 'do gather', 'do gather, go city, go fish, go explore'),
    `text_loc4` = REPLACE(`text_loc4`, 'do gather', 'do gather, go city, go fish, go explore'),
    `text_loc5` = REPLACE(`text_loc5`, 'do gather', 'do gather, go city, go fish, go explore'),
    `text_loc6` = REPLACE(`text_loc6`, 'do gather', 'do gather, go city, go fish, go explore'),
    `text_loc7` = REPLACE(`text_loc7`, 'do gather', 'do gather, go city, go fish, go explore'),
    `text_loc8` = REPLACE(`text_loc8`, 'do gather', 'do gather, go city, go fish, go explore')
WHERE `name` = 'rpg_unknown_status_error' AND `text` NOT LIKE '%go explore%';

-- Bots also go on a trip to skin creatures.
UPDATE `ai_playerbot_texts` SET
    `text` = 'I have neither Herbalism nor Mining nor Skinning, so I can''t gather.',
    `text_loc1` = '저는 약초 채집, 채광, 무두질 기술이 없어서 채집할 수 없습니다.',
    `text_loc2` = 'Je n''ai ni Herboristerie, ni Minage, ni Dépeçage, je ne peux donc pas récolter.',
    `text_loc3` = 'Ich habe weder Kräuterkunde noch Bergbau noch Kürschnerei, also kann ich nicht sammeln.',
    `text_loc4` = '我既没有草药学、采矿，也没有剥皮，所以无法采集。',
    `text_loc5` = '我既沒有草藥學、採礦，也沒有剝皮，所以無法採集。',
    `text_loc6` = 'No tengo ni Herboristería, ni Minería, ni Desuello, así que no puedo recolectar.',
    `text_loc7` = 'No tengo ni Herboristería, ni Minería, ni Desuello, así que no puedo recolectar.',
    `text_loc8` = 'У меня нет ни травничества, ни горного дела, ни снятия шкур, поэтому я не могу собирать.'
WHERE `name` = 'rpg_gather_no_profession_error';
