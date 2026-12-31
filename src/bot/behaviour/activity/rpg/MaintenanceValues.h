/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MAINTENANCEVALUES_H
#define PLAYERBOTS_MAINTENANCEVALUES_H

#include "Value.h"

class PlayerbotAI;

/// Whether the bot is free to go somewhere.
class CanMoveAroundValue : public BoolCalculatedValue
{
public:
    /// The value "can move around" of a bot, looked up again after 4 seconds.
    CanMoveAroundValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can move around", 4 * IN_MILLISECONDS) {}

    /// No in a fight, a trade, or with the strategy "stay", and not before the group is ready.
    bool Calculate() override;
};

/// Whether the gear of the bot is almost broken.
class ShouldRepairValue : public BoolCalculatedValue
{
public:
    /// The value "should repair" of a bot, looked up again after 4 seconds.
    ShouldRepairValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should repair", 4 * IN_MILLISECONDS) {}

    /// Yes below 30% for all, or below 10% for one piece.
    bool Calculate() override;
};

/// Whether there is something to repair, and the bot has the money.
class CanRepairValue : public BoolCalculatedValue
{
public:
    /// The value "can repair" of a bot, looked up again after 4 seconds.
    CanRepairValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can repair", 4 * IN_MILLISECONDS) {}

    /// Yes when something is damaged and there is money for it.
    bool Calculate() override;
};

/// Whether the bags of the bot are nearly full.
class ShouldSellValue : public BoolCalculatedValue
{
public:
    /// The value "should sell" of a bot, looked up again after 4 seconds.
    ShouldSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should sell", 4 * IN_MILLISECONDS) {}

    /// Yes when the bags are more than 80% full.
    bool Calculate() override;
};

/// Whether the bot has something for a vendor.
class CanSellValue : public BoolCalculatedValue
{
public:
    /// The value "can sell" of a bot, looked up again after 4 seconds.
    CanSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can sell", 4 * IN_MILLISECONDS) {}

    /// Yes when there is something for a vendor, or for a bank that is full.
    bool Calculate() override;
};

/// Whether a visit to the auction house is worth it.
class ShouldAHSellValue : public BoolCalculatedValue
{
public:
    /// The value "should ah sell" of a bot, looked up again after 4 seconds.
    ShouldAHSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should ah sell", 4 * IN_MILLISECONDS) {}

    /// Yes when the bags are full, or when it has something that could cost it much to repair.
    bool Calculate() override;
};

/// Whether the bot has something for the auction house, and the money for it.
class CanAHSellValue : public BoolCalculatedValue
{
public:
    /// The value "can ah sell" of a bot, looked up again after 4 seconds.
    CanAHSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can ah sell", 4 * IN_MILLISECONDS) {}

    /// Yes with more than one item for it, and the money for the deposit.
    bool Calculate() override;
};

/// Whether the bot has something to put into its bank.
class ShouldBankDepositValue : public BoolCalculatedValue
{
public:
    /// The value "should bank deposit" of a bot, looked up again after 5 seconds.
    ShouldBankDepositValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should bank deposit", 5 * IN_MILLISECONDS)
    {
    }

    /// Yes when there is something for the bank, and room in it.
    bool Calculate() override;
};

/// Whether the bank of the bot is nearly full.
class BankFullValue : public BoolCalculatedValue
{
public:
    /// The value "bank full" of a bot, looked up again after 5 seconds.
    BankFullValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "bank full", 5 * IN_MILLISECONDS) {}

    /// Yes above 80%.
    bool Calculate() override;
};

/// Whether the bot needs something out of its bank.
class ShouldBankWithdrawValue : public BoolCalculatedValue
{
public:
    /// The value "should bank withdraw" of a bot, looked up again after 5 seconds.
    ShouldBankWithdrawValue(PlayerbotAI* botAI)
        : BoolCalculatedValue(botAI, "should bank withdraw", 5 * IN_MILLISECONDS)
    {
    }

    /// Yes when it needs something from its bank and has room for it.
    bool Calculate() override;
};

/// Whether there is a letter that the bot can empty.
class CanGetMailValue : public BoolCalculatedValue
{
public:
    /// The value "can get mail" of a bot, looked up again after 4 seconds.
    CanGetMailValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can get mail", 4 * IN_MILLISECONDS) {}

    /// Yes when there is a letter with money, or with an item that fits in its bags.
    bool Calculate() override;
};

/// Whether the bot should go to a mailbox.
class ShouldGetMailValue : public BoolCalculatedValue
{
public:
    /// The value "should get mail" of a bot, looked up again after 4 seconds.
    ShouldGetMailValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should get mail", 4 * IN_MILLISECONDS) {}

    /// Yes when the money is needed, when the guild waits for it, or when items lie there for some hours.
    bool Calculate() override;
};

/// Whether the bot has money for a trainer.
class CanTrainValue : public BoolCalculatedValue
{
public:
    /// The value "can train" of a bot, looked up again after 4 seconds.
    CanTrainValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can train", 4 * IN_MILLISECONDS) {}

    /// Yes when it has money for spells.
    bool Calculate() override;
};

/// Whether the bot is well enough to fight enemies of its level.
class CanFightEqualValue : public BoolCalculatedValue
{
public:
    /// The value "can fight equal" of a bot, looked up again after 4 seconds.
    CanFightEqualValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fight equal", 4 * IN_MILLISECONDS) {}

    /// Yes with gear that is not broken, and without the sickness of a resurrection.
    bool Calculate() override;
};

/// Whether the group is ready for an elite.
class CanFightEliteValue : public BoolCalculatedValue
{
public:
    /// The value "can fight elite" of a bot.
    CanFightEliteValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fight elite") {}

    /// Yes when everybody is there and healthy, and nobody has to sell something first.
    bool Calculate() override;
};

/// Whether the group is ready for a boss.
class CanFightBossValue : public BoolCalculatedValue
{
public:
    /// The value "can fight boss" of a bot.
    CanFightBossValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fight boss") {}

    /// As for an elite, and with at least four in the group.
    bool Calculate() override;
};

#endif
