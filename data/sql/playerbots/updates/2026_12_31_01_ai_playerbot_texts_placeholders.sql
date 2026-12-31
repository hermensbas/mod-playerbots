-- #########################################################
-- Playerbots - Translations that lost a placeholder, or had
-- it translated: the bot said "%quête" in place of the name
-- of the quest
-- #########################################################

-- French
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%quest_link acceptée dans %zone_name. Voyons ce que cela nous réserve !' WHERE `id` = 135 AND `name` = 'broadcast_quest_accepted_generic';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Je suis toujours en train de travailler sur %quest_obj_full_formatted pour %quest_link, ça prend un peu de temps mais je vais y arriver.' WHERE `id` = 153 AND `name` = 'broadcast_quest_update_add_kill_objective_progress';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'J’ai fait des progrès sur %quest_obj_name, j’ai terminé %quest_obj_available/%quest_obj_required pour %quest_link.' WHERE `id` = 161 AND `name` = 'broadcast_quest_update_add_kill_objective_progress';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Objectif accompli ! %quest_obj_full_formatted pour %quest_link. Passons à la suite !' WHERE `id` = 174 AND `name` = 'broadcast_quest_update_add_kill_objective_completed';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%quest_obj_full_formatted pour %quest_link, enfin !' WHERE `id` = 177 AND `name` = 'broadcast_quest_update_add_item_objective_completed';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%quest_obj_full_formatted, je suis toujours en train de travailler sur %quest_link.' WHERE `id` = 180 AND `name` = 'broadcast_quest_update_add_item_objective_progress';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Un %victim_name de moins dans %zone_name.' WHERE `id` = 240 AND `name` = 'broadcast_killed_normal';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Il y a une victime %victim_name de moins dans %zone_name.' WHERE `id` = 254 AND `name` = 'broadcast_killed_normal';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Besoin de l’aide d’un %my_role pour %instance_name ?' WHERE `id` = 397 AND `name` = 'suggest_instance';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'J’ai besoin de %my_role pour %instance_name !' WHERE `id` = 456 AND `name` = 'suggest_instance';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%category, c’est une super affaire !' WHERE `id` = 562 AND `name` = 'suggest_trade';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'J’adore augmenter ma réputation auprès de %faction !' WHERE `id` = 671 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Il ne me manque plus grand-chose pour %rep_level auprès de %faction !' WHERE `id` = 673 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Aide-moi à terminer ma réputation auprès de %faction !' WHERE `id` = 679 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Il ne me manque plus que %rndK de réputation auprès de %faction !' WHERE `id` = 680 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'À farmer la réputation auprès de %faction toute la journée !' WHERE `id` = 681 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'La réputation auprès de %faction, c’est jamais fini !' WHERE `id` = 683 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Faisons des quêtes pour %faction ensemble !' WHERE `id` = 686 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Qui est intéressé par des boosts pour monter sa réputation auprès de %faction ?' WHERE `id` = 692 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Ma réputation auprès de %faction est si proche de %rep_level, aidez-moi !' WHERE `id` = 694 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Quelqu’un pour faire des quêtes pour %faction avec moi ?' WHERE `id` = 699 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'La course à la réputation auprès de %faction est intense !' WHERE `id` = 702 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Est-ce que quelqu’un farme la réputation auprès de %faction pour atteindre %rep_level ?' WHERE `id` = 703 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Plus de réputation auprès de %faction, plus de récompenses !' WHERE `id` = 705 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Je monte ma réputation auprès de %faction en jouant %my_class.' WHERE `id` = 706 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'À monter ma réputation auprès de %faction toute la nuit !' WHERE `id` = 708 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Viens farmer la réputation auprès de %faction avec moi !' WHERE `id` = 714 AND `name` = 'suggest_faction';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%my_role cherche à rejoindre une bonne guilde.' WHERE `id` = 743 AND `name` = 'suggest_something';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Qu’est-ce que vous pensez de mon build ? %my_role' WHERE `id` = 780 AND `name` = 'suggest_something';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%prefix %random_taken_quest_or_item_link' WHERE `id` = 975 AND `name` = 'suggest_toxic_links';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%thunderfury_link' WHERE `id` = 977 AND `name` = 'thunderfury_spam';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%item_formatted_link à %cost_gold, ça vous tente ? Envoyez-moi un message en privé !' WHERE `id` = 1065 AND `name` = 'suggest_sell';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%other_name, j’ai aussi %quest_links' WHERE `id` = 1095 AND `name` = 'response_lfg_quests_channel';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%other_name, je suis prêt pour %quest_links, je suis actuellement à %zone_name' WHERE `id` = 1099 AND `name` = 'response_lfg_quests_channel';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%other_name, je suis partant pour %quest_links, je suis %my_role' WHERE `id` = 1100 AND `name` = 'response_lfg_quests_channel';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%my_role cherche un groupe pour terminer %quest_links dans %zone_name.' WHERE `id` = 1108 AND `name` = 'response_lfg_quests_channel';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Besoin d’aide avec %quest_links dans %zone_name, y a-t-il un %my_role ?' WHERE `id` = 1142 AND `name` = 'response_lfg_quests_channel';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Je cherche un %my_role pour faire %quest_links' WHERE `id` = 1185 AND `name` = 'response_lfg_quests_whisper';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%other_name, je pourrais te vendre %formatted_item_links' WHERE `id` = 1217 AND `name` = 'response_wtb_items_channel';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%other_name, je pourrais potentiellement te vendre %formatted_item_links' WHERE `id` = 1220 AND `name` = 'response_wtb_items_channel';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'J’ai déjà accompli %quest' WHERE `id` = 1289 AND `name` = 'quest_error_completed';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'J’ai accepté %quest' WHERE `id` = 1294 AND `name` = 'quest_accepted';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'La quête %quest est disponible' WHERE `id` = 1296 AND `name` = 'quest_status_available';
UPDATE `ai_playerbot_texts` SET `text_loc2` = '%s, ça me rappelle une chanson de Slayer... tout ce carnage' WHERE `id` = 1413 AND `name` = 'reply';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Je n’en peux plus! Roi des Gobelins! Roi des Gobelins! Où que tu sois! Emmène ce <target> loin de moi!' WHERE `id` = 1539 AND `name` = 'taunt';
UPDATE `ai_playerbot_texts` SET `text_loc2` = 'Et vous avez mon arc... Oups, plus de <ammo> !' WHERE `id` = 1597 AND `name` = 'no ammo';

-- Russian
UPDATE `ai_playerbot_texts` SET `text_loc8` = 'Гордость предвещает конец вашего мира! Идите, смертные! Столкнитесь с гневом <randomfaction>!' WHERE `id` = 1499 AND `name` = 'taunt';
UPDATE `ai_playerbot_texts` SET `text_loc8` = 'Оставьте все надежды! <randomfaction> вернулся, чтобы завершить то, что было начато много лет назад. На этот раз не будет побега!' WHERE `id` = 1508 AND `name` = 'taunt';
UPDATE `ai_playerbot_texts` SET `text_loc8` = '<subzone> предназначена только для гостей...' WHERE `id` = 1510 AND `name` = 'taunt';
UPDATE `ai_playerbot_texts` SET `text_loc8` = 'Я больше не могу это терпеть! Король гоблинов! Король гоблинов! Где бы ты ни был! Унеси этого <target> далеко от меня!' WHERE `id` = 1539 AND `name` = 'taunt';
UPDATE `ai_playerbot_texts` SET `text_loc8` = 'У меня осталось немного <ammo>!' WHERE `id` = 1593 AND `name` = 'low ammo';
UPDATE `ai_playerbot_texts` SET `text_loc8` = 'Мне нужно больше <ammo>!' WHERE `id` = 1594 AND `name` = 'low ammo';
UPDATE `ai_playerbot_texts` SET `text_loc8` = '100 <ammo> осталось!' WHERE `id` = 1595 AND `name` = 'low ammo';
UPDATE `ai_playerbot_texts` SET `text_loc8` = 'И у тебя есть мой лук... Ой, нет <ammo>!' WHERE `id` = 1597 AND `name` = 'no ammo';

-- Korean: %item_link has no value here
UPDATE `ai_playerbot_texts` SET `text_loc1` = '이거 냥꾼이 쓰기에 좋음?' WHERE `id` = 782 AND `name` = 'suggest_something';

-- There is no %item_formatted_links: the bot said the link with an "s" behind it. Korean and German are right.
UPDATE `ai_playerbot_texts` SET
    `text` = REPLACE(`text`, '%item_formatted_links', '%item_formatted_link'),
    `text_loc1` = REPLACE(`text_loc1`, '%item_formatted_links', '%item_formatted_link'),
    `text_loc2` = REPLACE(`text_loc2`, '%item_formatted_links', '%item_formatted_link'),
    `text_loc3` = REPLACE(`text_loc3`, '%item_formatted_links', '%item_formatted_link'),
    `text_loc4` = REPLACE(`text_loc4`, '%item_formatted_links', '%item_formatted_link'),
    `text_loc5` = REPLACE(`text_loc5`, '%item_formatted_links', '%item_formatted_link'),
    `text_loc6` = REPLACE(`text_loc6`, '%item_formatted_links', '%item_formatted_link'),
    `text_loc7` = REPLACE(`text_loc7`, '%item_formatted_links', '%item_formatted_link'),
    `text_loc8` = REPLACE(`text_loc8`, '%item_formatted_links', '%item_formatted_link')
    WHERE `id` = 1051 AND `name` = 'suggest_sell';
