/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MAINTENANCEVALUES_H
#define PLAYERBOTS_MAINTENANCEVALUES_H

#include "Value.h"

class PlayerbotAI;

class CanMoveAroundValue : public BoolCalculatedValue
{
public:
    CanMoveAroundValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can move around", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class ShouldHomeBindValue : public BoolCalculatedValue
{
public:
    ShouldHomeBindValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should home bind", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class ShouldRepairValue : public BoolCalculatedValue
{
public:
    ShouldRepairValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should repair", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class CanRepairValue : public BoolCalculatedValue
{
public:
    CanRepairValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can repair", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class ShouldSellValue : public BoolCalculatedValue
{
public:
    ShouldSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should sell", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class CanSellValue : public BoolCalculatedValue
{
public:
    CanSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can sell", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class ShouldAHSellValue : public BoolCalculatedValue
{
public:
    ShouldAHSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should ah sell", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class CanAHSellValue : public BoolCalculatedValue
{
public:
    CanAHSellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can ah sell", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class ShouldBankDepositValue : public BoolCalculatedValue
{
public:
    ShouldBankDepositValue(PlayerbotAI* botAI)
        : BoolCalculatedValue(botAI, "should bank deposit", 5 * IN_MILLISECONDS)
    {
    }

    bool Calculate() override;
};

class BankFullValue : public BoolCalculatedValue
{
public:
    BankFullValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "bank full", 5 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class ShouldBankWithdrawValue : public BoolCalculatedValue
{
public:
    ShouldBankWithdrawValue(PlayerbotAI* botAI)
        : BoolCalculatedValue(botAI, "should bank withdraw", 5 * IN_MILLISECONDS)
    {
    }

    bool Calculate() override;
};

class CanGetMailValue : public BoolCalculatedValue
{
public:
    CanGetMailValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can get mail", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class ShouldGetMailValue : public BoolCalculatedValue
{
public:
    ShouldGetMailValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should get mail", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class CanTrainValue : public BoolCalculatedValue
{
public:
    CanTrainValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can train", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class CanFightEqualValue : public BoolCalculatedValue
{
public:
    CanFightEqualValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fight equal", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

class CanFightEliteValue : public BoolCalculatedValue
{
public:
    CanFightEliteValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fight elite") {}

    bool Calculate() override;
};

class CanFightBossValue : public BoolCalculatedValue
{
public:
    CanFightBossValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fight boss") {}

    bool Calculate() override;
};

#endif
