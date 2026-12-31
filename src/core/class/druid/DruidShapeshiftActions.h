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
    /// For the spell "bear form".
    CastBearFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "bear form") {}

    /// Not as a dire bear.
    bool isUseful() override;
    /// Not as a dire bear.
    bool isPossible() override;
};

/// The bot becomes a dire bear, or else a bear.
class CastDireBearFormAction : public CastBuffSpellAction
{
public:
    /// For the spell "dire bear form".
    CastDireBearFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "dire bear form") {}

    /// The form of a normal bear.
    std::vector<NextAction> getAlternatives() override;
};

/// The bot casts Cat Form on itself.
class CastCatFormAction : public CastBuffSpellAction
{
public:
    /// For the spell "cat form".
    CastCatFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "cat form") {}
};

/// The bot becomes a tree.
class CastTreeFormAction : public CastBuffSpellAction
{
public:
    /// For the spell "tree of life".
    CastTreeFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "tree of life") {}

    /// Yes when it is none yet.
    bool isUseful() override;
};

/// The bot casts Moonkin Form on itself.
class CastMoonkinFormAction : public CastBuffSpellAction
{
public:
    /// For the spell "moonkin form".
    CastMoonkinFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "moonkin form") {}
};

/// The bot casts Aquatic Form on itself.
class CastAquaticFormAction : public CastBuffSpellAction
{
public:
    /// For the spell "aquatic form".
    CastAquaticFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aquatic form") {}
};

/// The bot becomes a cheetah: before it can ride, or with a flag.
class CastTravelFormAction : public CastBuffSpellAction
{
public:
    /// For the spell "travel form".
    CastTravelFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "travel form") {}

    /// Yes without a mount, when it is no cheetah yet.
    bool isUseful() override;
};

/// The bot goes back to its own body, to cast spells.
class CastCasterFormAction : public CastBuffSpellAction
{
public:
    /// For the spell "caster form".
    CastCasterFormAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "caster form") {}

    /// Ends all forms.
    bool Execute(Event event) override;
    /// Yes in a form in which it cannot cast, with enough mana to come back.
    bool isUseful() override;
    /// Always.
    bool isPossible() override { return true; }
};

/// The base for leaving one form.
class CastCancelDruidAction : public CastBuffSpellAction
{
public:
    /// `auraName`, `auraId`: the form.
    CastCancelDruidAction(PlayerbotAI* botAI, std::string const& actionName, std::string const& auraName, uint32 auraId)
        : CastBuffSpellAction(botAI, actionName), auraName(auraName), auraId(auraId)
    {
    }

    /// Ends the form.
    bool Execute(Event event) override;
    /// Yes in this form.
    bool isUseful() override;
    /// Always.
    bool isPossible() override { return true; }

private:
    std::string auraName;
    uint32 auraId;
};

/// The bot leaves this form: tree of life.
class CastCancelTreeFormAction : public CastCancelDruidAction
{
public:
    /// For the spell "cancel tree form".
    CastCancelTreeFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel tree form", "tree of life", 33891)
    {
    }
};

/// The bot leaves this form: travel form.
class CastCancelTravelFormAction : public CastCancelDruidAction
{
public:
    /// For the spell "cancel travel form".
    CastCancelTravelFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel travel form", "travel form", 783)
    {
    }
};

/// The bot leaves this form: bear form.
class CastCancelBearFormAction : public CastCancelDruidAction
{
public:
    /// For the spell "cancel bear form".
    CastCancelBearFormAction(PlayerbotAI* botAI) : CastCancelDruidAction(botAI, "cancel bear form", "bear form", 5487)
    {
    }
};

/// The bot leaves this form: dire bear form.
class CastCancelDireBearFormAction : public CastCancelDruidAction
{
public:
    /// For the spell "cancel dire bear form".
    CastCancelDireBearFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel dire bear form", "dire bear form", 9634)
    {
    }
};

/// The bot leaves this form: cat form.
class CastCancelCatFormAction : public CastCancelDruidAction
{
public:
    /// For the spell "cancel cat form".
    CastCancelCatFormAction(PlayerbotAI* botAI) : CastCancelDruidAction(botAI, "cancel cat form", "cat form", 768) {}
};

/// The bot leaves this form: moonkin form.
class CastCancelMoonkinFormAction : public CastCancelDruidAction
{
public:
    /// For the spell "cancel moonkin form".
    CastCancelMoonkinFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel moonkin form", "moonkin form", 24858)
    {
    }
};

/// The bot leaves this form: aquatic form.
class CastCancelAquaticFormAction : public CastCancelDruidAction
{
public:
    /// For the spell "cancel aquatic form".
    CastCancelAquaticFormAction(PlayerbotAI* botAI)
        : CastCancelDruidAction(botAI, "cancel aquatic form", "aquatic form", 1066)
    {
    }
};

#endif
