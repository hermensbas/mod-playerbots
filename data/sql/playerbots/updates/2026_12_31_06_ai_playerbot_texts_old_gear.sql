-- #########################################################
-- Playerbots - Two texts that were only in the code: what a
-- bot does with its old gear when it gets new gear
-- #########################################################

DELETE FROM `ai_playerbot_texts` WHERE `name` IN ('autogear_old_gear_stays_error', 'autogear_old_gear_in_bags_msg');
INSERT INTO `ai_playerbot_texts`
    (`name`, `text`, `say_type`, `reply_type`,
     `text_loc1`, `text_loc2`, `text_loc3`, `text_loc4`,
     `text_loc5`, `text_loc6`, `text_loc7`, `text_loc8`)
VALUES
    ('autogear_old_gear_stays_error',
     'My old gear must go to my bags first, and it cannot: there is no room, or I am in combat. I changed nothing.', 0, 0,
     '먼저 기존 장비를 가방에 넣어야 하는데 할 수 없습니다: 자리가 없거나 전투 중입니다. 아무것도 바꾸지 않았습니다.',
     'Mon ancien équipement doit d’abord aller dans mes sacs, et c’est impossible : il n’y a pas de place, ou je suis en combat. Je n’ai rien changé.',
     'Meine alte Ausrüstung muss zuerst in meine Taschen, und das geht nicht: Es ist kein Platz, oder ich bin im Kampf. Ich habe nichts geändert.',
     '我的旧装备必须先放进背包，但现在不行：没有空间，或者我正在战斗。我什么都没有改变。',
     '我的舊裝備必須先放進背包，但現在不行：沒有空間，或者我正在戰鬥。我什麼都沒有改變。',
     'Mi equipo viejo tiene que ir primero a mis bolsas y no puede: no hay espacio o estoy en combate. No he cambiado nada.',
     'Mi equipo viejo tiene que ir primero a mis bolsas y no puede: no hay espacio o estoy en combate. No he cambiado nada.',
     'Сначала мои старые вещи должны попасть в сумки, а это невозможно: нет места, или я в бою. Я ничего не изменил.'),

    ('autogear_old_gear_in_bags_msg',
     'My old gear is in my bags.', 0, 0,
     '기존 장비는 가방에 있습니다.',
     'Mon ancien équipement est dans mes sacs.',
     'Meine alte Ausrüstung ist in meinen Taschen.',
     '我的旧装备在我的背包里。',
     '我的舊裝備在我的背包裡。',
     'Mi equipo viejo está en mis bolsas.',
     'Mi equipo viejo está en mis bolsas.',
     'Мои старые вещи лежат в сумках.');

DELETE FROM `ai_playerbot_texts_chance` WHERE `name` IN ('autogear_old_gear_stays_error', 'autogear_old_gear_in_bags_msg');
INSERT INTO `ai_playerbot_texts_chance` (`name`, `probability`) VALUES
    ('autogear_old_gear_stays_error', 100),
    ('autogear_old_gear_in_bags_msg', 100);
