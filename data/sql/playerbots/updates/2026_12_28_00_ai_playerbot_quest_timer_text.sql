-- #########################################################
-- Playerbots - Text of a bot that drops a quest, because its time is over
-- Localized for all WotLK locales (koKR, frFR, deDE, zhCN,
-- zhTW, esES, esMX, ruRU)
-- #########################################################

DELETE FROM ai_playerbot_texts
WHERE name = 'quest_failed_timer';

DELETE FROM ai_playerbot_texts_chance
WHERE name = 'quest_failed_timer';

INSERT INTO `ai_playerbot_texts`
(`id`, `name`, `text`, `say_type`, `reply_type`,
 `text_loc1`, `text_loc2`, `text_loc3`, `text_loc4`,
 `text_loc5`, `text_loc6`, `text_loc7`, `text_loc8`)
VALUES (
1963,
'quest_failed_timer',
'I ran out of time for %quest_link, so I abandon it',
0, 0,
'%quest_link 시간이 초과되어 퀘스트를 포기합니다',
'Je n’ai plus de temps pour %quest_link, je l’abandonne',
'Die Zeit für %quest_link ist abgelaufen, ich breche die Quest ab',
'%quest_link 时间已到，我放弃这个任务',
'%quest_link 時間已到，我放棄這個任務',
'Se me acabó el tiempo para %quest_link, así que la abandono',
'Se me acabó el tiempo para %quest_link, así que la abandono',
'Время на %quest_link вышло, я отказываюсь от задания'
);

INSERT INTO ai_playerbot_texts_chance (name, probability)
VALUES ('quest_failed_timer', 100);
