-- #########################################################
-- Playerbots - Four texts that were only in the code: a bot
-- accepts an invitation, and the ends of "rpg only"
-- #########################################################

DELETE FROM `ai_playerbot_texts` WHERE `name` IN ('invite_accept', 'join_accept', 'rpg_only_quests_done', 'rpg_only_quests_impossible');
INSERT INTO `ai_playerbot_texts`
    (`name`, `text`, `say_type`, `reply_type`,
     `text_loc1`, `text_loc2`, `text_loc3`, `text_loc4`,
     `text_loc5`, `text_loc6`, `text_loc7`, `text_loc8`)
VALUES
    ('invite_accept',
     'Send me an invite %name!', 0, 0,
     '%name, 초대해 주세요!',
     'Envoie-moi une invitation, %name !',
     'Lade mich ein, %name!',
     '%name，邀请我吧！',
     '%name，邀請我吧！',
     '¡Envíame una invitación, %name!',
     '¡Envíame una invitación, %name!',
     'Пригласи меня, %name!'),

    ('join_accept',
     'Sure I will join you.', 0, 0,
     '네, 함께할게요.',
     'Bien sûr, je te rejoins.',
     'Klar, ich komme mit.',
     '当然，我加入你。',
     '當然，我加入你。',
     'Claro, me uno a ti.',
     'Claro, me uno a ti.',
     'Конечно, я присоединюсь к тебе.'),

    ('rpg_only_quests_done',
     'I am done with the quests that you gave me.', 0, 0,
     '맡겨 주신 퀘스트를 모두 끝냈습니다.',
     'J’ai terminé les quêtes que tu m’as données.',
     'Ich bin fertig mit den Quests, die du mir gegeben hast.',
     '你交给我的任务我都做完了。',
     '你交給我的任務我都做完了。',
     'He terminado las misiones que me diste.',
     'He terminado las misiones que me diste.',
     'Я закончил задания, которые ты мне дал.'),

    ('rpg_only_quests_impossible',
     'I cannot go on with these quests now:%quests', 0, 0,
     '지금은 이 퀘스트를 계속할 수 없습니다:%quests',
     'Je ne peux pas continuer ces quêtes maintenant :%quests',
     'Ich kann mit diesen Quests gerade nicht weitermachen:%quests',
     '我现在无法继续这些任务：%quests',
     '我現在無法繼續這些任務：%quests',
     'No puedo seguir con estas misiones ahora:%quests',
     'No puedo seguir con estas misiones ahora:%quests',
     'Сейчас я не могу продолжать эти задания:%quests');

DELETE FROM `ai_playerbot_texts_chance` WHERE `name` IN ('invite_accept', 'join_accept', 'rpg_only_quests_done', 'rpg_only_quests_impossible');
INSERT INTO `ai_playerbot_texts_chance` (`name`, `probability`) VALUES
    ('invite_accept', 100),
    ('join_accept', 100),
    ('rpg_only_quests_done', 100),
    ('rpg_only_quests_impossible', 100);
