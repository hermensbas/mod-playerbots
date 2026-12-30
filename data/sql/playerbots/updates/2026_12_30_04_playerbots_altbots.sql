-- #########################################################
-- Playerbots - The characters of real accounts can be bots
-- again (altbots), so accounts can be linked again. The
-- update 2026_12_29_03 removed these tables and texts.
-- #########################################################

CREATE TABLE IF NOT EXISTS `playerbots_account_keys` (
    `account_id` INT PRIMARY KEY,
    `security_key` VARCHAR(255) NOT NULL,
    `created_at` TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=INNODB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS `playerbots_account_links` (
    `id` INT AUTO_INCREMENT PRIMARY KEY,
    `account_id` INT NOT NULL,
    `linked_account_id` INT NOT NULL,
    `created_at` TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY `account_link` (`account_id`, `linked_account_id`)
) ENGINE=INNODB DEFAULT CHARSET=latin1;

DELETE FROM `ai_playerbot_texts` WHERE `name` IN ('bis_altbot_refused_error', 'autogear_altbot_refused_error');
INSERT INTO `ai_playerbot_texts`
    (`id`, `name`, `text`, `say_type`, `reply_type`,
     `text_loc1`, `text_loc2`, `text_loc3`, `text_loc4`,
     `text_loc5`, `text_loc6`, `text_loc7`, `text_loc8`)
VALUES
    (1770, 'bis_altbot_refused_error',
     'You cannot use bis on alt bots.', 0, 0,
     '부캐 봇에는 bis를 사용할 수 없습니다.',
     'Vous ne pouvez pas utiliser bis sur des bots alternatifs.',
     'Du kannst bis nicht auf Zweitbots verwenden.',
     '你不能在副号机器人上使用bis。',
     '你不能在副號機器人上使用bis。',
     'No puedes usar bis en bots alternativos.',
     'No puedes usar bis en bots alternativos.',
     'Вы не можете использовать bis на дополнительных ботах.'),

    (1902, 'autogear_altbot_refused_error',
     'You cannot use autogear on alt bots.', 0, 0,
     '부캐 봇에는 autogear를 사용할 수 없습니다.',
     'Vous ne pouvez pas utiliser autogear sur des bots alternatifs.',
     'Du kannst autogear nicht auf Zweitbots verwenden.',
     '你不能在副号机器人上使用autogear。',
     '你不能在副號機器人上使用autogear。',
     'No puedes usar autogear en bots alternativos.',
     'No puedes usar autogear en bots alternativos.',
     'Вы не можете использовать autogear на дополнительных ботах.');

DELETE FROM `ai_playerbot_texts_chance` WHERE `name` IN ('bis_altbot_refused_error', 'autogear_altbot_refused_error');
INSERT INTO `ai_playerbot_texts_chance` (`name`, `probability`) VALUES
    ('bis_altbot_refused_error', 100),
    ('autogear_altbot_refused_error', 100);
