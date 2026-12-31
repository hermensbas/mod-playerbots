/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DRUIDSHAPESHIFTACTIONS_H
#define PLAYERBOTS_DRUIDSHAPESHIFTACTIONS_H

#include "GenericSpellActions.h"

class PlayerbotAI;

/// The bot becomes a bear, when it does not know Dire Bear Form.
class CastBearFormAction : public CastBuffSpellAction
{
public:
    CastBearFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "bear form") {}

    bool isUseful() override;
    bool isPossible() override;
};

/// The bot becomes a dire bear, or else a bear.
class CastDireBearFormAction : public CastBuffSpellAction
{
public:
    CastDireBearFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "dire bear form") {}

    std::vector<NextAction> getAlternatives() override;
};

/// The bot casts Cat Form on itself.
class CastCatFormAction : public CastBuffSpellAction
{
public:
    CastCatFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "cat form") {}
};

/// The bot becomes a tree.
class CastTreeFormAction : public CastBuffSpellAction
{
public:
    CastTreeFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "tree of life") {}

    bool isUseful() override;
};

/// The bot casts Moonkin Form on itself.
class CastMoonkinFormAction : public CastBuffSpellAction
{
public:
    CastMoonkinFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "moonkin form") {}
};

/// The bot casts Aquatic Form on itself.
class CastAquaticFormAction : public CastBuffSpellAction
{
public:
    CastAquaticFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aquatic form") {}
};

/// The bot becomes a cheetah: before it can ride, or with a flag.
class CastTravelFormAction : public CastBuffSpellAction
{
public:
    CastTravelFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "travel form") {}

    bool isUseful() override;
};

/// The bot goes back to its own body, to cast spells.
class CastCasterFormAction : public CastBuffSpellAction
{
public:
    CastCasterFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "caster form") {}

    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override { return true; }
};

/// The base for leaving one form.
class CastCancelDruidAction : public CastBuffSpellAction
{
public:
    CastCancelDruidAction(PlayerbotAI* botAI, std::string const& actionName, std::string const& auraName, uint32 auraId)
        : CastBuffSpellAction(botAI, actionName), auraName(auraName), auraId(auraId)
    {
    }

    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override { return true; }

private:
    std::string auraName;
    uint32 auraId;
};

/// The bot leaves this form: tree of life.
class CastCancelTreeFormAction : public CastCancelDruidAction
{
public:
    CastCancelTreeFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel tree form", "tree of life", 33891)
    {
    }
};

/// The bot leaves this form: travel form.
class CastCancelTravelFormAction : public CastCancelDruidAction
{
public:
    CastCancelTravelFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel travel form", "travel form", 783)
    {
    }
};

/// The bot leaves this form: bear form.
class CastCancelBearFormAction : public CastCancelDruidAction
{
public:
    CastCancelBearFormAction(PlayerbotAI* botAI) : CastCancelDruidAction(botAI, "cancel bear form", "bear form", 5487)
    {
    }
};

/// The bot leaves this form: dire bear form.
class CastCancelDireBearFormAction : public CastCancelDruidAction
{
public:
    CastCancelDireBearFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel dire bear form", "dire bear form", 9634)
    {
    }
};

/// The bot leaves this form: cat form.
class CastCancelCatFormAction : public CastCancelDruidAction
{
public:
    CastCancelCatFormAction(PlayerbotAI* botAI) : CastCancelDruidAction(botAI, "cancel cat form", "cat form", 768) {}
};

/// The bot leaves this form: moonkin form.
class CastCancelMoonkinFormAction : public CastCancelDruidAction
{
public:
    CastCancelMoonkinFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel moonkin form", "moonkin form", 24858)
    {
    }
};

/// The bot leaves this form: aquatic form.
class CastCancelAquaticFormAction : public CastCancelDruidAction
{
public:
    CastCancelAquaticFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel aquatic form", "aquatic form", 1066)
    {
    }
};

#endif
