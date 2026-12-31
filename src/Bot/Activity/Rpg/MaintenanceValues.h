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
    CanMoveAroundValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can move around", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the gear of the bot is almost broken.
class ShouldRepairValue : public BoolCalculatedValue
{
public:
    ShouldRepairValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should repair", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether there is something to repair, and the bot has the money.
class CanRepairValue : public BoolCalculatedValue
{
public:
    CanRepairValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can repair", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the bags of the bot are nearly full.
class ShouldSellValue : public BoolCalculatedValue
{
public:
    ShouldSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should sell", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the bot has something for a vendor.
class CanSellValue : public BoolCalculatedValue
{
public:
    CanSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can sell", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether a visit to the auction house is worth it.
class ShouldAHSellValue : public BoolCalculatedValue
{
public:
    ShouldAHSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should ah sell", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the bot has something for the auction house, and the money for it.
class CanAHSellValue : public BoolCalculatedValue
{
public:
    CanAHSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can ah sell", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the bot has something to put into its bank.
class ShouldBankDepositValue : public BoolCalculatedValue
{
public:
    ShouldBankDepositValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should bank deposit", 5 * IN_MILLISECONDS)
    {
    }

    bool Calculate() override;
};

/// Whether the bank of the bot is nearly full.
class BankFullValue : public BoolCalculatedValue
{
public:
    BankFullValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "bank full", 5 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the bot needs something out of its bank.
class ShouldBankWithdrawValue : public BoolCalculatedValue
{
public:
    ShouldBankWithdrawValue(PlayerbotAI* botAI)
        : BoolCalculatedValue(botAI, "should bank withdraw", 5 * IN_MILLISECONDS)
    {
    }

    bool Calculate() override;
};

/// Whether there is a letter that the bot can empty.
class CanGetMailValue : public BoolCalculatedValue
{
public:
    CanGetMailValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can get mail", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the bot should go to a mailbox.
class ShouldGetMailValue : public BoolCalculatedValue
{
public:
    ShouldGetMailValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should get mail", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the bot has money for a trainer.
class CanTrainValue : public BoolCalculatedValue
{
public:
    CanTrainValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can train", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the bot is well enough to fight enemies of its level.
class CanFightEqualValue : public BoolCalculatedValue
{
public:
    CanFightEqualValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fight equal", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

/// Whether the group is ready for an elite.
class CanFightEliteValue : public BoolCalculatedValue
{
public:
    CanFightEliteValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fight elite") {}

    bool Calculate() override;
};

/// Whether the group is ready for a boss.
class CanFightBossValue : public BoolCalculatedValue
{
public:
    CanFightBossValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fight boss") {}

    bool Calculate() override;
};

#endif
