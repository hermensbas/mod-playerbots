/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NAMEDOBJECTCONTEXT_H
#define PLAYERBOTS_NAMEDOBJECTCONTEXT_H

#include "Common.h"
#include <functional>
#include <list>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class PlayerbotAI;

/// Something with a word behind its name, such as "health::self target".
class Qualified
{
public:
    /// Without a parameter.
    Qualified() {};
    /// `qualifier`: the word behind the name.
    Qualified(std::string const qualifier) : qualifier(qualifier) {}
    /// `qualifier1`: a number as the word behind the name.
    Qualified(int32 qualifier1) { Qualify(qualifier1); }

    /// Sets a number as the word behind the name.
    virtual void Qualify(int qual);

    /// Sets the word behind the name.
    virtual void Qualify(std::string const qual) { qualifier = qual; }

    /// The word behind the name.
    std::string const getQualifier() { return qualifier; }

protected:
    std::string qualifier;
};

/// A list of names, and how to make the object of each name.
template <class T>
class NamedObjectFactory
{
public:
    using ObjectCreator = std::function<T*(PlayerbotAI* botAI)>;
    std::unordered_map<std::string, ObjectCreator> creators;

public:
    /// Nothing to clean up.
    virtual ~NamedObjectFactory() = default;

    /// Makes the object with this name, or nullptr. A word behind "::" is its parameter.
    virtual T* create(std::string name, PlayerbotAI* botAI)
    {
        size_t found = name.find("::");
        std::string qualifier;
        if (found != std::string::npos)
        {
            qualifier = name.substr(found + 2);
            name = name.substr(0, found);
        }

        if (creators.find(name) == creators.end())
        {
            return nullptr;
        }

        ObjectCreator& creator = creators[name];

        T* object = creator(botAI);
        Qualified* q = dynamic_cast<Qualified*>(object);
        if (q && found != std::string::npos)
        {
            q->Qualify(qualifier);
        }

        return object;
    }

    /// All names in the list.
    std::set<std::string> supports()
    {
        std::set<std::string> keys;
        for (typename std::unordered_map<std::string, ObjectCreator>::const_iterator it = creators.begin();
             it != creators.end(); it++)
        {
            keys.insert(it->first);
        }

        return keys;
    }
};

/// A factory that keeps what it made, so that each name exists once.
template <class T>
class NamedObjectContext : public NamedObjectFactory<T>
{
public:
    /// `supportsSiblings`: only one of them can be on at the same time.
    NamedObjectContext(bool shared = false, bool supportsSiblings = false)
        : NamedObjectFactory<T>(), shared(shared), supportsSiblings(supportsSiblings)
    {
    }

    /// Frees all that it made.
    virtual ~NamedObjectContext() { Clear(); }

    /// The object with this name. Makes it at the first question.
    virtual T* create(std::string name, PlayerbotAI* botAI) override
    {
        if (created.find(name) == created.end())
        {
            return created[name] = NamedObjectFactory<T>::create(name, botAI);
        }

        return created[name];
    }

    /// Frees all that it made.
    void Clear()
    {
        for (typename std::unordered_map<std::string, T*>::const_iterator i = created.begin(); i != created.end(); i++)
        {
            if (i->second)
            {
                delete i->second;
            }
        }

        created.clear();
    }

    /// Can only one of them be on at the same time?
    bool IsSupportsSiblings() { return supportsSiblings; }

    /// The names of all that it made.
    std::set<std::string> GetCreated()
    {
        std::set<std::string> keys;
        for (typename std::unordered_map<std::string, T*>::iterator it = created.begin(); it != created.end(); it++)
        {
            keys.insert(it->first);
        }

        return keys;
    }

protected:
    std::unordered_map<std::string, T*> created;
    bool shared;
    bool supportsSiblings;
};

/// The lists of names that all bots of a class share.
template <class T>
class SharedNamedObjectContextList
{
public:
    using ObjectCreator = std::function<T*(PlayerbotAI* botAI)>;
    std::unordered_map<std::string, ObjectCreator> creators;
    std::vector<NamedObjectContext<T>*> contexts;

    /// Frees all lists.
    ~SharedNamedObjectContextList()
    {
        for (typename std::vector<NamedObjectContext<T>*>::const_iterator i = contexts.begin(); i != contexts.end();
             i++)
        {
            delete *i;
        }
    }

    /// Adds a list. Its names take the place of the same names before.
    void Add(NamedObjectContext<T>* context)
    {
        contexts.push_back(context);
        for (auto const& iter : context->creators)
        {
            creators[iter.first] = iter.second;
        }
    }
};

/// The objects of one bot, made at the first time that somebody asks for their name.
template <class T>
class NamedObjectContextList
{
public:
    using ObjectCreator = std::function<T*(PlayerbotAI* botAI)>;
    std::unordered_map<std::string, ObjectCreator> const& creators;
    std::vector<NamedObjectContext<T>*> const& contexts;
    std::unordered_map<std::string, T*> created;

    /// Uses the lists that the bots of this class share.
    NamedObjectContextList(SharedNamedObjectContextList<T> const& shared)
        : creators(shared.creators), contexts(shared.contexts)
    {
    }

    /// Frees all that it made.
    ~NamedObjectContextList()
    {
        for (typename std::unordered_map<std::string, T*>::const_iterator i = created.begin(); i != created.end(); i++)
        {
            if (i->second)
            {
                delete i->second;
            }
        }

        created.clear();
    }

    /// Makes the object with this name, or nullptr. A word behind "::" is its parameter.
    T* create(std::string name, PlayerbotAI* botAI)
    {
        size_t found = name.find("::");
        std::string qualifier;
        if (found != std::string::npos)
        {
            qualifier = name.substr(found + 2);
            name = name.substr(0, found);
        }

        if (creators.find(name) == creators.end())
        {
            return nullptr;
        }

        ObjectCreator const& creator = creators.at(name);

        T* object = creator(botAI);
        Qualified* q = dynamic_cast<Qualified*>(object);
        if (q && found != std::string::npos)
        {
            q->Qualify(qualifier);
        }

        return object;
    }

    /// The object with this name, or nullptr. Makes it at the first question.
    T* GetContextObject(std::string const& name, PlayerbotAI* botAI)
    {
        // One search in the map: bots do this for each value, trigger and action.
        auto const itr = created.find(name);
        if (itr != created.end())
        {
            return itr->second;
        }

        // Not in one statement: a new object can create others.
        T* const object = create(name, botAI);
        // Not an unknown name: every first word of a chat text comes along here.
        if (object)
        {
            created[name] = object;
        }

        return object;
    }

    /// The names that cannot be on together with this one.
    std::set<std::string> GetSiblings(std::string const& name)
    {
        for (auto i = contexts.begin(); i != contexts.end(); i++)
        {
            if (!(*i)->IsSupportsSiblings())
            {
                continue;
            }

            std::set<std::string> supported = (*i)->supports();
            std::set<std::string>::iterator found = supported.find(name);
            if (found == supported.end())
            {
                continue;
            }

            supported.erase(found);
            return supported;
        }

        return std::set<std::string>();
    }

    /// All names in the lists.
    std::set<std::string> supports()
    {
        std::set<std::string> result;
        for (auto i = contexts.begin(); i != contexts.end(); i++)
        {
            std::set<std::string> supported = (*i)->supports();
            for (std::set<std::string>::const_iterator j = supported.begin(); j != supported.end(); ++j)
            {
                result.insert(*j);
            }
        }

        return result;
    }

    /// The names of all that it made.
    std::set<std::string> GetCreated()
    {
        std::set<std::string> result;
        for (typename std::unordered_map<std::string, T*>::const_iterator i = created.begin(); i != created.end(); i++)
        {
            result.insert(i->first);
        }

        return result;
    }
};

/// Several lists of names as one.
template <class T>
class NamedObjectFactoryList
{
public:
    using ObjectCreator = std::function<T*(PlayerbotAI* botAI)>;
    std::vector<NamedObjectFactory<T>*> factories;
    std::unordered_map<std::string, ObjectCreator> creators;

    /// Frees all lists.
    virtual ~NamedObjectFactoryList()
    {
        for (typename std::vector<NamedObjectFactory<T>*>::const_iterator i = factories.begin(); i != factories.end();
             i++)
        {
            delete *i;
        }
    }

    /// Makes the object with this name, or nullptr. A word behind "::" is its parameter.
    T* create(std::string name, PlayerbotAI* botAI)
    {
        size_t found = name.find("::");
        std::string qualifier;
        if (found != std::string::npos)
        {
            qualifier = name.substr(found + 2);
            name = name.substr(0, found);
        }

        if (creators.find(name) == creators.end())
        {
            return nullptr;
        }

        ObjectCreator const& creator = creators[name];

        T* object = creator(botAI);
        Qualified* q = dynamic_cast<Qualified*>(object);
        if (q && found != std::string::npos)
        {
            q->Qualify(qualifier);
        }

        return object;
    }

    /// Adds a list. Its names take the place of the same names before.
    void Add(NamedObjectFactory<T>* context)
    {
        factories.push_back(context);
        for (auto const& iter : context->creators)
        {
            creators[iter.first] = iter.second;
        }
    }

    /// A new object with this name, or nullptr.
    T* GetContextObject(std::string const& name, PlayerbotAI* botAI)
    {
        if (T* object = create(name, botAI))
        {
            return object;
        }

        return nullptr;
    }
};

#endif
